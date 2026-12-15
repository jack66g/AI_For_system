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
 16  不可打的公钥（注释含 @）→ 零键事件、退出 1、提示不含公钥内容
 17  可打公钥（台架夹具形状，含注释）→ 键序完整走完
 18  install-walk 缺省 5 个区间回车，state.json 记 walk_enters=5
 19  --walk-enters 4 → 4 个区间回车，state.json 记 walk_enters=4
 20  -desktop.iso 且未显式给 --walk-enters → 退 2、VNC 未建、零键事件
 21  --walk-enters 越界（0）→ 退 2
 22  capture_png 每张都开全新连接（非增量整屏的载体）
 23  帧请求字节首两字节 (3, 0)＝非增量整屏请求
 24  发键后新帧与上一张逐像素相同 → 等 2 秒重取至多 3 次并告警
 25  重取后帧变化 → 不告警、采用新帧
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


def make_fixture(root, sums_text=None, iso_name="fixture.iso"):
    """Fake vmx / iso / SHA256SUMS / pubkey; returns their paths. All values are
    placeholders that look nothing like credentials."""
    os.makedirs(root, exist_ok=True)
    vmx = os.path.join(root, "fixture-candidate.vmx")
    with open(vmx, "w", encoding="utf-8", newline="\n") as handle:
        handle.write(VMX_TEXT % TARGET_NAME)
    iso = os.path.join(root, iso_name)
    with open(iso, "wb") as handle:
        handle.write(b"fixture iso bytes, not an installer\n")
    with open(iso, "rb") as handle:
        digest = hashlib.sha256(handle.read()).hexdigest()
    sums = os.path.join(root, "SHA256SUMS")
    with open(sums, "w", encoding="utf-8", newline="\n") as handle:
        handle.write(sums_text if sums_text is not None
                     else "%s  %s\n" % (digest, os.path.basename(iso)))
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
    hands back canned results. vnc() hands back RecordingVNC instances and counts
    the connections."""

    def __init__(self, display, dry=False, log_path=None, rc=0, out="", err=""):
        self.display = display
        self.dry = dry
        self.log_path = log_path
        self.rc = rc
        self.out = out
        self.err = err
        self.ssh_calls = []
        self.vnc_conns = []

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
        vnc = RecordingVNC()
        self.vnc_conns.append(vnc)
        return vnc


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


class RecordingVNC(object):
    """Stands in for the VNC console: records every key/type/shot call in order,
    touches no socket."""

    def __init__(self):
        self.events = []

    def key(self, ks, delay=0.05):
        self.events.append(("key", ks))

    def type_text(self, text, delay=0.04):
        self.events.append(("type", text))

    def capture_png(self, path):
        self.events.append(("shot", path))

    def close(self):
        pass


def key_events(vnc):
    return [event for event in vnc.events if event[0] in ("key", "type")]


def case_16_untypeable_pubkey_zero_events():
    module = load_module()
    root = tempfile.mkdtemp(prefix="rc-selftest-")
    try:
        vnc = RecordingVNC()
        runner = FakeRunner("fixture", dry=True)
        blob = "AAAAC3NzaC1lZDI1NTE5AAAAIPoq3IcgxUmqNVWyhJ+KdYBCkz5+CvQesz+m5rX/IHIp"
        pubkey = "ssh-ed25519 %s bench@fixture" % blob
        error = None
        err = io.StringIO()
        with contextlib.redirect_stderr(err):
            try:
                module.installer_walk(vnc, os.path.join(root, "shots"),
                                      pubkey, runner, enters=5)
            except SystemExit as exit_error:
                error = exit_error
        output = err.getvalue()
        check("16 an untypeable public key refuses before the first key event",
              error is not None and error.code == 1 and not key_events(vnc)
              and "ssh public key line" in output and "'@'" in output
              and blob not in output and "bench@fixture" not in output,
              "exit=%r key_events=%d" % (error.code if error is not None else None,
                                         len(key_events(vnc))))
    finally:
        shutil.rmtree(root, ignore_errors=True)


def case_17_typeable_pubkey_full_walk():
    module = load_module()
    root = tempfile.mkdtemp(prefix="rc-selftest-")
    try:
        vnc = RecordingVNC()
        runner = FakeRunner("fixture", dry=True)
        pubkey = ("ssh-ed25519 "
                  "AAAAC3NzaC1lZDI1NTE5AAAAIPoq3IcgxUmqNVWyhJ+KdYBCkz5+CvQesz+m5rX/IHIp "
                  "bench-fixture-one-shot")
        error = None
        with contextlib.redirect_stderr(io.StringIO()):
            try:
                module.installer_walk(vnc, os.path.join(root, "shots"),
                                      pubkey, runner, enters=5)
            except SystemExit as exit_error:
                error = exit_error
        typed = [event[1] for event in vnc.events if event[0] == "type"]
        keys = sum(1 for event in vnc.events if event[0] == "key")
        shots = sum(1 for event in vnc.events if event[0] == "shot")
        check("17 a typeable public key (fixture shape, with comment) walks fully",
              error is None and typed == ["yes\n", pubkey + "\n", "y\n"]
              and keys == 7 and shots == 6,
              "error=%r typed=%r keys=%d shots=%d"
              % (error.code if error is not None else None, [t[:20] for t in typed],
                 keys, shots))
    finally:
        shutil.rmtree(root, ignore_errors=True)


def run_walk(module, fix, runner, walk_enters=None, iso_name="fixture.iso"):
    a = Args()
    a.vmx = fix["vmx"]
    a.iso = fix["iso"]
    a.sha256sums = fix["sums"]
    a.pubkey = fix["pubkey"]
    a.batch = "walk-batch"
    a.proceed = None
    a.walk_enters = walk_enters
    a.execute = False
    a.command = "install-walk"
    buf = io.StringIO()
    code = 0
    error = None
    try:
        with contextlib.redirect_stdout(buf):
            code = module.cmd_walk(a)
    except SystemExit as exit_error:
        error = exit_error
    return code, error, buf.getvalue()


def walk_state(module, batch):
    with open(os.path.join(module.SHOTS_ROOT, batch, "state.json"),
              encoding="utf-8") as handle:
        return json.load(handle)


def prep_walk_state(module, fix, batch):
    batch_dir = os.path.join(module.SHOTS_ROOT, batch)
    os.makedirs(batch_dir, exist_ok=True)
    with open(fix["iso"], "rb") as handle:
        digest = hashlib.sha256(handle.read()).hexdigest()
    state = {"batch": batch, "machine": TARGET_NAME, "iso_sha256": digest,
             "done": ["prepare"], "tokens": {}, "progress": None,
             "retry_count": 0}
    with open(os.path.join(batch_dir, "state.json"), "w",
              encoding="utf-8", newline="\n") as handle:
        json.dump(state, handle, indent=2, sort_keys=True)
        handle.write("\n")


def case_18_walk_enters_default():
    module = load_module()
    root = tempfile.mkdtemp(prefix="rc-selftest-")
    try:
        fix = make_fixture(os.path.join(root, "fixture"))
        module.SHOTS_ROOT = os.path.join(root, "shots")
        prep_walk_state(module, fix, "walk-batch")
        runner = FakeRunner("fixture", dry=True)
        module.Runner = lambda display, dry, log_path=None: runner
        code, error, _ = run_walk(module, fix, runner, walk_enters=None)
        vnc = runner.vnc_conns[0] if runner.vnc_conns else RecordingVNC()
        keys = sum(1 for event in vnc.events if event[0] == "key")
        state = walk_state(module, "walk-batch")
        # welcome ENTER + disk ENTER + five screens = 7 v.key() calls
        check("18 default walk sends 5 screen ENTERs and records walk_enters=5",
              error is None and code == 0 and keys == 7
              and state.get("walk_enters") == 5,
              "keys=%d walk_enters=%r" % (keys, state.get("walk_enters")))
    finally:
        shutil.rmtree(root, ignore_errors=True)


def case_19_walk_enters_explicit():
    module = load_module()
    root = tempfile.mkdtemp(prefix="rc-selftest-")
    try:
        fix = make_fixture(os.path.join(root, "fixture"))
        module.SHOTS_ROOT = os.path.join(root, "shots")
        prep_walk_state(module, fix, "walk-batch")
        runner = FakeRunner("fixture", dry=True)
        module.Runner = lambda display, dry, log_path=None: runner
        code, error, _ = run_walk(module, fix, runner, walk_enters=4)
        vnc = runner.vnc_conns[0] if runner.vnc_conns else RecordingVNC()
        keys = sum(1 for event in vnc.events if event[0] == "key")
        state = walk_state(module, "walk-batch")
        # welcome ENTER + disk ENTER + four screens = 6 v.key() calls
        check("19 --walk-enters 4 sends 4 screen ENTERs and records walk_enters=4",
              error is None and code == 0 and keys == 6
              and state.get("walk_enters") == 4,
              "keys=%d walk_enters=%r" % (keys, state.get("walk_enters")))
    finally:
        shutil.rmtree(root, ignore_errors=True)


def case_21_walk_enters_out_of_range():
    module = load_module()
    root = tempfile.mkdtemp(prefix="rc-selftest-")
    try:
        fix = make_fixture(os.path.join(root, "fixture"))
        module.SHOTS_ROOT = os.path.join(root, "shots")
        runner = FakeRunner("fixture", dry=True)
        module.Runner = lambda display, dry, log_path=None: runner
        error = None
        err = io.StringIO()
        with contextlib.redirect_stderr(err):
            code, error, _ = run_walk(module, fix, runner, walk_enters=0)
        check("21 --walk-enters 0 refuses with no connection",
              error is not None and error.code == 2 and not runner.vnc_conns,
              "exit=%r vnc_conns=%d"
              % (error.code if error is not None else None,
                 len(runner.vnc_conns)))
    finally:
        shutil.rmtree(root, ignore_errors=True)


def case_22_capture_png_uses_fresh_connection():
    module = load_module()
    import vnc_ctl
    root = tempfile.mkdtemp(prefix="rc-selftest-")
    try:
        counts = {"connect": 0, "close": 0}

        class FakeVNC(vnc_ctl.VNC):
            def _connect(self):
                counts["connect"] += 1
                self._host = "fixture"
                self._port = 0
                self._timeout = 15
                self._password = None
                self._width = 2
                self._height = 1
                self._server_format = None
                self._name = b"fixture"
                self._sock = None
                self._buffer = bytearray(2 * 1 * 4)
                self._recvbuf = bytearray()
                self._last_frame = None

            def close(self):
                counts["close"] += 1
                vnc_ctl.VNC.close(self)

            def _sync_full_screen(self):
                pass

        counts["connect"] = 0
        counts["close"] = 0
        vnc = FakeVNC(host="127.0.0.1", port=0)
        before = counts["connect"]
        vnc.capture_png(os.path.join(root, "one.png"))
        after_one = counts["connect"]
        vnc.capture_png(os.path.join(root, "two.png"))
        after_two = counts["connect"]
        check("22 every capture_png opens its own fresh connection",
              after_one - before == 1 and after_two - after_one == 1
              and counts["close"] >= 1,
              "connects before=%d after_one=%d after_two=%d closes=%d"
              % (before, after_one, after_two, counts["close"]))
    finally:
        shutil.rmtree(root, ignore_errors=True)


def case_23_frame_request_is_non_incremental():
    module = load_module()
    import vnc_ctl
    captured = []
    vnc = vnc_ctl.VNC.__new__(vnc_ctl.VNC)
    vnc._width = 8
    vnc._height = 6
    vnc._sock = None
    vnc._send = captured.append
    vnc._request_full_update()
    first = captured[0] if captured else b""
    check("23 the frame request is non-incremental over the whole screen",
          len(first) == 10 and first[0:1] == b"\x03" and first[1:2] == b"\x00",
          "bytes=%r" % (first[:4],))


class FrameVNC(object):
    """Stands in for the VNC console with a scripted sequence of frames: every
    capture_png consumes the next entry (the last one repeats) and writes a
    PNG in the exact shape vnc_ctl produces (8-bit RGB, filter byte 0)."""

    def __init__(self, frames):
        from vnc_ctl import _png_bytes
        self._png_bytes = _png_bytes
        self.frames = frames
        self.index = 0
        self.captures = 0

    def capture_png(self, path):
        frame = self.frames[min(self.index, len(self.frames) - 1)]
        self.index += 1
        self.captures += 1
        with open(path, "wb") as handle:
            handle.write(self._png_bytes(4, 2, frame))

    def close(self):
        pass


def case_24_stale_frame_retries_and_warns():
    module = load_module()
    root = tempfile.mkdtemp(prefix="rc-selftest-")
    try:
        os.makedirs(os.path.join(root, "shots"), exist_ok=True)
        stale = b"\x11" * 24
        frames = FrameVNC([stale, stale, stale, b"\x22" * 24])
        previous = os.path.join(root, "previous.png")
        FrameVNC([stale]).capture_png(previous)
        sleeps = []
        module.time = types.SimpleNamespace(sleep=lambda seconds: sleeps.append(seconds))
        hint = io.StringIO()
        with contextlib.redirect_stdout(hint):
            module.shot(frames, os.path.join(root, "shots"), "09-check.png",
                        previous=previous, keys_sent=True)
        output = hint.getvalue()
        check("24 an identical frame after keys is retried 3x and warned about",
              frames.captures == 4 and len(sleeps) == 3
              and "frame unchanged since the previous shot" in output
              and "judge the step with a fresh settled capture" in output,
              "captures=%d sleeps=%d" % (frames.captures, len(sleeps)))
    finally:
        shutil.rmtree(root, ignore_errors=True)


def case_25_changed_frame_no_warning():
    module = load_module()
    root = tempfile.mkdtemp(prefix="rc-selftest-")
    try:
        os.makedirs(os.path.join(root, "shots"), exist_ok=True)
        stale = b"\x11" * 24
        fresh = b"\x22" * 24
        frames = FrameVNC([stale, fresh])
        previous = os.path.join(root, "previous.png")
        FrameVNC([stale]).capture_png(previous)
        hint = io.StringIO()
        with contextlib.redirect_stdout(hint):
            module.shot(frames, os.path.join(root, "shots"), "09-check.png",
                        previous=previous, keys_sent=True)
        output = hint.getvalue()
        pixels = module._png_pixels(os.path.join(root, "shots", "09-check.png"))
        check("25 a changed frame is adopted without the stale-frame warning",
              frames.captures == 2
              and "judge the step with a fresh settled capture" not in output
              and pixels == (4, 2, fresh),
              "captures=%d pixels=%r" % (frames.captures,
                                         None if pixels is None else pixels[:2]))
    finally:
        shutil.rmtree(root, ignore_errors=True)


def main():
    if getattr(sys.stdout, "reconfigure", None):
        sys.stdout.reconfigure(encoding="utf-8", errors="replace")
    cases = [case_1_dry_batch_dir, case_2_exec_batch_dir, case_3_relative_iso_absolute,
             case_4_setup_key_sequence, case_5_verify_paths_default,
             case_6_verify_paths_expect, case_7_start_dry_default_command,
             case_8_start_dry_console_command, case_9_ssh_255,
             case_10_and_11_verification_failure, case_12_live_known_hosts_refused,
             case_13_fresh_file_allowed, case_14_absent_live_path_still_refused,
             case_15_forbidden_paths_derivation, case_16_untypeable_pubkey_zero_events,
             case_17_typeable_pubkey_full_walk, case_18_walk_enters_default,
             case_19_walk_enters_explicit,
             case_21_walk_enters_out_of_range,
             case_22_capture_png_uses_fresh_connection,
             case_23_frame_request_is_non_incremental,
             case_24_stale_frame_retries_and_warns,
             case_25_changed_frame_no_warning]
    print("== reinstall_candidate.py self-test (offline, no vmrun/ssh/VNC/network) ==")
    for case in cases:
        case()
    print("SUMMARY: pass=%d fail=%d" % (len(PASS), len(FAIL)))
    return 0 if not FAIL else 1


if __name__ == "__main__":
    sys.exit(main())
