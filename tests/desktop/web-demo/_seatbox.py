#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-2.0
"""_seatbox.py - B5/W2 web 桌面席位台架（不依赖 QEMU / root / 网络 / 真模型）.

隔离约定（照 tests/console/tui/test_readtools_pty.py:130-149 的先 pop 再 set）：
HOME、AIK_DESKTOP_ROOT、端口、occ 全部落在本台架的临时目录里；任何 OCC_*/
AIK_DESKTOP_* 都先从环境里 pop 掉再显式设置，绝不读写真实 ~/.occ、~/.aikernel。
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

OCC_ENV_KEYS = (
    "OCC_READ_TOOLS", "OCC_RECALL_TOOL", "OCC_NETCFG_TOOLS", "OCC_ORCH_TOOLS",
    "OCC_MODEL_TOOLS", "OCC_KERNEL_TOOLS", "OCC_TRACE_DIR", "OCC_DB",
    "OCC_MODEL_TOML", "OCC_PROVIDER_TOML",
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


def free_port():
    s = socket.socket(socket.AF_INET, socket.SOCK_STREAM)
    s.bind(("127.0.0.1", 0))
    port = s.getsockname()[1]
    s.close()
    return port


STUB_SRC = r'''#!/usr/bin/env python3
import json, os, sys, time

def record(kind, extra):
    path = os.environ.get("STUB_LOG")
    if not path:
        return
    env = {k: os.environ.get(k) for k in (
        "OCC_READ_TOOLS", "OCC_RECALL_TOOL", "OCC_NETCFG_TOOLS",
        "OCC_ORCH_TOOLS", "AIK_DESKTOP_SEAT", "HOME")}
    with open(path, "a", encoding="utf-8") as fh:
        fh.write(json.dumps({"kind": kind, "argv": sys.argv[1:], "env": env,
                             "extra": extra}, ensure_ascii=False) + "\n")

def frame(op, payload):
    return op + bytes([len(payload) >> 8, len(payload) & 0xFF]) + payload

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
    prompt = sys.stdin.buffer.read()
    record("chat", {"db": db, "sid": sid, "ident": ident,
                    "prompt": prompt.decode("utf-8", "replace")})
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
        sys.stdout.flush()
        sys.exit(0)
    if mode == "slow":
        time.sleep(30)
        sys.exit(0)
    text = ("echo:" + prompt.decode("utf-8")).encode("utf-8")
    # 先吐一段会被 R 丢弃的文本，再吐完整回复：验证 R = 重置已收文本
    out = frame(b"T", "即将重置".encode("utf-8")) + frame(b"R", b"") + frame(b"T", text)
    sys.stdout.buffer.write(out)
    sys.stdout.flush()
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
                 extra_env=None, apps_dir="/nonexistent-applications"):
        self.tmp = tempfile.mkdtemp(prefix="b5w2-")
        self.home = os.path.join(self.tmp, "home")
        os.makedirs(self.home, mode=0o700)
        self.stub_log_path = os.path.join(self.tmp, "stub.log")
        self.stub = write_stub(self.tmp) if use_stub else None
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
        if use_stub:
            env["AIK_DESKTOP_OCC"] = self.stub
            env["STUB_LOG"] = self.stub_log_path
            env["STUB_MODE"] = stub_mode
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

    def identity(self):
        st = os.stat(self.db_path())
        return "%x:%x" % (st.st_dev, st.st_ino)

    # ---- HTTP ----
    def request(self, method, path, body=None, headers=None, host=None):
        conn = http.client.HTTPConnection("127.0.0.1", self.port, timeout=25)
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

    def chat(self, message, sid="default"):
        return self.request("POST", "/api/chat",
                            {"message": message, "session": sid},
                            self.cookie_headers())


def jbody(data):
    try:
        return json.loads(data.decode("utf-8"))
    except Exception:
        return {}


def valid_occ_sid(value):
    return isinstance(value, str) and re.fullmatch(r"ses_[0-9a-f]{32}", value) is not None
