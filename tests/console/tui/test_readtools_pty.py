#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-2.0
"""test_readtools_pty.py - B4 读工具 PTY 闭环（真 occ + pty + mock LLM）

链路：occ TUI（pty）→ mock LLM（127.0.0.1，明标假 key）→ toolCall
→ occ_tool_exec → 15 件 typed 只读工具（本台架用 service_status/process_list）
→ 结果落库/落 trace/落策略审计 → mock 回投收口。

断言：
  ① /tools 第一段 26 件（基础 9 + typed 15 + recall + netcfg）且 15 件名字可见；
     第二段 237 件“只读目录/未接执行器/不可执行”。
  ② 结果 JSON 可解析且 schema=aik-read/1；process_list ok=true。
  ③ $HOME/.occ/trace/*.jsonl 有 tool_exec 行。
  ④ $HOME/.aikernel/audit.log 每次调用恰一行 danger=R confirm=read-tool（无第二条）。
  ⑤ plan 模式 service_status 放行并审计；write 被拒（× + 文件不存在 + DENY/plan 审计）。
  ⑥ 末行 "N ok, 0 fail"，退出 0。

隔离：HOME、DB、trace、审计全部指向本台架临时目录；不连真实网络/密钥。
运行：python3 test_readtools_pty.py（L1，非 root 可；需已构建 occ 与 A 路读工具）。
"""
import fcntl
import glob
import json
import os
import pty
import select
import shutil
import signal
import socket
import sqlite3
import struct
import subprocess
import sys
import termios
import time

HERE = os.path.dirname(os.path.abspath(__file__))
REPO = os.path.abspath(os.path.join(HERE, "../../.."))
OCC = os.path.join(REPO, "user/ai-runtime/occ/occ")
MOCK = os.path.join(HERE, "mock_w2_llm.py")
TOOLS_JSON = os.path.join(REPO, "user/ai-runtime/executor/tools.json")
ROOT = "/tmp/b4readtools_%d" % os.getpid()
HOME = os.path.join(ROOT, "home")
WD = os.path.join(ROOT, "wd")
REQ = os.path.join(ROOT, "req")
DB = os.path.join(ROOT, "sessions.db")
MODEL = os.path.join(ROOT, "model.toml")
POLICY = os.path.join(ROOT, "policy.conf")
AUDIT = os.path.join(HOME, ".aikernel", "audit.log")

READ_TOOLS = (
    "service_status", "log_query", "process_list", "disk_usage", "pkg_status",
    "session_list", "boot_status", "firewall_status", "time_status",
    "cgroup_status", "upgrade_status", "conntrack_list", "file_hash",
    "policy_status", "audit_status",
)

npass = 0
nfail = 0


def ok(name, cond):
    global npass, nfail
    print("%s %s" % ("ok  " if cond else "FAIL", name), flush=True)
    if cond:
        npass += 1
    else:
        nfail += 1
    return cond


def free_port():
    s = socket.socket(socket.AF_INET, socket.SOCK_STREAM)
    s.bind(("127.0.0.1", 0))
    p = s.getsockname()[1]
    s.close()
    return p


def write_ctl(tool, args):
    with open(os.path.join(REQ, "ctl"), "w", encoding="utf-8") as f:
        f.write("TOOL=%s\nARGS=%s\n" % (tool, json.dumps(args)))


def audit_lines():
    try:
        with open(AUDIT, "r", encoding="utf-8", errors="replace") as f:
            return [ln.rstrip("\n") for ln in f if ln.strip()]
    except OSError:
        return []


def read_rows():
    try:
        db = sqlite3.connect("file:%s?mode=ro" % DB, uri=True)
        try:
            return db.execute(
                "SELECT tool, result_json, rc FROM occ_toolcall "
                "ORDER BY rowid").fetchall()
        finally:
            db.close()
    except Exception:
        return []


def trace_lines():
    out = []
    for p in glob.glob(os.path.join(HOME, ".occ", "trace", "*.jsonl")):
        try:
            with open(p, "r", encoding="utf-8", errors="replace") as f:
                for ln in f:
                    try:
                        out.append(json.loads(ln))
                    except ValueError:
                        pass
        except OSError:
            pass
    return out


class PTY:
    def __init__(self):
        self.buf = b""
        self.pid, self.fd = pty.fork()
        if self.pid == 0:
            self._child()

    @staticmethod
    def _child():
        for k in ("OCC_ORCH_TOOLS", "OCC_MODEL_TOOLS", "OCC_KERNEL_TOOLS",
                  "OCC_READ_TOOLS", "OCC_RECALL_TOOL", "OCC_NETCFG_TOOLS",
                  "OCC_TRACE_DIR"):
            os.environ.pop(k, None)
        os.environ.update(
            HOME=HOME,
            TERM="xterm",
            AIK_CONSOLE_GATE_SKIP="1",
            OCC_MODEL_TOML=MODEL,
            OCC_DB=DB,
            OCC_CATALOG=os.path.join(ROOT, "none.json"),
            AIKERNEL_POLICY=POLICY,
            AIKERNEL_TOOLS_JSON=TOOLS_JSON,
            OCC_READ_TOOLS="1",
            OCC_RECALL_TOOL="1",
            OCC_NETCFG_TOOLS="1",
            OCC_LLM_RETRY_MAX="1",
            OCC_LLM_RETRY_TIMEOUT_MAX="1",
            OCC_LLM_RETRY_BASE_MS="50",
            OCC_LLM_RETRY_CAP_MS="100",
        )
        os.chdir(WD)
        os.execv(OCC, ["occ"])
        os._exit(127)

    def winsize(self, rows, cols):
        fcntl.ioctl(self.fd, termios.TIOCSWINSZ,
                    struct.pack("HHHH", rows, cols, 0, 0))

    def drain(self, secs):
        end = time.time() + secs
        while time.time() < end:
            r, _, _ = select.select([self.fd], [], [], 0.2)
            if not r:
                continue
            try:
                chunk = os.read(self.fd, 65536)
            except OSError:
                return
            if not chunk:
                return
            self.buf += chunk

    def wait(self, needle, secs, mark=0):
        """等 needle 出现在 buf[mark:]；返回是否命中。"""
        end = time.time() + secs
        nb = needle.encode("utf-8") if isinstance(needle, str) else needle
        while time.time() < end:
            if nb in self.buf[mark:]:
                return True
            self.drain(0.25)
        return nb in self.buf[mark:]

    def send(self, text):
        os.write(self.fd, (text + "\r").encode("utf-8"))

    def send_raw(self, text):
        os.write(self.fd, text.encode("utf-8"))


def wait_alt_screen(p):
    return p.wait("\x1b[?1049h", 10)


def wait_reply(p, mark, secs=20):
    return p.wait("收到工具结果", secs, mark)


def main():
    if not os.path.isfile(OCC):
        print("FAIL occ 不存在：%s（先构建 user/ai-runtime/occ）" % OCC)
        return 1
    if not os.path.isfile(MOCK):
        print("FAIL mock LLM 不存在：%s" % MOCK)
        return 1
    if not os.path.isfile(TOOLS_JSON):
        print("FAIL 注册表不存在：%s" % TOOLS_JSON)
        return 1

    shutil.rmtree(ROOT, ignore_errors=True)
    os.makedirs(HOME)
    os.makedirs(WD)
    os.makedirs(REQ)
    os.makedirs(os.path.join(HOME, ".aikernel"))

    port = free_port()
    with open(MODEL, "w", encoding="utf-8") as f:
        f.write('[models.cloud]\nprovider_type = "openai_compatible"\n'
                'model_name = "mock-model"\nbase_url = "http://127.0.0.1:%d/v1"\n'
                'api_key = "mock-key-not-real"\n' % port)
    with open(POLICY, "w", encoding="utf-8") as f:
        f.write("[root]\nmode = privileged\n[wheel]\nmode = privileged\n"
                "group = b4-nogrp\n[default]\nmode = privileged\n")

    mock = subprocess.Popen([sys.executable, MOCK, str(port), REQ])
    time.sleep(0.6)
    p = PTY()
    p.winsize(60, 140)
    if not wait_alt_screen(p):
        print("FAIL 未进入 TUI 备用屏")
        os.kill(p.pid, signal.SIGKILL)
        mock.terminate()
        return 1

    # ---- ① /tools：第一段 26 件（含 15 件 typed），第二段 237 件只读目录 ----
    mark = len(p.buf)
    p.send("/tools")
    ok("/tools 第一段 26 件", p.wait("OCC 可执行工具（26）", 10, mark))
    for name in READ_TOOLS:
        ok("/tools 含 %s" % name, p.wait(name, 2, mark))
    ok("/tools 第二段 237 件只读目录",
       p.wait("内核工具注册表（237，只读目录，OCC 未接执行器）", 10, mark))
    p.send_raw("\x1b")                  # Esc 关闭 overlay（不附带回车）
    p.drain(1)

    # ---- ② service_status / process_list：工具树 + JSON + trace + 审计 ----
    write_ctl("service_status", {"action": "list", "limit": 5})
    mark = len(p.buf)
    p.send("read-service")
    ok("turn1 收口（service_status）", wait_reply(p, mark))
    ok("工具树出现 service_status", p.wait("service_status", 5, mark))
    ok("工具树枝干出现", p.wait("├", 5, mark))

    write_ctl("process_list", {"action": "list", "limit": 5})
    mark = len(p.buf)
    p.send("read-process")
    ok("turn2 收口（process_list）", wait_reply(p, mark))
    ok("工具树出现 process_list", p.wait("process_list", 5, mark))

    rows = []
    for _ in range(20):
        rows = read_rows()
        if len(rows) >= 2:
            break
        p.drain(0.5)
    ok("落库恰两行 toolcall", len(rows) == 2)
    by_tool = {r[0]: r for r in rows}
    for name in ("service_status", "process_list"):
        ok("DB 有 %s" % name, name in by_tool)
    good_schema = True
    for name in ("service_status", "process_list"):
        if name not in by_tool:
            good_schema = False
            continue
        try:
            obj = json.loads(by_tool[name][1])
        except (TypeError, ValueError):
            good_schema = False
            continue
        good_schema = good_schema and obj.get("schema") == "aik-read/1" \
            and obj.get("tool") == name and isinstance(obj.get("ok"), bool)
    ok("结果 JSON 可解析（aik-read/1）", good_schema)
    if "process_list" in by_tool:
        try:
            obj = json.loads(by_tool["process_list"][1])
            ok("process_list ok=true 且有 data",
               obj.get("ok") is True and isinstance(obj.get("data"), dict))
        except (TypeError, ValueError):
            ok("process_list ok=true 且有 data", False)

    tr = [r for r in trace_lines()
          if r.get("event") == "tool_exec"
          and r.get("tool") in ("service_status", "process_list")]
    ok("trace 有 tool_exec 行", len(tr) >= 2)
    ok("trace tool 名齐全",
       {"service_status", "process_list"} <= {r.get("tool") for r in tr})

    lines = audit_lines()
    readrows = [ln for ln in lines if "confirm=read-tool" in ln]
    ok("审计恰两行 read-tool", len(readrows) == 2)
    for name in ("service_status", "process_list"):
        hit = [ln for ln in readrows if "tool=%s" % name in ln]
        ok("审计 %s 恰一行" % name, len(hit) == 1)
        ok("审计 %s danger=R" % name,
           bool(hit) and "danger=R" in hit[0] and "confirm=read-tool" in hit[0])

    # ---- ③ plan：service_status 放行，write 被拒 ----
    mark = len(p.buf)
    p.send("/plan")
    ok("进入 plan 模式", p.wait("已进入 plan", 10, mark))
    p.drain(1)
    a0 = len([ln for ln in audit_lines() if "confirm=read-tool" in ln])
    p0 = len([ln for ln in audit_lines() if "confirm=plan" in ln])

    write_ctl("service_status", {"action": "failed", "limit": 5})
    mark = len(p.buf)
    p.send("plan-read")
    ok("plan 下 service_status 收口", wait_reply(p, mark))
    readrows = [ln for ln in audit_lines() if "confirm=read-tool" in ln]
    ok("plan 下 service_status 新增恰一行 R 审计",
       len(readrows) == a0 + 1 and "tool=service_status" in readrows[-1])

    write_ctl("write", {"path": "plan-write.txt", "content": "b4"})
    mark = len(p.buf)
    p.send("plan-write")
    ok("plan 下 write 收口", wait_reply(p, mark))
    ok("plan 下 write 工具树 ×", p.wait("×", 5, mark))
    ok("plan 下 write 文件不存在",
       not os.path.exists(os.path.join(WD, "plan-write.txt")))
    planrows = [ln for ln in audit_lines() if "confirm=plan" in ln]
    ok("plan 下 write 新增恰一行 DENY/plan",
       len(planrows) == p0 + 1 and "tool=write" in planrows[-1]
       and "result=DENY" in planrows[-1] and "confirm=plan" in planrows[-1])
    ok("plan 下 write 无 read-tool 审计",
       len([ln for ln in audit_lines() if "confirm=read-tool" in ln]) == a0 + 1)

    # ---- 收尾 ----
    try:
        os.kill(p.pid, signal.SIGKILL)
        os.waitpid(p.pid, 0)
    except Exception:
        pass
    try:
        mock.terminate()
        mock.wait(timeout=5)
    except Exception:
        pass
    print("test_readtools_pty: %d ok, %d fail" % (npass, nfail))
    return 0 if nfail == 0 else 1


if __name__ == "__main__":
    sys.exit(main())
