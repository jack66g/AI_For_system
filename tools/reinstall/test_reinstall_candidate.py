#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""reinstall_candidate.py 自测（批次目录 / 相对 ISO 绝对化 / install-setup 键序 /
start 核验对象与失败分类；2026-12-15）。

全部离线：不连 vmrun、ssh、VNC，不碰网络与虚拟机——外呼一律走干跑记录或本文件
注入的假对象。Windows 宿主与 Linux 都能跑：

    python -I -B -X utf8 test_reinstall_candidate.py

夹具全是不像密钥的假值；打印的绝对路径都按工具自身的习惯把用户段抹成
<user>。结尾打印 SUMMARY: pass=N fail=M，全绿退出码 0。

覆盖：
  1  stage_common 干跑后批次目录存在
  2  stage_common 真跑分支（--execute）返回后批次目录已自建且此刻为空
     （stage_common 的真跑分支不触任何外部调用，安全）
  3  相对路径 --iso 干跑后，记录的 vmx 写入值是绝对路径（= 预检哈希的那个文件）
  4  install-setup 干跑键序恰为 type, RETURN, type, RETURN（无 Tab）
  5  start 不给 --expect：核验对象是桌面版三件，顺序固定
  6  start 给两件 console 清单：核验对象取清单路径、按清单顺序
  7  start 干跑（无 --expect）记录的 poll ssh 命令含三件路径、按序
  8  start 干跑（--expect 两件）记录的 poll ssh 命令含两件路径、按序、无桌面版件
  9  ssh 恒退 255 → 分类为「ssh did not come up」，不出 verification failed，退 1
 10  ssh 恒退 1 → 分类为「verification failed:」+ stderr 最后一行，不出
     ssh did not come up，退 1
 11  verification failed 的 stderr 最后一行截到 200 字符
 12  --known-hosts 指向在用 known_hosts 文件 → 拒（退出 1）
 13  --known-hosts 给批次新文件（存在或不存在）→ 放行
 14  --known-hosts 指向禁用位置、而该位置当前不存在 → 仍拒（fail-closed）
 15  禁用位置常量恰为旧 accept/bin 与现 tools/bin 两个推导路径
"""
import contextlib
import hashlib
import importlib.util
import io
import json
import os
import re
import shutil
import sys
import tempfile
import types

HERE = os.path.dirname(os.path.abspath(__file__))
MODULE = os.path.join(HERE, "reinstall_candidate.py")
TARGET_NAME = "AIKernel-gui-candidate-01"
USER_RE = re.compile(r"(?i)(users)([\\/])[^\\/]+([\\/])")

VMX_TEXT = (
    'displayName = "%s"\n'
    'config.version = "8"\n'
    'sata0:1.present = "TRUE"\n'
    'sata0:1.fileName = "FIXTURE-PLACEHOLDER.iso"\n'
    'sata0:1.startConnected = "FALSE"\n'
    'RemoteDisplay.vnc.port = "5901"\n'
    'RemoteDisplay.vnc.ip = "127.0.0.1"\n'
    'RemoteDisplay.vnc.enabled = "TRUE"\n'
    'bios.bootOrder = "hdd,cdrom"\n'
    'ethernet0.address = "FIXTURE-NOT-A-MAC"\n'
)

CONSOLE_SUMS = (
    "0123456789abcdef0123456789abcdef0123456789abcdef0123456789abcdef"
    "  /usr/local/bin/occ\n"
    "fedcba9876543210fedcba9876543210fedcba9876543210fedcba9876543210"
    "  /usr/local/libexec/aikernel/aik-seat-display\n"
)

PASS = []
FAIL = []


def mask(text):
    return USER_RE.sub(r"\1\2<user>\3", text)


def check(name, condition, detail=""):
    if condition:
        PASS.append(name)
        print("PASS %s" % name)
    else:
        FAIL.append(name)
        print("FAIL %s%s" % (name, (": " + detail) if detail else ""))


def load_module():
    spec = importlib.util.spec_from_file_location("reinstall_candidate_under_test", MODULE)
    module = importlib.util.module_from_spec(spec)
    sys.modules[spec.name] = module
    spec.loader.exec_module(module)
    return module


class Args(object):
    pass


def make_fixture(root, sums_text=None):
    """Fake vmx / iso / SHA256SUMS / pubkey; returns their paths. All values are
    placeholders that look nothing like credentials."""
    os.makedirs(root, exist_ok=True)
    vmx = os.path.join(root, "fixture-candidate.vmx")
    with open(vmx, "w", encoding="utf-8", newline="\n") as handle:
        handle.write(VMX_TEXT % TARGET_NAME)
    iso = os.path.join(root, "fixture.iso")
    with open(iso, "wb") as handle:
        handle.write(b"fixture iso bytes, not an installer\n")
    with open(iso, "rb") as handle:
        digest = hashlib.sha256(handle.read()).hexdigest()
    sums = os.path.join(root, "SHA256SUMS")
    with open(sums, "w", encoding="utf-8", newline="\n") as handle:
        handle.write(sums_text if sums_text is not None
                     else "%s  fixture.iso\n" % digest)
    pubkey = os.path.join(root, "fixture.pub")
    with open(pubkey, "w", encoding="utf-8", newline="\n") as handle:
        handle.write("ssh-ed25519 AAAA fixture-not-a-key\n")
    # a file that only needs to exist so the non-dry vmrun presence check passes
    fake_vmrun = os.path.join(root, "fixture-vmrun-not-a-real-binary")
    with open(fake_vmrun, "wb"):
        pass
    return {"root": root, "vmx": vmx, "iso": iso, "sums": sums,
            "pubkey": pubkey, "fake_vmrun": fake_vmrun}


def start_args(module, fix, expect=None, execute=True):
    a = Args()
    a.vmx = fix["vmx"]
    a.batch = "fixture-batch"
    a.known_hosts = os.path.join(fix["root"], "fixture-known-hosts")
    a.address = module.DRY_ADDRESS
    a.expect = expect
    a.execute = execute
    return a


class FakeRunner(object):
    """Stands in for Runner: never touches vmrun/ssh/network, records ssh calls,
    hands back canned results."""

    def __init__(self, display, dry=False, log_path=None, rc=0, out="", err=""):
        self.display = display
        self.dry = dry
        self.log_path = log_path
        self.rc = rc
        self.out = out
        self.err = err
        self.ssh_calls = []

    def record(self, text):
        pass

    def nap(self, seconds):
        pass

    def vmrun(self, *args, check=True):
        return None

    def is_running(self, vmx):
        return True

    def ssh(self, args, capture=True, purpose=""):
        self.ssh_calls.append((purpose, list(args)))
        return types.SimpleNamespace(returncode=self.rc, stdout=self.out,
                                     stderr=self.err)

    def vnc(self, port):
        raise AssertionError("start must not touch VNC")


def run_start(module, fix, runner, expect=None, execute=True):
    a = start_args(module, fix, expect=expect, execute=execute)
    buf = io.StringIO()
    code = 0
    error = None
    try:
        with contextlib.redirect_stdout(buf):
            code = module.cmd_start(a)
    except SystemExit as exit_error:
        error = exit_error
    return code, error, buf.getvalue()


def poll_command(runner):
    for purpose, args in runner.ssh_calls:
        if purpose == "poll: ":
            return args[-1]
    return None


def case_1_dry_batch_dir():
    module = load_module()
    root = tempfile.mkdtemp(prefix="rc-selftest-")
    try:
        fix = make_fixture(os.path.join(root, "fixture"))
        module.SHOTS_ROOT = os.path.join(root, "shots")
        a = Args()
        a.vmx = fix["vmx"]
        a.iso = fix["iso"]
        a.sha256sums = fix["sums"]
        a.pubkey = fix["pubkey"]
        a.batch = "batch-dry"
        a.execute = False
        a.command = "install-prepare"
        a.confirm = TARGET_NAME
        a.snapshot_before = None
        a.proceed = None
        batch_dir = os.path.join(module.SHOTS_ROOT, "batch-dry")
        code, error, _ = 0, None, None
        buf = io.StringIO()
        try:
            with contextlib.redirect_stdout(buf):
                module.stage_common(a)
        except SystemExit as exit_error:
            error = exit_error
        check("1 stage_common dry creates the batch dir",
              error is None and os.path.isdir(batch_dir)
              and os.path.isfile(os.path.join(batch_dir, "dry-run.txt")),
              mask(buf.getvalue()[-400:]) if error else "")
    finally:
        shutil.rmtree(root, ignore_errors=True)


def case_2_exec_batch_dir():
    module = load_module()
    root = tempfile.mkdtemp(prefix="rc-selftest-")
    try:
        fix = make_fixture(os.path.join(root, "fixture"))
        module.SHOTS_ROOT = os.path.join(root, "shots")
        a = Args()
        a.vmx = fix["vmx"]
        a.iso = fix["iso"]
        a.sha256sums = fix["sums"]
        a.pubkey = fix["pubkey"]
        a.batch = "batch-exec"
        a.execute = True
        a.command = "install-prepare"
        a.confirm = TARGET_NAME
        a.snapshot_before = None
        a.proceed = None
        batch_dir = os.path.join(module.SHOTS_ROOT, "batch-exec")
        error = None
        buf = io.StringIO()
        try:
            with contextlib.redirect_stdout(buf):
                module.stage_common(a)
        except SystemExit as exit_error:
            error = exit_error
        check("2 stage_common execute creates an empty batch dir",
              error is None and os.path.isdir(batch_dir) and not os.listdir(batch_dir),
              mask(buf.getvalue()[-400:]) if error else "")
    finally:
        shutil.rmtree(root, ignore_errors=True)


def case_3_relative_iso_absolute():
    module = load_module()
    root = tempfile.mkdtemp(prefix="rc-selftest-")
    previous = os.getcwd()
    try:
        fix = make_fixture(os.path.join(root, "fixture"))
        module.SHOTS_ROOT = os.path.join(root, "shots")
        a = Args()
        a.vmx = fix["vmx"]
        a.iso = "fixture.iso"
        a.sha256sums = fix["sums"]
        a.pubkey = fix["pubkey"]
        a.batch = "batch-rel"
        a.execute = False
        a.command = "install-prepare"
        a.confirm = TARGET_NAME
        a.snapshot_before = None
        a.proceed = None
        os.chdir(fix["root"])
        buf = io.StringIO()
        error = None
        try:
            with contextlib.redirect_stdout(buf):
                module.cmd_prepare(a)
        except SystemExit as exit_error:
            error = exit_error
        found = None
        for line in buf.getvalue().splitlines():
            if "vmx edit" in line and "sata0:1.fileName" in line:
                found = line.rsplit(" -> ", 1)[-1].strip()
        check("3 relative --iso is written absolute",
              error is None and found is not None and os.path.isabs(found)
              and os.path.normcase(found) == os.path.normcase(fix["iso"]),
              "recorded value: %s" % (mask(found) if found else "(none)"))
    finally:
        os.chdir(previous)
        shutil.rmtree(root, ignore_errors=True)


def case_4_setup_key_sequence():
    module = load_module()
    root = tempfile.mkdtemp(prefix="rc-selftest-")
    try:
        fix = make_fixture(os.path.join(root, "fixture"))
        module.SHOTS_ROOT = os.path.join(root, "shots")
        batch = "setup-dry"
        batch_dir = os.path.join(module.SHOTS_ROOT, batch)
        os.makedirs(batch_dir)
        with open(fix["iso"], "rb") as handle:
            digest = hashlib.sha256(handle.read()).hexdigest()
        state = {"batch": batch, "machine": TARGET_NAME, "iso_sha256": digest,
                 "done": ["prepare", "walk", "finish"], "tokens": {},
                 "progress": None, "retry_count": 0}
        with open(os.path.join(batch_dir, "state.json"), "w",
                  encoding="utf-8", newline="\n") as handle:
            json.dump(state, handle, indent=2, sort_keys=True)
            handle.write("\n")
        a = Args()
        a.vmx = fix["vmx"]
        a.iso = fix["iso"]
        a.sha256sums = fix["sums"]
        a.pubkey = fix["pubkey"]
        a.batch = batch
        a.execute = False
        a.command = "install-setup"
        a.proceed = None
        buf = io.StringIO()
        error = None
        try:
            with contextlib.redirect_stdout(buf):
                module.cmd_setup(a)
        except SystemExit as exit_error:
            error = exit_error
        with open(os.path.join(batch_dir, "dry-run.txt"), encoding="utf-8") as handle:
            seq = [line.rstrip("\n") for line in handle
                   if "[dry] vnc type" in line or "[dry] vnc key" in line]
        keys = [line.split("vnc key ")[-1] for line in seq if "vnc key" in line]
        types = sum(1 for line in seq if "vnc type" in line)
        tab_free = not any("0xFF09" in line for line in seq)
        check("4 install-setup dry keys are type, RETURN, type, RETURN",
              error is None and types == 2 and keys == ["0xFF0D", "0xFF0D"]
              and tab_free,
              "types=%d keys=%r tab_free=%s" % (types, keys, tab_free))
    finally:
        shutil.rmtree(root, ignore_errors=True)


def case_5_verify_paths_default():
    module = load_module()
    got = module.verify_paths(None)
    check("5 no --expect verifies the desktop three in order",
          got == list(module.DEFAULT_VERIFY_PATHS), "got %r" % (got,))


def case_6_verify_paths_expect():
    module = load_module()
    root = tempfile.mkdtemp(prefix="rc-selftest-")
    try:
        expect = os.path.join(root, "console.expect")
        with open(expect, "w", encoding="utf-8", newline="\n") as handle:
            handle.write(CONSOLE_SUMS)
        got = module.verify_paths(expect)
        want = ["/usr/local/bin/occ",
                "/usr/local/libexec/aikernel/aik-seat-display"]
        check("6 --expect verifies the listed paths in file order",
              got == want, "got %r" % (got,))
    finally:
        shutil.rmtree(root, ignore_errors=True)


def case_7_start_dry_default_command():
    module = load_module()
    root = tempfile.mkdtemp(prefix="rc-selftest-")
    try:
        fix = make_fixture(os.path.join(root, "fixture"))
        runner = FakeRunner("fixture", dry=True)
        module.Runner = lambda display, dry, log_path=None: runner
        code, error, _ = run_start(module, fix, runner, expect=None, execute=False)
        command = poll_command(runner)
        three = module.DEFAULT_VERIFY_PATHS
        in_order = command is not None and all(
            command.find(path) >= 0 for path in three
        ) and command.find(three[0]) < command.find(three[1]) < command.find(three[2])
        check("7 start dry run hashes the desktop three in order",
              error is None and code == 0 and in_order,
              "command tail: %s" % (mask(command[-160:]) if command else "(none)"))
    finally:
        shutil.rmtree(root, ignore_errors=True)


def case_8_start_dry_console_command():
    module = load_module()
    root = tempfile.mkdtemp(prefix="rc-selftest-")
    try:
        fix = make_fixture(os.path.join(root, "fixture"))
        expect = os.path.join(root, "console.expect")
        with open(expect, "w", encoding="utf-8", newline="\n") as handle:
            handle.write(CONSOLE_SUMS)
        runner = FakeRunner("fixture", dry=True)
        module.Runner = lambda display, dry, log_path=None: runner
        code, error, _ = run_start(module, fix, runner, expect=expect, execute=False)
        command = poll_command(runner)
        desktop = module.DEFAULT_VERIFY_PATHS[2]
        occ = command.find("/usr/local/bin/occ") if command else -1
        seat = command.find("/usr/local/libexec/aikernel/aik-seat-display") if command else -1
        check("8 start dry run with a console list hashes its two paths only",
              error is None and code == 0 and command is not None
              and 0 <= occ < seat and command.find(desktop) < 0,
              "command tail: %s" % (mask(command[-160:]) if command else "(none)"))
    finally:
        shutil.rmtree(root, ignore_errors=True)


def case_9_ssh_255():
    module = load_module()
    root = tempfile.mkdtemp(prefix="rc-selftest-")
    try:
        fix = make_fixture(os.path.join(root, "fixture"))
        runner = FakeRunner("fixture", dry=False, rc=255,
                            err="ssh: connect to host port 22: timed out")
        module.Runner = lambda display, dry, log_path=None: runner
        module.VMRUN = fix["fake_vmrun"]
        module.time = types.SimpleNamespace(sleep=lambda seconds: None)
        code, error, out = run_start(module, fix, runner, expect=None)
        check("9 ssh exit 255 is reported as a missing connection",
              error is None and code == 1 and "ssh did not come up" in out
              and "verification failed" not in out,
              mask(out[-300:]))
    finally:
        shutil.rmtree(root, ignore_errors=True)


def case_10_and_11_verification_failure():
    module = load_module()
    root = tempfile.mkdtemp(prefix="rc-selftest-")
    try:
        fix = make_fixture(os.path.join(root, "fixture"))
        long_line = "sha256sum: /usr/local/libexec/aikernel/desktop/aik-desktop-graphics: " \
                    "No such file or directory " + "x" * 260
        runner = FakeRunner("fixture", dry=False, rc=1,
                            err="some earlier warning\n" + long_line)
        module.Runner = lambda display, dry, log_path=None: runner
        module.VMRUN = fix["fake_vmrun"]
        module.time = types.SimpleNamespace(sleep=lambda seconds: None)
        code, error, out = run_start(module, fix, runner, expect=None)
        lines = [line for line in out.splitlines() if line.startswith("verification failed:")]
        tail = lines[0][len("verification failed: "):] if lines else ""
        check("10 other non-zero exits are reported as verification failed",
              error is None and code == 1 and lines
              and "ssh did not come up" not in out
              and tail.startswith("sha256sum:"),
              mask(out[-300:]))
        check("11 the verification stderr line is truncated to 200 chars",
              len(tail) <= 200 and len(long_line.strip()[:200]) == 200
              and tail == long_line.strip()[:200],
              "tail length %d" % len(tail))
    finally:
        shutil.rmtree(root, ignore_errors=True)


def case_12_live_known_hosts_refused():
    module = load_module()
    root = tempfile.mkdtemp(prefix="rc-selftest-")
    try:
        fix = make_fixture(os.path.join(root, "fixture"))
        live = os.path.join(root, "tools", "bin", "cand_known_hosts")
        os.makedirs(os.path.dirname(live))
        with open(live, "w", encoding="utf-8", newline="\n") as handle:
            handle.write("fixture known-hosts lines, never read by the script\n")
        module.FORBIDDEN_KNOWN_HOSTS_PATHS = (
            os.path.normcase(os.path.realpath(live)),)
        error = None
        with contextlib.redirect_stderr(io.StringIO()):
            try:
                module.refuse_live_known_hosts(live)
            except SystemExit as exit_error:
                error = exit_error
        check("12 a live known-hosts file is refused",
              error is not None and error.code == 1,
              "exit=%r" % (error.code if error is not None else None))
    finally:
        shutil.rmtree(root, ignore_errors=True)


def case_13_fresh_file_allowed():
    module = load_module()
    root = tempfile.mkdtemp(prefix="rc-selftest-")
    try:
        fix = make_fixture(os.path.join(root, "fixture"))
        ghost = os.path.join(root, "tools", "bin", "cand_known_hosts")
        module.FORBIDDEN_KNOWN_HOSTS_PATHS = (
            os.path.normcase(os.path.realpath(ghost)),)
        error = None
        try:
            module.refuse_live_known_hosts(fix["pubkey"])
        except SystemExit as exit_error:
            error = exit_error
        fresh = os.path.join(root, "tools", "bin", "cand_known_hosts.fixture-batch")
        error_fresh = None
        try:
            module.refuse_live_known_hosts(fresh)
        except SystemExit as exit_error:
            error_fresh = exit_error
        check("13 a fresh batch file (existing or not) is allowed",
              error is None and error_fresh is None,
              "existing-file exit=%r fresh-file exit=%r"
              % (error.code if error is not None else None,
                 error_fresh.code if error_fresh is not None else None))
    finally:
        shutil.rmtree(root, ignore_errors=True)


def case_14_absent_live_path_still_refused():
    module = load_module()
    root = tempfile.mkdtemp(prefix="rc-selftest-")
    try:
        fix = make_fixture(os.path.join(root, "fixture"))
        absent_live = os.path.join(root, "tools", "bin", "cand_known_hosts")
        module.FORBIDDEN_KNOWN_HOSTS_PATHS = (
            os.path.normcase(os.path.realpath(absent_live)),)
        check("14 the live fixture location does not exist here",
              not os.path.isfile(absent_live))
        error = None
        with contextlib.redirect_stderr(io.StringIO()):
            try:
                module.refuse_live_known_hosts(absent_live)
            except SystemExit as exit_error:
                error = exit_error
        check("14b an absent live path is still refused (fail-closed)",
              error is not None and error.code == 1,
              "exit=%r" % (error.code if error is not None else None))
    finally:
        shutil.rmtree(root, ignore_errors=True)


def case_15_forbidden_paths_derivation():
    module = load_module()
    first = os.path.normcase(os.path.realpath(
        os.path.join(module.HERE, "accept", "bin", "cand_known_hosts")))
    second = os.path.normcase(os.path.realpath(
        os.path.join(module.REPO_ROOT, "tools", "bin", "cand_known_hosts")))
    check("15 the forbidden paths are the old accept/bin and the live tools/bin",
          module.REPO_ROOT == os.path.dirname(os.path.dirname(module.HERE))
          and tuple(module.FORBIDDEN_KNOWN_HOSTS_PATHS) == (first, second),
          "got %r" % (tuple(module.FORBIDDEN_KNOWN_HOSTS_PATHS),))


def main():
    if getattr(sys.stdout, "reconfigure", None):
        sys.stdout.reconfigure(encoding="utf-8", errors="replace")
    cases = [case_1_dry_batch_dir, case_2_exec_batch_dir, case_3_relative_iso_absolute,
             case_4_setup_key_sequence, case_5_verify_paths_default,
             case_6_verify_paths_expect, case_7_start_dry_default_command,
             case_8_start_dry_console_command, case_9_ssh_255,
             case_10_and_11_verification_failure, case_12_live_known_hosts_refused,
             case_13_fresh_file_allowed, case_14_absent_live_path_still_refused,
             case_15_forbidden_paths_derivation]
    print("== reinstall_candidate.py self-test (offline, no vmrun/ssh/VNC/network) ==")
    for case in cases:
        case()
    print("SUMMARY: pass=%d fail=%d" % (len(PASS), len(FAIL)))
    return 0 if not FAIL else 1


if __name__ == "__main__":
    sys.exit(main())
