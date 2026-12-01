#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-2.0
"""_seatbox.py - B5/W2 web 桌面席位台架（不依赖 QEMU / root / 网络 / 真模型）.

隔离约定（照 tests/console/tui/test_readtools_pty.py:130-149 的先 pop 再 set）：
HOME、AIK_DESKTOP_ROOT、端口、occ 全部落在本台架的临时目录里；任何 OCC_*/
AIK_DESKTOP_* 都先从环境里 pop 掉再显式设置，绝不读写真实 ~/.occ、~/.aikernel。

B5.2 起 STUB_SRC 支持 confirm 模式（OCC_DESKTOP_CONFIRM=1）：
  P 帧读 prompt → C 帧 7 段（id/tool/risk/ses_allow/key/why/digest）→ 读 A 帧
  → 按 y/n/s 产生文件并回 T 帧。STUB_MODE 取值：
    ok（plain）/ confirm-y / confirm-n / confirm-s / confirm-w2 /
    confirm-timeout / garbage-c / half-frame / confirm-exit4。

B7-4a 起 STUB_MODE 另支持 D/G 工具进度帧（confirm 分支）：
  dg-ok / dg-fail / dg-slow（只在 OCC_DESKTOP_EVENTS=1 时发好帧；未 opt-in
  时只回文本），以及坏帧模式 dg-bad-fields / dg-bad-state / dg-bad-title /
  dg-bad-utf8 / dg-tab-title / dg-ctrl-title / dg-bad-unit / dg-orphan-g /
  dg-long-note / dg-over-frame（desktopd 一律按协议错 502）。

AIK_TEST_REAL_OCC=1（或 Seat(real_occ=True)）时不用 stub，直接
REPO/user/ai-runtime/occ/occ；基线 occ 没有 A 帧模式，confirm 用例预期失败。
"""
import http.client
import json
import os
import re
import shutil
import socket
import subprocess
import sys
import tempfile
import time

HERE = os.path.dirname(os.path.abspath(__file__))
REPO = os.path.abspath(os.path.join(HERE, "..", "..", ".."))
WEB = os.path.join(REPO, "user", "desktop", "web-demo")
DESKTOPD = os.path.join(WEB, "desktopd")
REAL_OCC = os.path.join(REPO, "user", "ai-runtime", "occ", "occ")
REAL_OCC_ENV = os.environ.get("AIK_TEST_REAL_OCC") == "1"

OCC_ENV_KEYS = (
    "OCC_READ_TOOLS", "OCC_RECALL_TOOL", "OCC_NETCFG_TOOLS", "OCC_ORCH_TOOLS",
    "OCC_MODEL_TOOLS", "OCC_KERNEL_TOOLS", "OCC_TRACE_DIR", "OCC_DB",
    "OCC_MODEL_TOML", "OCC_PROVIDER_TOML",
    "OCC_DESKTOP_CONFIRM", "OCC_DESKTOP_SES_ALLOW",
    "OCC_DESKTOP_CONFIRM_TIMEOUT_MS", "OCC_DESKTOP_EVENTS",
)
DESK_ENV_KEYS = (
    "AIK_DESKTOP_ROOT", "AIK_DESKTOP_SEAT", "AIK_DESKTOP_OCC",
    "AIK_DESKTOP_PORT", "AIK_DESKTOP_BIND", "AIK_DESKTOP_VM",
    "AIK_DESKTOP_SCREENSHOT", "AIK_DESKTOP_CHAT_TIMEOUT", "AIKERNEL_POLICY",
    "STUB_LOG", "STUB_MODE",
)


class Case:
    """一个测试文件内的计数与结论（末行 N ok, M fail；失败退出码 1）。"""

    def __init__(self, name):
        self.name = name
        self.ok = 0
        self.fail = 0

    def check(self, label, cond, detail=""):
        if cond:
            self.ok += 1
            print("ok %s" % label)
        else:
            self.fail += 1
            print("FAIL %s %s" % (label, detail if detail != "" else ""))

    def fail_msg(self, label, detail):
        self.check(label, False, detail)

    def done(self):
        print("%s: %d ok, %d fail" % (self.name, self.ok, self.fail))
        return 1 if self.fail else 0


def ensure_built():
    if not (os.path.isfile(DESKTOPD) and os.access(DESKTOPD, os.X_OK)):
        print("desktopd 未构建：先 make -C user/desktop/web-demo all", file=sys.stderr)
        sys.exit(1)


def ensure_real_occ():
    if not (os.path.isfile(REAL_OCC) and os.access(REAL_OCC, os.X_OK)):
        print("真 occ 未构建：先 make -C user/ai-runtime/occ all", file=sys.stderr)
        sys.exit(1)


def free_port():
    s = socket.socket(socket.AF_INET, socket.SOCK_STREAM)
    s.bind(("127.0.0.1", 0))
    port = s.getsockname()[1]
    s.close()
    return port


STUB_SRC = r'''#!/usr/bin/env python3
import json, os, sys, time

CONFIRM_KEY = "write-outzone"


def record(kind, extra):
    path = os.environ.get("STUB_LOG")
    if not path:
        return
    env = {k: os.environ.get(k) for k in (
        "OCC_READ_TOOLS", "OCC_RECALL_TOOL", "OCC_NETCFG_TOOLS",
        "OCC_ORCH_TOOLS", "OCC_DESKTOP_CONFIRM", "OCC_DESKTOP_SES_ALLOW",
        "OCC_DESKTOP_CONFIRM_TIMEOUT_MS", "OCC_DESKTOP_EVENTS",
        "AIK_DESKTOP_SEAT", "HOME")}
    with open(path, "a", encoding="utf-8") as fh:
        fh.write(json.dumps({"kind": kind, "argv": sys.argv[1:], "env": env,
                             "extra": extra}, ensure_ascii=False) + "\n")


def frame(op, payload):
    return op + bytes([len(payload) >> 8, len(payload) & 0xFF]) + payload


def read_frame(stream):
    hdr = stream.read(3)
    if not hdr or len(hdr) < 3:
        return None, None
    op = hdr[0:1]
    n = (hdr[1] << 8) | hdr[2]
    data = stream.read(n) if n else b""
    if data is None or len(data) < n:
        return None, None
    return op, data


def effect_path(tag):
    log = os.environ.get("STUB_LOG")
    base = os.path.dirname(log) if log else os.getcwd()
    return os.path.join(base, "stub-effect-" + tag + ".txt")


def make_effect(tag):
    with open(effect_path(tag), "w", encoding="utf-8") as fh:
        fh.write("written by stub " + tag + "\n")


mode = os.environ.get("STUB_MODE", "ok")

if len(sys.argv) == 3 and sys.argv[1] == "--desktop-session-new":
    db = sys.argv[2]
    os.makedirs(os.path.dirname(db), mode=0o700, exist_ok=True)
    if not os.path.exists(db):
        with open(db, "wb"):
            pass
    st = os.stat(db)
    record("session-new", {"db": db})
    if mode == "bad-session":
        sys.stdout.write("ses_zzz\t0:0\n")
        sys.stdout.flush()
        sys.exit(0)
    if mode == "fail-session-new":
        sys.stderr.write("session store is read-only\n")
        sys.exit(2)
    sys.stdout.write("ses_%s\t%x:%x\n" % (os.urandom(16).hex(), st.st_dev, st.st_ino))
    sys.stdout.flush()
    sys.exit(0)

if len(sys.argv) == 5 and sys.argv[1] == "--desktop-chat":
    db, sid, ident = sys.argv[2], sys.argv[3], sys.argv[4]
    confirm = os.environ.get("OCC_DESKTOP_CONFIRM") == "1"

    if not confirm:
        # B5.1 plain：stdin 读到 EOF 的裸 prompt
        prompt = sys.stdin.buffer.read()
        record("chat", {"db": db, "sid": sid, "ident": ident,
                        "prompt": prompt.decode("utf-8", "replace"),
                        "confirm": False})
        if mode == "exit3":
            sys.stderr.write("unconfigured model\n")
            sys.exit(3)
        if mode == "exit4":
            sys.exit(4)
        if mode == "exit1":
            sys.stderr.write("boom\n")
            sys.exit(1)
        if mode == "garbage":
            sys.stdout.buffer.write(b"Z" + b"\x00\x04junk")
            sys.stdout.buffer.flush()
            sys.exit(0)
        if mode == "slow":
            time.sleep(30)
            sys.exit(0)
        text = ("echo:" + prompt.decode("utf-8")).encode("utf-8")
        # 先吐一段会被 R 丢弃的文本，再吐完整回复：验证 R = 重置已收文本
        out = frame(b"T", "即将重置".encode("utf-8")) + frame(b"R", b"") + frame(b"T", text)
        sys.stdout.buffer.write(out)
        sys.stdout.buffer.flush()
        sys.exit(0)

    # confirm 模式：P 帧 → C 帧 → 等 A 帧 → T 帧
    inp = sys.stdin.buffer
    out = sys.stdout.buffer
    op, data = read_frame(inp)
    if op != b"P" or data is None:
        record("chat", {"db": db, "sid": sid, "ident": ident,
                        "confirm": True, "error": "no-p-frame"})
        sys.exit(2)
    prompt = data.decode("utf-8", "replace")
    allow = os.environ.get("OCC_DESKTOP_SES_ALLOW", "")
    record("chat", {"db": db, "sid": sid, "ident": ident, "prompt": prompt,
                    "confirm": True})
    # B7-4a：D/G 工具进度帧桩（只在 OCC_DESKTOP_EVENTS=1 时发好帧）
    if mode.startswith("dg-"):
        kind = mode[3:]
        events = os.environ.get("OCC_DESKTOP_EVENTS") == "1"

        def send(op, payload):
            out.write(frame(op, payload))
            out.flush()

        def send_text(text):
            send(b"T", text.encode("utf-8"))

        if kind in ("ok", "fail", "slow"):
            if events:
                d, g, tail = {
                    "ok": (b"1\trunning\ttool\tread_file\t",
                           b"1\t1\t1\titems\trc=0", "dg:echo:"),
                    "fail": (b"1\trunning\ttool\twrite_file\t",
                             b"1\t1\t1\titems\trc=1", "dg:fail:"),
                    "slow": (b"1\trunning\ttool\tread_file\t",
                             b"1\t1\t1\titems\trc=0", "dg:slow:"),
                }[kind]
                send(b"D", d)
                if kind == "slow":
                    time.sleep(0.8)
                send(b"G", g)
            else:
                tail = {"ok": "dg:echo:", "fail": "dg:fail:",
                        "slow": "dg:slow:"}[kind]
            send_text(tail + prompt)
            sys.exit(0)
        # 坏帧：desktopd 一律按现有协议错 502（不静默）
        bad = {
            "bad-fields": (b"D", b"1\trunning\ttool\tread_file"),
            "bad-state": (b"D", b"1\tRUNNING\ttool\tread_file\t"),
            "bad-title": (b"D", b"1\trunning\ttool\t" + b"a" * 65 + b"\t"),
            "bad-utf8": (b"D", b"1\trunning\ttool\t\xff\t"),
            "tab-title": (b"D", b"1\trunning\ttool\ta\tb\t"),
            "ctrl-title": (b"D", b"1\trunning\ttool\ta\x01b\t"),
            "bad-unit": (b"G", b"1\t1\t1\twidgets\trc=0"),
            "orphan-g": (b"G", b"1\t1\t1\titems\trc=0"),
            "long-note": (b"G", b"1\t1\t1\titems\t" + b"n" * 241),
            "over-frame": (b"D", b"1\trunning\ttool\t" + b"a" * 1200 + b"\t"),
        }
        if kind in bad:
            op, payload = bad[kind]
            send(op, payload)
            sys.exit(0)
        sys.stderr.write("unknown dg mode\n")
        sys.exit(2)
    # 非确认专用模式：保持 B5.1 台架的语义（供四套旧台架继续跑）
    if mode == "exit3":
        sys.stderr.write("unconfigured model\n")
        sys.exit(3)
    if mode == "exit4":
        sys.exit(4)
    if mode == "exit1":
        sys.stderr.write("boom\n")
        sys.exit(1)
    if mode == "garbage":
        out.write(b"Z" + b"\x00\x04junk")
        out.flush()
        sys.exit(0)
    if mode == "slow":
        time.sleep(30)
        sys.exit(0)
    if mode == "ok":
        out.write(frame(b"T", ("echo:" + prompt).encode("utf-8")))
        out.flush()
        sys.exit(0)
    if mode == "confirm-exit4":
        sys.exit(4)
    if mode == "half-frame":
        out.write(b"T\x00")
        out.flush()
        sys.exit(0)
    if mode == "confirm-s" and CONFIRM_KEY in allow.split(","):
        # 上一 turn 人工 s 的键已预载：本次不再问（审计 ALLOW/session 语义）
        out.write(frame(b"T", ("session-allow:" + prompt).encode("utf-8")))
        out.flush()
        sys.exit(0)
    if mode == "garbage-c":
        # 6 段（少 1 段）的坏 C 帧：desktopd 必须 502 而不是静默
        out.write(frame(b"C", b"1\twrite\tW1\t1\tkey"))
        out.flush()
        sys.exit(0)
    ses_allow = "0" if mode == "confirm-w2" else "1"
    cpayload = "\t".join([
        "1", "write", "W1", ses_allow, CONFIRM_KEY,
        "写入演示文件（测试桩）", "path=/tmp/demo;bytes=8",
    ]).encode("utf-8")
    out.write(frame(b"C", cpayload))
    out.flush()
    if mode == "confirm-timeout":
        # 不读 A：稍后自行退出，验证 turn 结束即清 pending
        time.sleep(0.3)
        out.write(frame(b"T", "confirm-timeout".encode("utf-8")))
        out.flush()
        sys.exit(0)
    op, data = read_frame(inp)
    if op != b"A" or data is None:
        sys.exit(0)
    try:
        aid, ans = data.decode("ascii").split(" ")
    except Exception:
        sys.exit(0)
    if aid != "1" or ans not in ("y", "n", "s"):
        sys.exit(0)
    if ans in ("y", "s"):
        make_effect(ans)
        text = "confirm:%s:created:%s" % (ans, prompt)
    else:
        text = "confirm:n:refused:%s" % prompt
    out.write(frame(b"T", text.encode("utf-8")))
    out.flush()
    sys.exit(0)

sys.stderr.write("unsupported argv\n")
sys.exit(2)
'''


def write_stub(dirpath):
    path = os.path.join(dirpath, "occ-stub")
    with open(path, "w", encoding="utf-8", newline="\n") as fh:
        fh.write(STUB_SRC)
    os.chmod(path, 0o755)
    return path


def base_env():
    env = os.environ.copy()
    for k in OCC_ENV_KEYS + DESK_ENV_KEYS:
        env.pop(k, None)
    return env


class Seat:
    """起一个 desktopd（席位/静态壳），用完即删临时目录。"""

    def __init__(self, seat="vga", root=None, stub_mode="ok", use_stub=True,
                 extra_env=None, apps_dir="/nonexistent-applications",
                 real_occ=None, home=None):
        self.tmp = tempfile.mkdtemp(prefix="b5w2-")
        self.home = home or os.path.join(self.tmp, "home")
        os.makedirs(self.home, mode=0o700, exist_ok=True)
        self.stub_log_path = os.path.join(self.tmp, "stub.log")
        self.real_occ = REAL_OCC_ENV if real_occ is None else bool(real_occ)
        self.use_stub = use_stub and not self.real_occ
        self.stub = write_stub(self.tmp) if self.use_stub else None
        if self.real_occ:
            ensure_real_occ()
        self.port = free_port()
        if root == "tmp":
            self.root = os.path.join(self.tmp, "root")
            os.makedirs(self.root, mode=0o700)
        elif root:
            self.root = os.path.abspath(root)
            os.makedirs(self.root, mode=0o700)
        else:
            self.root = os.path.join(self.home, ".aikernel", "desktop")

        env = base_env()
        env["HOME"] = self.home
        env["AIK_DESKTOP_PORT"] = str(self.port)
        env["AIK_DESKTOP_BIND"] = "127.0.0.1"
        env["AIK_DESKTOP_SEAT"] = seat
        env["AIK_DESKTOP_APPS_DIR"] = apps_dir
        if root:
            env["AIK_DESKTOP_ROOT"] = self.root
        if self.use_stub:
            env["AIK_DESKTOP_OCC"] = self.stub
            env["STUB_LOG"] = self.stub_log_path
            env["STUB_MODE"] = stub_mode
        elif self.real_occ:
            env["AIK_DESKTOP_OCC"] = REAL_OCC
            if "AIK_DESKTOP_CHAT_TIMEOUT" not in (extra_env or {}):
                # 基线 occ 没有 confirm 帧模式：给个短超时，别让预期失败等 120s
                env["AIK_DESKTOP_CHAT_TIMEOUT"] = "10"
        if extra_env:
            env.update(extra_env)

        self.proc = subprocess.Popen([DESKTOPD], env=env, cwd=self.tmp,
                                     stdout=subprocess.DEVNULL,
                                     stderr=subprocess.DEVNULL,
                                     stdin=subprocess.DEVNULL)

    # ---- 生命周期 ----
    def log_text(self):
        p = os.path.join(self.root, "desktopd.log")
        try:
            with open(p, "r", encoding="utf-8", errors="replace") as fh:
                return fh.read()
        except OSError:
            return ""

    def wait_ready(self, timeout=15.0):
        end = time.time() + timeout
        while time.time() < end:
            if self.proc.poll() is not None:
                raise RuntimeError("desktopd 提前退出 rc=%s\n%s" %
                                   (self.proc.returncode, self.log_text()))
            try:
                s = socket.create_connection(("127.0.0.1", self.port), 0.2)
                s.close()
                return
            except OSError:
                time.sleep(0.05)
        raise RuntimeError("desktopd 未在 %.0fs 内监听 %d\n%s" %
                           (timeout, self.port, self.log_text()))

    def close(self):
        if self.proc.poll() is None:
            self.proc.terminate()
            try:
                self.proc.wait(timeout=5)
            except subprocess.TimeoutExpired:
                self.proc.kill()
                self.proc.wait(timeout=5)
        shutil.rmtree(self.tmp, ignore_errors=True)

    def __enter__(self):
        try:
            self.wait_ready()
        except Exception:
            self.close()
            raise
        return self

    def __exit__(self, exc_type, exc, tb):
        if exc_type is not None and os.path.isdir(self.tmp):
            print("--- desktopd.log ---\n%s" % self.log_text(), file=sys.stderr)
        self.close()
        return False

    # ---- 状态 ----
    def token(self):
        with open(os.path.join(self.root, "token"), "r", encoding="ascii") as fh:
            return fh.read().strip()

    def url(self):
        with open(os.path.join(self.root, "url"), "r", encoding="ascii") as fh:
            return fh.read().strip()

    def db_path(self):
        return os.path.join(self.home, ".occ", "sessions.db")

    def chat_path(self, sid="default"):
        return os.path.join(self.root, "chats", sid + ".json")

    def chats(self, sid="default"):
        with open(self.chat_path(sid), "r", encoding="utf-8") as fh:
            return json.load(fh)

    def stub_records(self):
        try:
            with open(self.stub_log_path, "r", encoding="utf-8") as fh:
                return [json.loads(line) for line in fh if line.strip()]
        except OSError:
            return []

    def model_toml(self):
        return os.path.join(self.home, ".aikernel", "model.toml")

    def identity(self):
        st = os.stat(self.db_path())
        return "%x:%x" % (st.st_dev, st.st_ino)

    def effect_paths(self):
        return [p for p in (
            os.path.join(self.tmp, "stub-effect-y.txt"),
            os.path.join(self.tmp, "stub-effect-s.txt"),
        ) if os.path.exists(p)]

    # ---- HTTP ----
    def request(self, method, path, body=None, headers=None, host=None,
                timeout=25):
        conn = http.client.HTTPConnection("127.0.0.1", self.port, timeout=timeout)
        hdrs = {"Host": host if host is not None
                else "127.0.0.1:%d" % self.port}
        if headers:
            hdrs.update(headers)
        payload = None
        if body is not None:
            payload = json.dumps(body, ensure_ascii=False).encode("utf-8")
            hdrs["Content-Type"] = "application/json"
        try:
            conn.request(method, path, body=payload, headers=hdrs)
            resp = conn.getresponse()
            data = resp.read()
            out = {k.lower(): v for k, v in resp.getheaders()}
            status = resp.status
        finally:
            conn.close()
        return status, out, data

    def cookie_headers(self):
        return {"Cookie": "aik_seat=%s" % self.token()}

    def chat(self, message, sid="default", timeout=25):
        return self.request("POST", "/api/chat",
                            {"message": message, "session": sid},
                            self.cookie_headers(), timeout=timeout)

    # ---- B5.2 确认端点 ----
    def confirm_get(self, sid="default", headers=None):
        st, hdr, body = self.request(
            "GET", "/api/chat/confirm?session=" + sid,
            headers=headers if headers is not None else self.cookie_headers())
        return st, jbody(body)

    def confirm_post(self, sid, turn, cid, answer, headers=None):
        st, hdr, body = self.request(
            "POST", "/api/chat/confirm",
            {"session": sid, "turn": turn, "id": cid, "answer": answer},
            headers if headers is not None else self.cookie_headers())
        return st, jbody(body)

    def wait_pending(self, sid="default", timeout=10.0):
        """轮询 GET /api/chat/confirm 直到有 pending；返回 dict 或 None。"""
        end = time.time() + timeout
        while time.time() < end:
            st, j = self.confirm_get(sid)
            if st == 200 and isinstance(j.get("pending"), dict):
                return j["pending"]
            time.sleep(0.05)
        return None


def jbody(data):
    try:
        return json.loads(data.decode("utf-8"))
    except Exception:
        return {}


def valid_occ_sid(value):
    return isinstance(value, str) and re.fullmatch(r"ses_[0-9a-f]{32}", value) is not None
