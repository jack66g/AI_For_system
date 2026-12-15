"""Reinstall the candidate VM from a desktop ISO, staged and non-interactive.

The installer runs in five stages, each one its own subcommand, each one ending in a
key screenshot. A stage is let through with --proceed <token>, where the token is the
first 16 hex chars of sha256 of that key screenshot (printed at the end of the previous
stage, or re-derivable with sha256sum on the file); a missing or wrong token refuses
with exit 4 and does nothing. The token guarantees that the previous stage really ran
to its end; looking at the screenshot before letting the next stage run is a duty of
the operator, not something the mechanism can enforce.

  check            read-only preflight: vmx keys and byte stats, snapshots, ISO size,
                   sha256 and baseline-path check, key file, free space of the vmx drive.
  install-prepare  preflight, guard, --confirm <machine full name>, stop the machine,
                   optional --snapshot-before, aim the cdrom at the ISO, headless boot,
                   wait 22 s, screenshot 01.
  install-walk     --proceed <token of 01>: the installer key sequence with screenshots
                   02-06, the "y" that submits, wait 45 s, screenshot 07.
  install-retry-y  --proceed <token of 07>: type y once more, wait 45 s, another
                   progress screenshot (the 12-09 retry, now its own subcommand).
  install-finish   --proceed <token of 07>: stop, restore the vmx boot keys, headless
                   boot, wait 28 s, screenshot 09.
  install-setup    --proceed <token of 09>: type the first-boot admin password twice
                   (password, Enter, password, Enter), wait 10 s, screenshot 10.
  start            headless power-on, address from the VMware DHCP lease, sha256 of
                   the files to verify -- the expected list's paths in file order
                   when --expect is given, the desktop three otherwise.

Before any power-on (install-prepare, install-finish, start) three things are checked:
the running list must hold no machine whose vmx path or file name carries the baseline
marker or the baseline machine name (absolute red line, refused with exit 3); the
candidate's VNC port must be free on 127.0.0.1 -- a port held by another machine would
receive the blind keys (refused with exit 3, the candidate itself is off at that
point); any other running machine (e.g. the build VM, which has to stay up) only gets
a one-line note and is not refused.

Every stage re-runs the guard and the read-only preflight and checks
reinstall/<batch>/state.json against the current machine and ISO, so screenshots of a
previous install can never let a new install through. The first-boot admin password is
taken from an environment variable, like the other fixtures in the acceptance scripts;
its value is never printed, logged or written anywhere.

Every path is an explicit required argument; nothing falls back to a default machine.
All subcommands are DRY RUNS by default: --execute is required to really call vmrun /
VNC / ssh. In a dry run the tokens auto-confirm and every would-be call is printed and
appended to reinstall/<batch>/dry-run.txt. The target VM and its admin password are
throwaway test fixtures.
"""
import argparse
import hashlib
import json
import os
import re
import shutil
import socket
import subprocess
import sys
import time
import zlib

HERE = os.path.dirname(os.path.abspath(__file__))
if HERE not in sys.path:
    sys.path.insert(0, HERE)

VMRUN = r"C:\Program Files (x86)\VMware\VMware Workstation\vmrun.exe"
LEASES = r"C:\ProgramData\VMware\vmnetdhcp.leases"
SSH_KEY = os.path.join(os.path.expanduser("~"), ".ssh", "aikernel_ed25519")
SSH_USER = "root"

# Positive guard: the displayName must be exactly the candidate machine.
# Negative guard: any name containing this marker or equal to the baseline name,
# in the vmx file name, its folder name, the displayName or the full resolved
# path, is refused before anything can change VM state.
TARGET_NAME = "AIKernel-gui-candidate-01"
BASELINE_NAME = "AIKernel-gui-baseline-01"
BASELINE_MARK = "baseline"

SHOTS_ROOT = os.path.join(HERE, "reinstall")
# Documentation address (RFC 5737), used only when a dry run has no address to log.
DRY_ADDRESS = "203.0.113.1"

REPO_ROOT = os.path.dirname(os.path.dirname(HERE))
# S3: the live known-hosts file of an in-use channel must never be given as the
# fresh --known-hosts of a reinstall; only the paths are compared, the files are
# never read. The live file now lives at tools/bin under the repo root, and the
# old location beside this script is still refused; both are refused whether or
# not they exist right now (fail-closed: an absent live file must not switch the
# guard off).
FORBIDDEN_KNOWN_HOSTS_PATHS = tuple(
    os.path.normcase(os.path.realpath(os.path.join(base, "bin", "cand_known_hosts")))
    for base in (os.path.join(HERE, "accept"), os.path.join(REPO_ROOT, "tools")))

# The first-boot admin password comes from the environment, the way the acceptance
# scripts take their fixture inputs (os.environ.get with no secret in any file).
FIXTURE_PASSWORD_ENV = "AIK_FIXTURE_PASSWORD"
DRY_PASSWORD_PLACEHOLDER = "dry-run-placeholder"  # shape placeholder, not a credential
SHOT_SETTLE = 1.5  # seconds to let the console repaint before each key screenshot
GB = 1024 ** 3

# start hashes these three desktop-build files on the machine unless --expect lists
# the files to verify (a console build has no desktop files; give --expect a list
# of what that build actually has)
DEFAULT_VERIFY_PATHS = [
    "/usr/local/bin/occ",
    "/usr/local/libexec/aikernel/aik-seat-display",
    "/usr/local/libexec/aikernel/desktop/aik-desktop-graphics",
]


def die(message, code=1):
    print("ERROR:", message, file=sys.stderr)
    sys.stdout.flush()
    sys.stderr.flush()
    raise SystemExit(code)


def step(text):
    print("\n[next step] %s" % text)
    print("-" * 60)
    sys.stdout.flush()


def hint(text):
    print("[check this] %s" % text)
    sys.stdout.flush()


def read_vmx_bytes(vmx):
    """Raw bytes plus decoded text; a vmx that is not valid UTF-8 is refused here,
    so nothing downstream ever half-reads it."""
    if not os.path.isfile(vmx):
        die("vmx file not found: %s" % vmx)
    with open(vmx, "rb") as handle:
        raw = handle.read()
    try:
        text = raw.decode("utf-8")
    except UnicodeDecodeError as error:
        die("vmx is not valid UTF-8 (%s); refusing to read or rewrite it" % error)
    return raw, text


def read_vmx_text(vmx):
    return read_vmx_bytes(vmx)[1]


def vmx_value(text, key):
    found = re.search(r'^\s*' + re.escape(key) + r'\s*=\s*"(.*)"\s*$', text, re.M)
    return found.group(1) if found else None


def vmx_values_like(text, prefix):
    return re.findall(r'^\s*(' + re.escape(prefix) + r'[0-9]*\.[A-Za-z0-9_.:]+)\s*=\s*"(.*)"\s*$',
                      text, re.M)


def guard_baseline(vmx):
    """First line of defence, run before anything can change VM state.

    Refuses (exit 3) when, in the vmx file name, its folder name, the displayName
    inside, or the full resolved path (lower-cased, so directory junctions and short
    names cannot sneak a baseline path through), the baseline marker or the baseline
    machine name appears; and when the displayName is not exactly the candidate
    machine. Returns the displayName so callers can use it as the machine identity.
    """
    raw, text = read_vmx_bytes(vmx)
    display = vmx_value(text, "displayName")
    folder = os.path.basename(os.path.dirname(os.path.abspath(vmx)))
    name = os.path.basename(vmx)
    resolved = os.path.realpath(vmx).lower()
    problems = []
    if display is None:
        die("the vmx has no displayName line; refusing to guess which machine this is")
    if BASELINE_MARK in name.lower() or name == BASELINE_NAME:
        problems.append("vmx file name points at the baseline machine: %s" % name)
    if BASELINE_MARK in folder.lower() or folder == BASELINE_NAME:
        problems.append("vmx folder name points at the baseline machine: %s" % folder)
    if BASELINE_MARK in display.lower() or display == BASELINE_NAME:
        problems.append("displayName points at the baseline machine: %s" % display)
    if BASELINE_MARK in resolved or BASELINE_NAME.lower() in resolved:
        problems.append("resolved full path contains the baseline marker: %s" % os.path.realpath(vmx))
    if display != TARGET_NAME:
        problems.append("displayName is %r; this script only accepts the candidate machine %r"
                        % (display, TARGET_NAME))
    if problems:
        for problem in problems:
            print("GUARD REFUSAL:", problem)
        print("nothing was executed, the machine was not touched")
        raise SystemExit(3)
    return display


def child_env(display, ssh_target=None):
    """Explicit environment for child processes: the machine identity is pinned,
    never inherited from a default."""
    env = dict(os.environ)
    env["AIK_VM"] = display or ""
    if ssh_target:
        env["AIK_VM_SSH"] = ssh_target
    return env


def list_output_contains(stdout, vmx):
    """True when the resolved vmx path appears in `vmrun list` output. Both sides are
    normalized (absolute, one separator, case-folded) so two machines whose vmx files
    share a file name cannot be confused."""
    wanted = os.path.normcase(os.path.normpath(os.path.abspath(vmx)))
    for line in stdout.splitlines():
        line = line.strip()
        if not line.lower().endswith(".vmx"):
            continue  # skips the "Total running VMs:" header line
        if os.path.normcase(os.path.normpath(line)) == wanted:
            return True
    return False


def other_running_machines(stdout, vmx):
    """Every .vmx line in `vmrun list` output except the target itself, both sides
    normalized exactly like list_output_contains. Used for the M3 note (c): other
    running machines are allowed, only reported."""
    wanted = os.path.normcase(os.path.normpath(os.path.abspath(vmx)))
    others = []
    for line in stdout.splitlines():
        line = line.strip()
        if not line.lower().endswith(".vmx"):
            continue
        if os.path.normcase(os.path.normpath(line)) != wanted:
            others.append(line)
    return others


def baseline_running_machines(stdout):
    """M3 (a): machines in the running list whose vmx path or file name carries the
    baseline marker or equals/contains the baseline machine name. Absolute red line."""
    problems = []
    for line in stdout.splitlines():
        line = line.strip()
        if not line.lower().endswith(".vmx"):
            continue
        lowered = line.lower()
        if BASELINE_MARK in lowered or BASELINE_NAME.lower() in lowered:
            problems.append(line)
    return problems


def sanitize_user_path(text):
    """The user-profile segment of an absolute Windows path is replaced by <user>
    wherever a machine path is printed (M3 notes and refusals)."""
    return re.sub(r'(?i)(users)([\\/])[^\\/]+([\\/])', r'\1\2<user>\3', text)


def vnc_port_busy(port):
    """M3 (b): True when something already listens on this port at 127.0.0.1. Exactly
    one probe connect, no byte sent, closed at once; only the loopback address is
    probed. Called after the candidate itself is powered off, so a hit means another
    machine is holding the port that would receive the blind keys."""
    probe = socket.socket(socket.AF_INET, socket.SOCK_STREAM)
    probe.settimeout(2.0)
    try:
        return probe.connect_ex(("127.0.0.1", int(port))) == 0
    finally:
        probe.close()


def ensure_only_target_running(runner, vmx):
    """M3, three parts, run at each power-on point after the candidate is off:
    (a) the running list must hold no baseline machine -- refused with exit 3;
    (b) the candidate's VNC port must be free on 127.0.0.1 -- a port held by another
        machine would receive the blind keys, refused with exit 3;
    (c) any other running machine (e.g. the build VM, which has to stay up) only gets
        a one-line note; paths are printed without their user-profile segment.
    Dry run: only records, assumes all three checks would pass."""
    if runner.dry:
        runner.record("[dry] M3 checks (no baseline machine in the running list, candidate "
                      "VNC port free on 127.0.0.1): vmrun list and one loopback probe would "
                      "run here; a dry run assumes they pass")
        return
    result = runner.vmrun("list")
    stdout = result.stdout if result is not None else ""
    baseline = baseline_running_machines(stdout)
    if baseline:
        for line in baseline:
            print("M3 REFUSAL: a baseline machine is in the running list: %s"
                  % sanitize_user_path(line))
        die("a machine whose vmx path or file name carries the baseline marker or the "
            "baseline machine name is running; power it off first and rerun; nothing "
            "more was done", 3)
    for line in other_running_machines(stdout, vmx):
        print("M3 note: another machine is running (not the candidate, not the baseline, "
              "allowed): %s" % sanitize_user_path(line))
    port = vmx_value(read_vmx_text(vmx), "RemoteDisplay.vnc.port")
    if not port or not port.isdigit():
        die("RemoteDisplay.vnc.port missing at the M3 port check; refusing to start blind")
    if vnc_port_busy(port):
        die("the candidate's VNC port %s on 127.0.0.1 is already held by another machine; "
            "power that machine off first (the blind keys would land on the wrong console); "
            "nothing more was done" % port, 3)
    print("M3 checks passed: no baseline machine in the running list, VNC port %s free "
          "on 127.0.0.1" % port)


def refuse_live_known_hosts(known_hosts):
    """S3: refuse a --known-hosts that resolves to the live file of an in-use channel
    (tools/bin/cand_known_hosts under the repo root, or the old accept/bin location
    beside this script). Path-only comparison, the file is never read; the live
    locations are refused whether or not they exist right now, and an existing file
    that shares identity with one of them is refused as well."""
    candidate = os.path.normcase(os.path.realpath(known_hosts))
    for path in FORBIDDEN_KNOWN_HOSTS_PATHS:
        if candidate == path:
            die("--known-hosts must not be the live known-hosts file of an in-use "
                "channel (tools/bin/cand_known_hosts, or the old "
                "accept/bin/cand_known_hosts); give this reinstall its own fresh "
                "batch-named file", 1)
        if os.path.isfile(known_hosts) and os.path.isfile(path) \
                and os.path.samefile(known_hosts, path):
            die("--known-hosts must not be the live known-hosts file of an in-use "
                "channel; give this reinstall its own fresh batch-named file", 1)


class DryVNC:
    """Stands in for the VNC console during a dry run: records, never opens a socket."""
    def __init__(self, runner, port):
        self._runner = runner
        runner.record("[dry] vnc connect 127.0.0.1:%d (placeholder)" % port)

    def capture_png(self, path):
        self._runner.record("[dry] vnc screenshot -> %s (placeholder)" % path)

    def key(self, ks, delay=0.05):
        self._runner.record("[dry] vnc key 0x%04X" % ks)

    def type_text(self, text, delay=0.04):
        shown = text if len(text) <= 40 else text[:37] + "..."
        self._runner.record("[dry] vnc type %r" % shown)

    def close(self):
        pass


class Runner:
    """Runs every external call -- vmrun, ssh, VNC -- or, in dry-run mode, only records
    what would be called, in order, to the terminal and to reinstall/<batch>/dry-run.txt."""

    def __init__(self, display, dry=False, log_path=None):
        self.display = display or ""
        self.dry = dry
        self.log_path = log_path

    def record(self, text):
        print(text)
        if self.log_path:
            with open(self.log_path, "a", encoding="utf-8", newline="\n") as handle:
                handle.write(text + "\n")

    def nap(self, seconds):
        if not self.dry:
            time.sleep(seconds)

    def vmrun(self, *args, check=True):
        if not self.dry and not os.path.isfile(VMRUN):
            die("vmrun.exe not found: %s" % VMRUN)
        if self.dry:
            self.record("[dry] vmrun " + " ".join(str(part) for part in args))
            return None
        print("run:", VMRUN, "-T ws", *args)
        result = subprocess.run([VMRUN, "-T", "ws"] + [str(part) for part in args],
                                capture_output=True, text=True, env=child_env(self.display))
        output = (result.stdout + result.stderr).strip()
        if output:
            print(output)
        if check and result.returncode:
            die("vmrun failed with exit code %d; stopping here, later steps were not run"
                % result.returncode, 5)
        return result

    def is_running(self, vmx):
        if self.dry:
            self.record("[dry] vmrun list (dry-run assumes the machine is running)")
            return True
        result = subprocess.run([VMRUN, "-T", "ws", "list"], capture_output=True, text=True,
                                env=child_env(self.display))
        return list_output_contains(result.stdout, vmx)

    def ssh(self, args, capture=True, purpose=""):
        label = " ".join(str(part) for part in args)
        for part in args:
            text = str(part)
            if text.startswith(SSH_USER + "@"):
                label = label.replace(text, SSH_USER + "@<address-not-logged>")
        # the key path sits under the user profile; record the shape, not the location
        label = label.replace(SSH_KEY, "<key-path-not-logged>")
        if self.dry:
            self.record(("[dry] " + purpose + label)[:220])
            return None
        if capture:
            return subprocess.run(args, capture_output=True, text=True,
                                  env=child_env(self.display))
        return subprocess.run(args, env=child_env(self.display))

    def vnc(self, port):
        if self.dry:
            return DryVNC(self, port)
        from vnc_ctl import VNC
        return VNC(host="127.0.0.1", port=port, timeout=15)


def line_diff_count(old_bytes, new_bytes):
    """How many lines differ between two byte blobs, compared line by line."""
    old_lines = old_bytes.splitlines()
    new_lines = new_bytes.splitlines()
    changed = 0
    for index in range(max(len(old_lines), len(new_lines))):
        was = old_lines[index] if index < len(old_lines) else None
        now = new_lines[index] if index < len(new_lines) else None
        if was != now:
            changed += 1
    return changed


def set_vmx_keys(vmx, values, runner=None):
    """Rewrite quoted single-line keys byte-wise: the line ending style is detected
    from the file, only the target lines are replaced. Keys whose new value already
    equals the current one are skipped: not written, not counted (S1), so the
    line-count self-check compares against the number of keys that really change.
    When no key remains the file is not written, no snapshot is made, and None is
    returned. Otherwise the file is snapshotted next to itself before the write
    (timestamped, numbered on collision); after the write the result must differ from
    that snapshot in exactly as many lines as keys were edited, and if the post-write
    guard refuses the rewritten vmx (S2) the snapshot is restored first, an accurate
    note is printed, and the guard refusal is re-raised. Guard runs before and after.
    Returns the pre-write snapshot path (None when nothing needed changing). In
    dry-run nothing is written."""
    dry = runner is not None and runner.dry
    guard_baseline(vmx)
    raw, text = read_vmx_bytes(vmx)
    crlf = b"\r\n" in raw
    eol = b"\r\n" if crlf else b"\n"

    pending = {}
    for key, value in values.items():
        before = vmx_value(text, key)
        if before == value:
            print("vmx edit skipped, %s is already %s (not written, not counted)" % (key, value))
            if dry and runner is not None:
                runner.record("[dry] vmx edit skipped, %s is already %s" % (key, value))
        else:
            pending[key] = value
    if not pending:
        print("vmx rewrite: nothing to change, the file is left untouched, no snapshot made")
        return None

    if dry:
        for key, value in pending.items():
            before = vmx_value(text, key)
            if runner is not None:
                runner.record("[dry] vmx edit %s: %s : %s -> %s"
                              % (os.path.basename(vmx), key, before, value))
            else:
                print("vmx edit (dry):", key, ":", before, "->", value)
        return None

    stamp = time.strftime("%Y%m%d-%H%M%S")
    snapshot = "%s.pre-write-%s" % (vmx, stamp)
    serial = 1
    while os.path.exists(snapshot):
        serial += 1
        snapshot = "%s.pre-write-%s-%d" % (vmx, stamp, serial)
    shutil.copy2(vmx, snapshot)

    lines = raw.splitlines(True)
    for key, value in pending.items():
        before = vmx_value(text, key)
        pattern = re.compile(r'^\s*' + re.escape(key) + r'\s*=\s*".*"\s*$', re.M)
        found = pattern.search(text)
        new_line = ('%s = "%s"' % (key, value)).encode("utf-8")
        if found:
            index = text.count("\n", 0, found.start())
            old_line = lines[index]
            tail = b"\r\n" if old_line.endswith(b"\r\n") else (b"\n" if old_line.endswith(b"\n") else b"")
            lines[index] = new_line + tail
        else:
            out_now = b"".join(lines)
            if out_now and not out_now.endswith(b"\n"):
                lines.append(eol)
            lines.append(new_line + eol)
        print("vmx edit:", key, ":", before, "->", value)
    with open(vmx, "wb") as handle:
        handle.write(b"".join(lines))
    try:
        guard_baseline(vmx)
    except SystemExit:
        shutil.copy2(snapshot, vmx)
        print("the post-write guard refused the rewritten vmx: the write DID happen and has "
              "been reverted; the vmx now equals its pre-write snapshot %s"
              % os.path.basename(snapshot))
        raise

    with open(snapshot, "rb") as handle:
        old_bytes = handle.read()
    with open(vmx, "rb") as handle:
        new_bytes = handle.read()
    changed = line_diff_count(old_bytes, new_bytes)
    if changed != len(pending):
        shutil.copy2(snapshot, vmx)
        die("vmx rewrite differs from its pre-write snapshot in %d line(s), expected %d; "
            "the snapshot has been restored, stopping" % (changed, len(pending)), 5)
    print("vmx rewrite: differs from its pre-write snapshot in exactly %d line(s) (%d key(s) edited)"
          % (changed, len(pending)))
    return snapshot


def iso_escape_style(text):
    """Match the way the current cdrom line writes backslashes (single or doubled)."""
    current = vmx_value(text, "sata0:1.fileName")
    if current and "\\\\" in current:
        return "\\\\"
    return "\\"


def iso_baseline_problems(iso):
    """S2, checked before any vmx write can aim the cdrom anywhere: the ISO path
    itself must not point at the baseline machine, in the file name, the folder name
    or the resolved full path."""
    problems = []
    name = os.path.basename(iso)
    folder = os.path.basename(os.path.dirname(os.path.abspath(iso)))
    resolved = os.path.realpath(iso).lower()
    if BASELINE_MARK in name.lower() or name == BASELINE_NAME:
        problems.append("ISO file name points at the baseline machine: %s" % name)
    if BASELINE_MARK in folder.lower() or folder == BASELINE_NAME:
        problems.append("ISO folder name points at the baseline machine: %s" % folder)
    if BASELINE_MARK in resolved or BASELINE_NAME.lower() in resolved:
        problems.append("resolved ISO path contains the baseline marker: %s" % os.path.realpath(iso))
    return problems


def list_snapshots(vmx):
    vmsd = os.path.splitext(vmx)[0] + ".vmsd"
    if not os.path.isfile(vmsd):
        return None, "no .vmsd next to the vmx (no snapshots recorded)"
    with open(vmsd, encoding="utf-8", errors="replace") as handle:
        text = handle.read()
    names = re.findall(r'^\s*snapshot[0-9]+\.displayName\s*=\s*"(.*)"', text, re.M)
    return names, None


def sha256_of(path):
    digest = hashlib.sha256()
    with open(path, "rb") as handle:
        for chunk in iter(lambda: handle.read(1 << 20), b""):
            digest.update(chunk)
    return digest.hexdigest()


def token_of(shot_path):
    """The proceed token of a key screenshot: the first 16 hex chars of its sha256."""
    return sha256_of(shot_path)[:16]


def state_path(batch):
    return os.path.join(SHOTS_ROOT, batch, "state.json")


def load_state(batch):
    path = state_path(batch)
    if not os.path.isfile(path):
        return None
    try:
        with open(path, encoding="utf-8") as handle:
            return json.load(handle)
    except (OSError, ValueError) as error:
        die("state.json for batch %s cannot be read (%s); refusing to guess" % (batch, error), 4)


def save_state(batch, state):
    path = state_path(batch)
    os.makedirs(os.path.dirname(path), exist_ok=True)
    with open(path, "w", encoding="utf-8", newline="\n") as handle:
        json.dump(state, handle, indent=2, sort_keys=True)
        handle.write("\n")


def check_stage_state(state, batch, display, iso_digest, needs):
    """A later stage only runs when state.json (written by install-prepare) agrees
    with the machine and ISO of this very run, and when the stages it builds on have
    really finished. Refuses with exit 4 before anything external can happen."""
    if state is None:
        die("no state.json for batch %s under %s; run install-prepare for this batch first "
            "(screenshots of another install must not let a stage through); nothing was done"
            % (batch, os.path.join(SHOTS_ROOT, batch)), 4)
    if state.get("machine") != display:
        die("state.json for batch %s was written for machine %r, the current vmx says %r; "
            "screenshots of another install must not let this one through; nothing was done"
            % (batch, state.get("machine"), display), 4)
    if state.get("iso_sha256") != iso_digest:
        die("state.json for batch %s was written for an ISO with sha256 %s, the current --iso "
            "hashes to %s; screenshots of another install must not let this one through; "
            "nothing was done" % (batch, state.get("iso_sha256"), iso_digest), 4)
    done = state.get("done", [])
    for stage in needs:
        if stage not in done:
            die("stage %r has not run yet for batch %s (state.json lists: %s); nothing was done"
                % (stage, batch, ", ".join(done) if done else "(none)"), 4)


def check_proceed(runner, shot_path, proceed):
    """The stage gate: --proceed must be the first 16 hex chars of sha256 of the key
    screenshot of the previous stage, so the operator must actually have that file.
    Missing token, missing screenshot or wrong token: exit 4, nothing is done.
    Dry run: auto-confirm and record it."""
    if runner.dry:
        runner.record("[dry] proceed token auto-confirmed for %s (dry run)"
                      % os.path.basename(shot_path))
        return
    got = (proceed or "").strip().lower()
    if not got:
        die("--proceed is missing; the token is the first 16 hex chars of sha256 of %s "
            "(sha256sum on that file); nothing was done" % shot_path, 4)
    if not os.path.isfile(shot_path):
        die("the key screenshot of the previous stage is missing: %s; nothing was done"
            % shot_path, 4)
    if got != token_of(shot_path):
        # the correct token is deliberately not printed here: printing it would turn
        # this gate into a copy-paste exercise
        die("the proceed token does not match %s; run sha256sum on that screenshot and "
            "give the first 16 hex chars of it; nothing was done" % shot_path, 4)


def open_dry_log(runner, batch):
    shots = os.path.join(SHOTS_ROOT, batch)
    os.makedirs(shots, exist_ok=True)
    runner.log_path = os.path.join(shots, "dry-run.txt")
    runner.record("[dry] dry run for batch %s; no vmrun/VNC/ssh call will be executed" % batch)


def stage_result(runner, shot_path, next_lines):
    """End of a stage: print the key screenshot path and its sha256, the token the
    next stage must be let through with, and the command of the next stage."""
    if runner.dry:
        print("\n[stage end, dry run] the screenshots above are placeholder records; in a real")
        print("run this stage's key screenshot would be at: %s" % shot_path)
        print("the proceed token of the next stage is the first 16 hex chars of sha256 of that")
        print("file; dry runs auto-confirm tokens, so no --proceed value is needed")
    else:
        digest = sha256_of(shot_path)
        print("\n[stage end] key screenshot: %s" % shot_path)
        print("sha256: %s" % digest)
        print("proceed token for the next stage: %s (= first 16 hex chars of sha256 of that file)"
              % digest[:16])
        print("look at the screenshot before letting the next stage run")
    print("next stage:")
    for line in next_lines:
        print("  %s" % line)
    sys.stdout.flush()


def fixture_password():
    """The throwaway admin password typed into the first-boot wizard. Taken from the
    environment, the way the acceptance scripts take their fixture inputs. The value
    is never printed, logged or written anywhere; only its presence and shape are."""
    value = os.environ.get(FIXTURE_PASSWORD_ENV)
    if not value:
        die("the first-boot admin password is not available: set the environment variable "
            "%s (the throwaway fixture credential; it is never logged or written)" % FIXTURE_PASSWORD_ENV, 1)
    return value


def expected_digest(sums_path, iso_path):
    iso_name = os.path.basename(iso_path)
    if not os.path.isfile(sums_path):
        die("SHA256SUMS file not found: %s" % sums_path)
    with open(sums_path, encoding="utf-8", errors="replace") as handle:
        for line in handle:
            line = line.strip()
            if not line or line.startswith("#"):
                continue
            found = re.match(r"^([0-9a-fA-F]{64})\s+\*?(.+?)\s*$", line)
            if found and os.path.basename(found.group(2)) == iso_name:
                return found.group(1).lower()
    return None


def load_expect(path):
    """Each line of the expected list: sha256, two spaces, path on the machine."""
    if not os.path.isfile(path):
        die("expected-list file not found: %s" % path)
    expects = {}
    with open(path, encoding="utf-8", errors="replace") as handle:
        for line in handle:
            line = line.rstrip("\n")
            if not line.strip() or line.strip().startswith("#"):
                continue
            found = re.match(r"^([0-9a-fA-F]{64})  (.+?)\s*$", line)
            if not found:
                die("expected-list line is not 'sha256<two spaces>path': %r" % line)
            expects[found.group(2)] = found.group(1).lower()
    return expects


def expect_mismatches(expects, got):
    """(missing or differing files) between the expected list and what the machine reported."""
    mismatches = []
    for path, want in expects.items():
        if path not in got:
            mismatches.append("missing on the machine: %s" % path)
        elif got[path] != want:
            mismatches.append("sha256 mismatch for %s: machine %s, expected %s"
                              % (path, got[path], want))
    return mismatches


def verify_paths(expect_path):
    """The remote paths 'start' hashes over ssh: the expected list's paths in file
    order when --expect is given (a console build lists its two files there), the
    desktop build's three files otherwise."""
    if expect_path:
        return list(load_expect(expect_path))
    return list(DEFAULT_VERIFY_PATHS)


def preflight(a):
    """The read-only check, re-run at the start of every stage. The guard runs first.
    Also reports the free space of the vmx drive (S4): with --execute a run that takes
    --snapshot-before needs ISO x2 + 10 GiB, without it 10 GiB; a dry run only reports."""
    raw, text = read_vmx_bytes(a.vmx)
    display = guard_baseline(a.vmx)  # before any other look at the machine
    folder = os.path.basename(os.path.dirname(os.path.abspath(a.vmx)))
    problems = []

    print("== read-only preflight ==")
    print("vmx:", os.path.abspath(a.vmx))
    print("vmx bytes:", len(raw))
    print("line endings:", "CRLF" if b"\r\n" in raw else "LF")
    print("pure ASCII:", all(byte < 128 for byte in raw))
    print("displayName:", display)
    print("vmx folder name:", folder)

    cd_value = vmx_value(text, "sata0:1.fileName")
    print("sata0:1.fileName (current):", cd_value)
    if cd_value is None:
        problems.append("no sata0:1.fileName line; the cdrom cannot be aimed at the ISO")

    for key in ("RemoteDisplay.vnc.port", "RemoteDisplay.vnc.ip", "RemoteDisplay.vnc.enabled"):
        value = vmx_value(text, key)
        print("%s: %s" % (key, value))
        if key == "RemoteDisplay.vnc.port":
            if value is None or not value.isdigit():
                problems.append("RemoteDisplay.vnc.port missing or not numeric; blind typing must not start")
        elif key == "RemoteDisplay.vnc.ip":
            if value != "127.0.0.1":
                problems.append("RemoteDisplay.vnc.ip is %r, not 127.0.0.1; stop and fix the vmx by hand" % value)
        elif key == "RemoteDisplay.vnc.enabled":
            if value is None or value.upper() != "TRUE":
                problems.append("RemoteDisplay.vnc.enabled missing or not TRUE; the VNC console would not open")

    print("bios.bootOrder:", vmx_value(text, "bios.bootOrder"))
    macs = [(key, value) for key, value in vmx_values_like(text, "ethernet")
            if key.endswith(".address")]
    if macs:
        for key, value in macs:
            print("%s: %s" % (key, value))
    else:
        problems.append("no ethernet*.address in the vmx; start cannot find the DHCP lease")

    names, missing = list_snapshots(a.vmx)
    if missing:
        print("snapshots:", missing)
    else:
        print("snapshots:", names if names else "(none recorded)")

    # S2, before any vmx write: the ISO path must not point at the baseline machine.
    for problem in iso_baseline_problems(a.iso):
        problems.append(problem)

    iso_size = None
    if not os.path.isfile(a.iso):
        problems.append("ISO file not found: %s" % a.iso)
    else:
        iso_size = os.path.getsize(a.iso)
        print("ISO:", a.iso)
        print("ISO size:", iso_size, "bytes")
        actual = sha256_of(a.iso)
        expect = expected_digest(a.sha256sums, a.iso)
        print("ISO sha256:", actual)
        print("expected (from %s): %s" % (a.sha256sums, expect))
        if expect is None:
            problems.append("SHA256SUMS has no entry for %s" % os.path.basename(a.iso))
        elif expect != actual:
            problems.append("ISO sha256 mismatch: file %s, SHA256SUMS %s" % (actual, expect))

    if not os.path.isfile(a.pubkey):
        problems.append("SSH public key file not found: %s" % a.pubkey)
    else:
        print("SSH public key file:", a.pubkey, "(exists, content not shown)")

    # S4: free space of the drive the vmx lives on. With --execute a run that takes a
    # pre-erase snapshot needs ISO x2 + 10 GiB, without the snapshot option 10 GiB.
    free = None
    try:
        free = shutil.disk_usage(os.path.splitdrive(os.path.abspath(a.vmx))[0] + os.sep).free
    except OSError as error:
        print("free space of the vmx drive: cannot read (%s)" % error)
    else:
        print("free space of the vmx drive: %d bytes (%.1f GiB)" % (free, free / GB))
    if iso_size is not None and free is not None:
        if getattr(a, "snapshot_before", None):
            need = 2 * iso_size + 10 * GB
            why = "ISO x2 + 10 GiB (--snapshot-before is set)"
        else:
            need = 10 * GB
            why = "10 GiB"
        print("space this run needs: %d bytes (%.1f GiB), %s" % (need, need / GB, why))
        if a.execute and free < need:
            problems.append("not enough free space on the vmx drive: %d bytes free, this run "
                            "needs %d bytes (%s); delete something or drop --snapshot-before"
                            % (free, need, why))

    if problems:
        print("\npreflight FAILED, %d problem(s):" % len(problems))
        for problem in problems:
            print("  -", problem)
        raise SystemExit(2)
    print("\npreflight OK")
    return display


def cmd_check(a):
    preflight(a)
    return 0


def _png_pixels(path):
    """(width, height, rgb_bytes) of the PNGs this tool writes through vnc_ctl
    (8-bit RGB, every scanline prefixed with filter byte 0). None when the file
    cannot be parsed as that format."""
    try:
        with open(path, "rb") as handle:
            data = handle.read()
        if data[:8] != b"\x89PNG\r\n\x1a\n":
            return None
        pos = 8
        width = height = None
        idat = bytearray()
        while pos + 12 <= len(data):
            length = int.from_bytes(data[pos:pos + 4], "big")
            kind = data[pos + 4:pos + 8]
            body = data[pos + 8:pos + 8 + length]
            if kind == b"IHDR":
                width = int.from_bytes(body[0:4], "big")
                height = int.from_bytes(body[4:8], "big")
            elif kind == b"IDAT":
                idat += body
            pos += 12 + length
            if kind == b"IEND":
                break
        if width is None or height is None:
            return None
        raw = zlib.decompress(bytes(idat))
        stride = width * 3
        pixels = bytearray()
        for row in range(height):
            start = 1 + row * (stride + 1)
            if raw[start - 1] != 0 or start + stride > len(raw):
                return None
            pixels += raw[start:start + stride]
        return (width, height, bytes(pixels))
    except (OSError, ValueError, zlib.error):
        return None


def _png_pixels_equal(path_a, path_b):
    """True when both files parse as this tool's PNG shape and their pixels are
    identical; anything unparseable counts as different (fail-visible, not
    fail-closed -- a stale frame must never be silently accepted)."""
    a = _png_pixels(path_a)
    b = _png_pixels(path_b)
    if a is None or b is None:
        return False
    return a == b


def shot(v, shots, name, previous=None, keys_sent=False):
    """Take a screenshot at path.

    When `previous` is the previous shot of this stage and a key was sent in
    between, the fresh frame is compared pixel-for-pixel with that file: the
    real console is known to serve stale frames through the official capture
    path (2026-12-15, B-round observation), so an identical frame is re-taken
    after a 2 s pause, at most three times; if it still matches, the file is
    kept as-is and a hint asks the operator to judge the step with a fresh
    settled capture."""
    path = os.path.join(shots, name)
    v.capture_png(path)
    if previous is not None and keys_sent and os.path.isfile(previous):
        for _ in range(3):
            if not _png_pixels_equal(previous, path):
                break
            hint("frame unchanged since the previous shot -- possibly stale; "
                 "re-capturing in 2 s")
            time.sleep(2)
            v.capture_png(path)
        else:
            hint("frame unchanged since the previous shot -- possibly stale; judge "
                 "the step with a fresh settled capture")
    hint("screenshot saved: %s -- look at it to confirm this step" % path)
    return path


def typing_precheck(texts):
    """Before any key event is sent, make sure every string this stage will type
    maps to keysyms cleanly -- the same plan vnc_ctl's type_text builds, so a
    half-typed key sequence cannot happen: the first untypeable character refuses
    the stage with exit 1 before the first key. The segment is named and its
    offending character is shown; a secret string (the admin password) is
    described by position only, never by its characters."""
    from vnc_ctl import _typing_plan
    for label, text, secret in texts:
        try:
            _typing_plan(text)
        except ValueError as error:
            if secret:
                position = len(text)
                for index, character in enumerate(text):
                    try:
                        _typing_plan(character)
                    except ValueError:
                        position = index + 1
                        break
                die("%s cannot be typed reliably: the first untypeable character is "
                    "at position %d; its characters are not shown, and nothing was "
                    "sent" % (label, position), 1)
            die("%s cannot be typed reliably (%s); nothing was sent"
                % (label, error), 1)


def installer_walk(v, shots, pubkey_text, runner, enters):
    """The blind key sequence of the installer, one screenshot after each step
    (02-06), then the "y" that submits, 45 s of install and the progress screenshot
    07. Screenshot 01 belongs to install-prepare; the judgement on 07 is made when
    install-finish or install-retry-y is let through with its token. Key order:
    ENTER through the welcome screen, ENTER on the disk selection, "yes" for the
    ALL-DATA-WILL-BE-ERASED confirmation, then `enters` ENTERs through the screens
    between the erase confirmation and the public key line (17.15.0 verified on
    the real machine on 2026-12-15 that both editions run the same six screens
    there: Hostname / Timezone / Keyboard / Locale / Network mode, N=5), then the
    public key line and "y" for Proceed? [y/N]. Every shot after a key is
    checked against the previous one for staleness (see shot())."""
    step("installer walk: the key order follows the 12-09 flow, screenshot after each step")
    typing_precheck([("erase confirm", "yes\n", False),
                     ("ssh public key line", pubkey_text + "\n", False),
                     ("proceed", "y\n", False)])
    hint("ENTERs before the public key line: %d -- count the prompts between the "
         "erase confirmation (04) and the public key line on the real screen "
         "before trusting N" % enters)
    previous = os.path.join(shots, "01-installer.png")
    v.key(0xFF0D)                    # welcome screen: continue
    runner.nap(1)
    runner.nap(SHOT_SETTLE)          # let the console repaint before the screenshot
    previous = shot(v, shots, "02-continue.png", previous=previous, keys_sent=True)
    v.key(0xFF0D)                    # disk selection
    runner.nap(1)
    runner.nap(SHOT_SETTLE)
    previous = shot(v, shots, "03-disk-selected.png", previous=previous, keys_sent=True)
    v.type_text("yes\n")             # ALL DATA WILL BE ERASED: confirm
    runner.nap(1)
    runner.nap(SHOT_SETTLE)
    previous = shot(v, shots, "04-erase-confirmed.png", previous=previous, keys_sent=True)
    # One ENTER per screen between the erase confirmation and the public key
    # line: 17.15.0 runs the same six screens on both editions (verified on the
    # real machine on 2026-12-15), so the default N is 5.
    for _ in range(enters):
        v.key(0xFF0D)                # ENTER through the screen on the console now
        runner.nap(1)
    runner.nap(1.5)
    runner.nap(SHOT_SETTLE)
    previous = shot(v, shots, "05-sshkey-prompt.png", previous=previous, keys_sent=True)
    v.type_text(pubkey_text + "\n", delay=0.03)   # SSH public key line
    runner.nap(1)
    runner.nap(SHOT_SETTLE)
    previous = shot(v, shots, "06-summary.png", previous=previous, keys_sent=True)
    v.type_text("y\n")               # Proceed? [y/N]
    runner.nap(45)
    runner.nap(SHOT_SETTLE)
    shot(v, shots, "07-install-progress.png", previous=previous, keys_sent=True)


def stage_common(a):
    """What every stage does first: the runner, the guard and the read-only preflight
    (both re-run at every stage start), and the dry-run log. Returns (runner, display,
    iso_digest, shots)."""
    runner = Runner("", not a.execute)
    display = preflight(a)  # guard runs first inside
    runner.display = display
    guard_baseline(a.vmx)
    iso_digest = sha256_of(a.iso)
    shots = os.path.join(SHOTS_ROOT, a.batch)
    # the batch directory is created here, before any write into it: in a real run the
    # first screenshot is taken long before state.json (which makes its own parent), and
    # open_dry_log -- the dry branch's creator -- never runs on --execute
    os.makedirs(shots, exist_ok=True)
    print("\n== %s ==" % a.command)
    print("target machine:", display)
    print("vmx:", os.path.abspath(a.vmx))
    print("ISO sha256:", iso_digest)
    print("batch:", a.batch)
    if a.execute:
        print("\nEXECUTE: this run will really call vmrun, VNC and ssh")
    else:
        open_dry_log(runner, a.batch)
    return runner, display, iso_digest, shots


def cmd_prepare(a):
    runner, display, iso_digest, shots = stage_common(a)
    step("erase confirmation: --confirm must repeat the machine full name exactly")
    if (a.confirm or "").strip() != display:
        die("--confirm does not match the machine full name %r (got %r); type it exactly "
            "as printed above; nothing was changed" % (display, a.confirm), 4)

    step("check whether the machine is running")
    if runner.is_running(a.vmx):
        step("stop the VM hard (vmrun stop hard)")
        runner.vmrun("stop", a.vmx, "hard")
        runner.nap(2)
    else:
        print("already off; skipping the stop")

    step("M3 checks (no baseline machine in the running list, candidate VNC port free on "
         "127.0.0.1) -- run here, after the candidate is off and before anything is changed, "
         "so a refusal leaves the vmx and the snapshots untouched")
    ensure_only_target_running(runner, a.vmx)

    if a.snapshot_before:
        step("take snapshot %r of the current state, before the disk is erased" % a.snapshot_before)
        runner.vmrun("snapshot", a.vmx, a.snapshot_before)

    step("edit the vmx: cdrom to the ISO, cdrom connected, boot cdrom first")
    esc = iso_escape_style(read_vmx_text(a.vmx))
    # an ISO path given relative to the working directory would be written as-is, and
    # VMware resolves relative vmx paths against the vmx's own folder -- no medium there,
    # the machine would boot from disk; write the absolute path (the very file the
    # preflight hashed) and keep the file's backslash escape style, which abspath leaves
    # untouched
    set_vmx_keys(a.vmx, {
        "sata0:1.fileName": os.path.abspath(a.iso).replace("\\", esc),
        "sata0:1.startConnected": "TRUE",
        "bios.bootOrder": "cdrom,hdd",
    }, runner=runner)
    hint("RemoteDisplay.vnc.ip was checked by the preflight and is left untouched")

    step("power on headless (nogui), wait 22 s")
    runner.vmrun("start", a.vmx, "nogui")
    runner.nap(22)

    port = vmx_value(read_vmx_text(a.vmx), "RemoteDisplay.vnc.port")
    if not port or not port.isdigit():
        die("RemoteDisplay.vnc.port missing before screenshot 01; refusing to connect blind")
    v = runner.vnc(int(port))
    try:
        shot01 = shot(v, shots, "01-installer.png")
    finally:
        v.close()

    state = {
        "batch": a.batch,
        "machine": display,
        "iso_sha256": iso_digest,
        "done": ["prepare"],
        "tokens": {},
        "progress": None,
        "retry_count": 0,
    }
    if not runner.dry:
        state["tokens"]["01"] = token_of(shot01)
    save_state(a.batch, state)
    stage_result(runner, shot01, [
        "install-walk --vmx %s --iso %s --sha256sums %s --pubkey %s --batch %s --proceed <token of 01>"
        % (a.vmx, a.iso, a.sha256sums, a.pubkey, a.batch),
    ])
    return 0


def cmd_walk(a):
    runner, display, iso_digest, shots = stage_common(a)
    enters = a.walk_enters
    if enters is None:
        enters = 5
    if not 1 <= enters <= 8:
        die("--walk-enters must be an integer from 1 to 8 (got %d); no key was "
            "sent" % enters, 2)
    check_stage_state(load_state(a.batch), a.batch, display, iso_digest, needs=["prepare"])
    check_proceed(runner, os.path.join(shots, "01-installer.png"), a.proceed)

    if runner.dry:
        pubkey_text = "ssh-ed25519 AAAA dry-run-placeholder fixture-not-a-key"
    else:
        with open(a.pubkey, encoding="utf-8") as handle:
            pubkey_text = handle.read().strip()

    port = vmx_value(read_vmx_text(a.vmx), "RemoteDisplay.vnc.port")
    if not port or not port.isdigit():
        die("RemoteDisplay.vnc.port missing before the installer walk; refusing to blind-type")
    v = runner.vnc(int(port))
    try:
        installer_walk(v, shots, pubkey_text, runner, enters)
    finally:
        v.close()

    shot07 = os.path.join(shots, "07-install-progress.png")
    state = load_state(a.batch)
    state["done"].append("walk")
    state["walk_enters"] = enters
    if not runner.dry:
        state["tokens"]["07"] = token_of(shot07)
        state["progress"] = {"shot": "07-install-progress.png", "token": token_of(shot07)}
    else:
        state["progress"] = {"shot": "07-install-progress.png", "token": None}
    save_state(a.batch, state)
    hint("compare 07 with the screen: the install must really have finished")
    stage_result(runner, shot07, [
        "install-finish --vmx %s --iso %s --sha256sums %s --pubkey %s --batch %s --proceed <token of 07>"
        % (a.vmx, a.iso, a.sha256sums, a.pubkey, a.batch),
        "(if the install did not advance, instead: install-retry-y --proceed <token of 07>)",
    ])
    return 0


def cmd_retry_y(a):
    runner, display, iso_digest, shots = stage_common(a)
    state = load_state(a.batch)
    check_stage_state(state, a.batch, display, iso_digest, needs=["walk"])
    progress = state.get("progress") or {}
    current = progress.get("shot") or "07-install-progress.png"
    check_proceed(runner, os.path.join(shots, current), a.proceed)

    number = int(state.get("retry_count") or 0) + 1
    name = "07-install-progress-retry-%d.png" % number

    port = vmx_value(read_vmx_text(a.vmx), "RemoteDisplay.vnc.port")
    if not port or not port.isdigit():
        die("RemoteDisplay.vnc.port missing before the retry; refusing to blind-type")
    typing_precheck([("proceed retry", "y\n", False)])
    v = runner.vnc(int(port))
    try:
        step("typing y once more (the 12-09 retry), then waiting 45 s")
        v.type_text("y\n")
        runner.nap(45)
        shot_new = shot(v, shots, name, previous=os.path.join(shots, current),
                    keys_sent=True)
    finally:
        v.close()

    state["done"].append("retry-y")
    state["retry_count"] = number
    state["tokens"]["07"] = None if runner.dry else token_of(shot_new)
    state["progress"] = {"shot": name, "token": None if runner.dry else token_of(shot_new)}
    save_state(a.batch, state)
    hint("compare %s with the screen: has the install advanced now?" % name)
    stage_result(runner, shot_new, [
        "install-finish --vmx %s --iso %s --sha256sums %s --pubkey %s --batch %s --proceed <token of %s>"
        % (a.vmx, a.iso, a.sha256sums, a.pubkey, a.batch, name),
        "(still not finished? run install-retry-y again with the token of %s)" % name,
    ])
    return 0


def cmd_finish(a):
    runner, display, iso_digest, shots = stage_common(a)
    state = load_state(a.batch)
    check_stage_state(state, a.batch, display, iso_digest, needs=["walk"])
    progress = state.get("progress") or {}
    current = progress.get("shot") or "07-install-progress.png"
    check_proceed(runner, os.path.join(shots, current), a.proceed)

    step("stop the VM hard, before booting from disk")
    if runner.is_running(a.vmx):
        runner.vmrun("stop", a.vmx, "hard")
        runner.nap(2)
    else:
        print("already off; skipping the stop")

    step("M3 checks (no baseline machine in the running list, candidate VNC port free on "
         "127.0.0.1) -- run here, after the candidate is off and before the vmx is restored, "
         "so a refusal leaves the vmx untouched")
    ensure_only_target_running(runner, a.vmx)

    step("restore the vmx: cdrom disconnected, boot disk first")
    set_vmx_keys(a.vmx, {
        "sata0:1.startConnected": "FALSE",
        "bios.bootOrder": "hdd,cdrom",
    }, runner=runner)

    step("power on headless for the first boot, wait 28 s")
    runner.vmrun("start", a.vmx, "nogui")
    runner.nap(28)

    port = vmx_value(read_vmx_text(a.vmx), "RemoteDisplay.vnc.port")
    if not port or not port.isdigit():
        die("RemoteDisplay.vnc.port missing before screenshot 09; refusing to connect blind")
    v = runner.vnc(int(port))
    try:
        shot09 = shot(v, shots, "09-firstboot.png")
    finally:
        v.close()

    state = load_state(a.batch)
    state["done"].append("finish")
    state["tokens"]["09"] = None if runner.dry else token_of(shot09)
    save_state(a.batch, state)
    hint("look at 09: the first-boot wizard must be waiting for input")
    stage_result(runner, shot09, [
        "install-setup --vmx %s --iso %s --sha256sums %s --pubkey %s --batch %s --proceed <token of 09>"
        % (a.vmx, a.iso, a.sha256sums, a.pubkey, a.batch),
    ])
    return 0


def cmd_setup(a):
    runner, display, iso_digest, shots = stage_common(a)
    # checked before anything external happens: a missing fixture password must stop
    # the stage at the door, not after the VNC connection is already open
    if not runner.dry and not os.environ.get(FIXTURE_PASSWORD_ENV):
        die("the first-boot admin password is not available: set the environment variable "
            "%s (the throwaway fixture credential; it is never logged or written)" % FIXTURE_PASSWORD_ENV, 1)
    check_stage_state(load_state(a.batch), a.batch, display, iso_digest, needs=["finish"])
    check_proceed(runner, os.path.join(shots, "09-firstboot.png"), a.proceed)

    port = vmx_value(read_vmx_text(a.vmx), "RemoteDisplay.vnc.port")
    if not port or not port.isdigit():
        die("RemoteDisplay.vnc.port missing before the first-boot setup; refusing to blind-type")
    v = runner.vnc(int(port))
    try:
        step("first-boot wizard: type the admin password twice, Enter after each, wait 10 s")
        if runner.dry:
            runner.record("[dry] typing a shape placeholder instead of the fixture password "
                          "(value never logged)")
            password = DRY_PASSWORD_PLACEHOLDER
        else:
            password = fixture_password()
            print("password source: environment variable %s; shape: %d characters; "
                  "the value is not printed, logged or written anywhere"
                  % (FIXTURE_PASSWORD_ENV, len(password)))
        typing_precheck([("first-boot admin password", password, True)])
        v.type_text(password)
        v.key(0xFF0D)                    # Enter: the setup gate only switches to the
        runner.nap(1)                    # confirm field on RETURN (GATE_MODE_SETUP
        v.type_text(password)            # never acts on Tab), then give it a moment
        v.key(0xFF0D)                    # Enter: compare and submit
        runner.nap(10)
        shot10 = shot(v, shots, "10-after-setup.png",
                      previous=os.path.join(shots, "09-firstboot.png"), keys_sent=True)
    finally:
        v.close()

    state = load_state(a.batch)
    state["done"].append("setup")
    state["tokens"]["10"] = None if runner.dry else token_of(shot10)
    save_state(a.batch, state)
    hint("look at 10: the state after the first-boot wizard")
    stage_result(runner, shot10, [
        "start --vmx %s --batch %s --known-hosts <a fresh known-hosts file> --execute"
        % (a.vmx, a.batch),
        "(--address and --expect are optional; start is still a dry run without --execute)",
    ])
    return 0


def leased(mac):
    """Last address the VMware DHCP server leased to this hardware address."""
    try:
        with open(LEASES, encoding="utf-8", errors="replace") as handle:
            text = handle.read()
    except OSError as error:
        print("cannot read the leases file:", error)
        return None
    found = re.findall(r"lease ([0-9.]+) \{[^}]*?hardware ethernet " + re.escape(mac) + ";", text, re.S)
    return found[-1] if found else None


def parse_sha_output(stdout):
    got = {}
    for line in stdout.splitlines():
        found = re.match(r"^([0-9a-fA-F]{64})\s+\*?(.+?)\s*$", line.strip())
        if found:
            got[found.group(2)] = found.group(1).lower()
    return got


def cmd_start(a):
    runner = Runner("", not a.execute)
    text = read_vmx_text(a.vmx)
    display = guard_baseline(a.vmx)
    runner.display = display
    if a.execute:
        print("\nEXECUTE: this run will really call vmrun, VNC and ssh")
    if not os.path.isfile(VMRUN) and not runner.dry:
        die("vmrun.exe not found: %s" % VMRUN)
    mac = vmx_value(text, "ethernet0.address")
    if not mac:
        die("no ethernet0.address in the vmx; cannot look up the DHCP lease")
    known_hosts = a.known_hosts
    if os.path.isdir(known_hosts):
        die("--known-hosts points at a directory, a file is needed: %s" % known_hosts)
    parent = os.path.dirname(os.path.abspath(known_hosts))
    if not os.path.isdir(parent):
        die("folder of --known-hosts does not exist: %s" % parent)
    # S3: a reinstall gets its own fresh known-hosts file; the live file of an in-use
    # channel is refused here (only the paths are compared, the files are never read).
    refuse_live_known_hosts(known_hosts)
    print("batch:", a.batch)
    if os.path.exists(known_hosts):
        print("known-hosts file already exists; ssh keeps appending to it, it is never overwritten")
    if runner.dry:
        open_dry_log(runner, a.batch)

    step("power on headless if not running (vmrun list, then start nogui)")
    if not runner.is_running(a.vmx):
        ensure_only_target_running(runner, a.vmx)
        runner.vmrun("start", a.vmx, "nogui")

    address = a.address
    step("poll the VMware DHCP lease for %s (60 x 2 s)" % mac)
    if runner.dry:
        address = address or DRY_ADDRESS
        if address == DRY_ADDRESS:
            runner.record("[dry] DHCP lease lookup skipped; logging the documentation address %s"
                          % DRY_ADDRESS)
    else:
        for _ in range(60):
            address = address or leased(mac)
            if address:
                break
            time.sleep(2)
    print("candidate address:", address)
    if not address:
        print("no lease found; rerun with --address <address> to skip the lookup")
        return 2
    print("the address is printed here only, it is not written to any file")

    target = SSH_USER + "@" + address
    ssh_base = ["ssh", "-i", SSH_KEY,
                "-o", "UserKnownHostsFile=" + known_hosts,
                "-o", "ConnectTimeout=5"]
    step("first connection, so the host key can be recorded in the new known-hosts file")
    print("known-hosts file:", known_hosts)
    print("StrictHostKeyChecking=accept-new: a brand-new known-hosts file accepts and records")
    print("the host key automatically; if that file already holds a different key for the same")
    print("host, ssh refuses the connection and nothing is changed -- redo with a fresh file.")
    print("the live known-hosts file of the accept channel is never touched.")
    runner.ssh(ssh_base + ["-o", "StrictHostKeyChecking=accept-new", target, "true"],
               capture=False, purpose="first-connect: ")

    verify = verify_paths(a.expect)
    command = ssh_base + ["-o", "BatchMode=yes", target,
                          "hostname; uptime -p; cat /proc/cmdline | cut -c1-80; "
                          "sha256sum " + " ".join(verify)]
    step("poll ssh and verify %d file(s) (60 x 3 s)" % len(verify))
    if runner.dry:
        runner.ssh(command, purpose="poll: ")
        runner.record("[dry] poll loop: 60 x 3 s of the same ssh call as above")
        if a.expect:
            print("[dry] expected-list check skipped in a dry run (no machine to read from)")
        else:
            print("not verified against an expected list")
        print("use:  AIK_VM=%s AIK_VM_SSH=%s" % (display, target))
        return 0

    result = None
    for _ in range(60):
        result = runner.ssh(command, capture=True)
        if result is not None and result.returncode == 0:
            print(result.stdout)
            break
        time.sleep(3)
    if result is None or result.returncode != 0:
        if result is not None and result.returncode != 255:
            stderr_lines = (result.stderr or "").strip().splitlines()
            tail = stderr_lines[-1].strip()[:200] if stderr_lines else ""
            print("verification failed:", tail)
            print("the ssh connection is up (exit %d); the remote verification command "
                  "itself failed" % result.returncode)
            print("if this build has no %s, point --expect at a list of the files it "
                  "actually has" % DEFAULT_VERIFY_PATHS[2])
            return 1
        print("ssh did not come up:", (result.stderr if result else "").strip()[:200])
        print("if the host key was refused at the first connection, delete %s and rerun" % known_hosts)
        return 1

    if a.expect:
        expects = load_expect(a.expect)
        got = parse_sha_output(result.stdout)
        mismatches = expect_mismatches(expects, got)
        extra = [path for path in got if path not in expects]
        if extra:
            print("note: machine reports %d file(s) not in the expected list: %s" % (len(extra), extra))
        if mismatches:
            print("\nexpected-list check FAILED, %d problem(s):" % len(mismatches))
            for line in mismatches:
                print("  -", line)
            return 1
        print("expected-list check passed (%d file(s))" % len(expects))
    else:
        print("not verified against an expected list")
    print("use:  AIK_VM=%s AIK_VM_SSH=%s" % (display, target))
    return 0


def build_parser():
    parser = argparse.ArgumentParser(
        prog="reinstall_candidate.py",
        description="Reinstall the candidate VM from a desktop ISO, staged and "
                    "non-interactive: install-prepare, install-walk, install-retry-y, "
                    "install-finish, install-setup, plus check and start. Only the "
                    "candidate machine is accepted; the baseline machine is refused "
                    "before anything can change VM state. A stage only runs with "
                    "--proceed set to the first 16 hex chars of sha256 of the previous "
                    "stage's key screenshot (install-prepare instead needs --confirm "
                    "<machine full name>); a missing or wrong token exits 4 and does "
                    "nothing. Before any power-on the running list must hold no baseline "
                    "machine (exit 3) and the candidate's VNC port must be free on "
                    "127.0.0.1 (exit 3); any other running machine only gets a note. "
                    "Every stage re-runs the guard and the read-only "
                    "preflight and checks reinstall/<batch>/state.json against the "
                    "current machine and ISO. All subcommands are DRY RUNS by default; "
                    "--execute is required to really call vmrun, VNC and ssh. All "
                    "paths are explicit; there are no defaults.")
    sub = parser.add_subparsers(dest="command", required=True)

    common = argparse.ArgumentParser(add_help=False)
    common.add_argument("--vmx", required=True,
                        help="full Windows path of the candidate VM's .vmx (no default)")
    common.add_argument("--iso", required=True,
                        help="Windows path of the desktop ISO to install (no default)")
    common.add_argument("--sha256sums", required=True,
                        help="SHA256SUMS file that matches the ISO (no default)")
    common.add_argument("--pubkey", required=True,
                        help="SSH public key file injected into the installer (no default)")
    common.add_argument("--execute", action="store_true",
                        help="REALLY call vmrun, VNC and ssh. Without this flag every "
                             "subcommand is a dry run: every would-be call is only "
                             "recorded to the terminal and reinstall/<batch>/dry-run.txt, "
                             "and the proceed tokens auto-confirm")

    sub.add_parser("check", parents=[common],
                   help="read-only preflight: prints vmx keys and byte stats, snapshots, "
                        "ISO sha256, free space of the vmx drive")

    prepare = sub.add_parser("install-prepare", parents=[common],
                             help="stage 1: preflight, --confirm <machine full name>, stop, "
                                  "optional snapshot, cdrom to the ISO, headless boot, 22 s, "
                                  "screenshot 01; dry run unless --execute")
    prepare.add_argument("--batch", required=True,
                         help="batch name; screenshots and state.json go to reinstall/<batch>/")
    prepare.add_argument("--confirm", default=None, metavar="MACHINE-NAME",
                         help="the machine full name, exactly as printed by the preflight "
                              "(the erase confirmation); a missing or different name exits 4 "
                              "and nothing is changed")
    prepare.add_argument("--snapshot-before", default=None, metavar="NAME",
                         help="optional snapshot of the current state, taken before the erase")

    walk = sub.add_parser("install-walk", parents=[common],
                          help="stage 2: --proceed <token of 01>, the installer key sequence "
                               "with screenshots 02-06, the y that submits, 45 s, screenshot 07; "
                               "dry run unless --execute")
    walk.add_argument("--batch", required=True,
                      help="batch name; must be the batch install-prepare wrote")
    walk.add_argument("--proceed", default=None, metavar="TOKEN",
                      help="first 16 hex chars of sha256 of 01-installer.png (the previous "
                           "stage's key screenshot); missing or wrong exits 4, nothing is done")
    walk.add_argument("--walk-enters", type=int, default=None, metavar="N",
                      help="number of ENTERs between the erase confirmation and the "
                           "public key line (1-8; default 5 = the six screens verified "
                           "on the real machine on 2026-12-15 for both editions). "
                           "Outside 1-8 exits 2, nothing is done")

    retry = sub.add_parser("install-retry-y", parents=[common],
                           help="the 12-09 retry as its own stage: --proceed <token of 07>, "
                                "type y once more, 45 s, another progress screenshot; "
                                "dry run unless --execute")
    retry.add_argument("--batch", required=True,
                       help="batch name; must be the batch install-prepare wrote")
    retry.add_argument("--proceed", default=None, metavar="TOKEN",
                       help="first 16 hex chars of sha256 of the latest progress screenshot "
                            "(07-install-progress.png or the newest retry); missing or wrong "
                            "exits 4, nothing is done")

    finish = sub.add_parser("install-finish", parents=[common],
                            help="stage 3: --proceed <token of 07>, stop, restore the vmx boot "
                                 "keys, headless boot, 28 s, screenshot 09; dry run unless --execute")
    finish.add_argument("--batch", required=True,
                        help="batch name; must be the batch install-prepare wrote")
    finish.add_argument("--proceed", default=None, metavar="TOKEN",
                        help="first 16 hex chars of sha256 of the latest progress screenshot; "
                             "missing or wrong exits 4, nothing is done")

    setup = sub.add_parser("install-setup", parents=[common],
                           help="stage 4: --proceed <token of 09>, type the first-boot admin "
                                "password twice (Enter after each), 10 s, screenshot 10; "
                                "dry run unless --execute")
    setup.add_argument("--batch", required=True,
                       help="batch name; must be the batch install-prepare wrote")
    setup.add_argument("--proceed", default=None, metavar="TOKEN",
                       help="first 16 hex chars of sha256 of 09-firstboot.png; missing or "
                            "wrong exits 4, nothing is done")

    start = sub.add_parser("start", help="headless power-on, DHCP address, file verification; "
                                         "dry run unless --execute is given")
    start.add_argument("--vmx", required=True, help="full Windows path of the candidate .vmx")
    start.add_argument("--batch", required=True, help="batch name, echoed in the messages")
    start.add_argument("--known-hosts", required=True,
                       help="NEW known-hosts file for this reinstall (the old one is never "
                            "touched; a live cand_known_hosts (tools/bin/ under the repo "
                            "root, or the old accept/bin/) is refused)")
    start.add_argument("--address", default=None,
                       help="skip the DHCP lease lookup and use this address")
    start.add_argument("--expect", default=None, metavar="FILE",
                       help="expected sha256 list, one 'sha256<two spaces>path' per line; "
                            "a mismatch exits non-zero and names the file")
    start.add_argument("--execute", action="store_true",
                       help="REALLY call vmrun and ssh. Without this flag start is a dry run: "
                            "every would-be call is only recorded to reinstall/<batch>/dry-run.txt")

    return parser


def main(argv=None):
    try:
        sys.stdout.reconfigure(encoding="utf-8", errors="replace")
        sys.stderr.reconfigure(encoding="utf-8", errors="replace")
    except AttributeError:
        pass
    parser = build_parser()
    args = parser.parse_args(argv)
    handlers = {
        "check": cmd_check,
        "install-prepare": cmd_prepare,
        "install-walk": cmd_walk,
        "install-retry-y": cmd_retry_y,
        "install-finish": cmd_finish,
        "install-setup": cmd_setup,
        "start": cmd_start,
    }
    return handlers[args.command](args)


if __name__ == "__main__":
    sys.exit(main())
