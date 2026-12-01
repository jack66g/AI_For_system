#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-2.0
"""test_model_config.py - B5.2 模型配置代理：TEST+APPLY 落 0600 model.toml.

用工作树真 occ（REPO/user/ai-runtime/occ/occ，基线已支持 --desktop-model）
+ 本地 mock LLM（流式 /v1/chat/completions）走完整路径。

断言：
  ① POST /api/model/config → 200 {"ok":true,"result":"applied","model":…}；
  ② HOME/.aikernel/model.toml 0600、含模型名；响应/desktopd.log 不含 key；
  ③ 保存后的配置能被真 occ 使用（occ -p 拿到 mock 的回复）；
  ④ 再起一个 desktopd（同 HOME，stub occ）发一句 chat 正常；
  ⑤ 超长 model/url/key、非法 protocol → 400 result=invalid，不落盘；
  ⑥ 探测失败（连接被拒）→ probe_failed，不落盘，响应无 key。

运行：python3 tests/desktop/web-demo/test_model_config.py
"""
import json
import os
import socket
import stat
import subprocess
import sys
import threading
from http.server import BaseHTTPRequestHandler, ThreadingHTTPServer

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))

from _seatbox import (REAL_OCC, Case, Seat, base_env, ensure_built,
                      ensure_real_occ, jbody)

FAKE_KEY = "test-key-not-real"
MODEL = "fixture-chat"


class MockLLM:
    """OpenAI 兼容的流式 mock：一个 content 块 + finish_reason=stop + [DONE]。"""

    def __init__(self, content="pong"):
        self.calls = []
        fixture = self

        class Handler(BaseHTTPRequestHandler):
            def log_message(self, *_args):
                pass

            def do_POST(self):  # noqa: N802 - BaseHTTPRequestHandler 协议
                length = int(self.headers.get("Content-Length") or 0)
                raw = self.rfile.read(length) if length else b""
                try:
                    body = json.loads(raw.decode("utf-8"))
                except Exception:
                    body = {}
                fixture.calls.append({"path": self.path, "body": body})
                self.send_response(200)
                self.send_header("Content-Type", "text/event-stream")
                self.end_headers()

                def event(payload):
                    self.wfile.write(
                        ("data: " + json.dumps(payload, ensure_ascii=False) +
                         "\n\n").encode("utf-8"))
                    self.wfile.flush()

                try:
                    event({"id": "mock", "object": "chat.completion.chunk",
                           "choices": [{"index": 0,
                                        "delta": {"role": "assistant",
                                                  "content": content},
                                        "finish_reason": None}]})
                    event({"id": "mock", "object": "chat.completion.chunk",
                           "choices": [{"index": 0, "delta": {},
                                        "finish_reason": "stop"}]})
                    self.wfile.write(b"data: [DONE]\n\n")
                    self.wfile.flush()
                except (BrokenPipeError, ConnectionResetError):
                    pass

        self.server = ThreadingHTTPServer(("127.0.0.1", 0), Handler)
        self.port = self.server.server_port
        self.thread = threading.Thread(target=self.server.serve_forever,
                                       daemon=True)
        self.thread.start()

    def url(self):
        return "http://127.0.0.1:%d/v1" % self.port

    def close(self):
        self.server.shutdown()
        self.server.server_close()
        self.thread.join(4)


def run_occ_p(home, prompt, timeout=90):
    env = base_env()
    env["HOME"] = home
    env["OCC_DB"] = os.path.join(home, ".occ", "sessions.db")
    env["OCC_BIND"] = "off"
    env["OCC_READ_TOOLS"] = "0"
    env["OCC_RECALL_TOOL"] = "0"
    env["OCC_NETCFG_TOOLS"] = "0"
    env["OCC_ORCH_TOOLS"] = "0"
    env["OCC_LLM_RETRY_MAX"] = "1"
    env["OCC_LLM_RETRY_TIMEOUT_MAX"] = "1"
    env["OCC_LLM_RETRY_BASE_MS"] = "50"
    env["OCC_LLM_RETRY_CAP_MS"] = "100"
    proc = subprocess.run([REAL_OCC, "-p", prompt], env=env, cwd=home,
                          stdout=subprocess.PIPE, stderr=subprocess.PIPE,
                          text=True, encoding="utf-8", errors="replace",
                          timeout=timeout)
    return proc.stdout + proc.stderr, proc.returncode


def free_closed_port():
    s = socket.socket(socket.AF_INET, socket.SOCK_STREAM)
    s.bind(("127.0.0.1", 0))
    port = s.getsockname()[1]
    s.close()
    return port


def test_success(c):
    ensure_real_occ()
    llm = MockLLM("pong")
    box = Seat(seat="vga", real_occ=True)
    try:
        box.__enter__()
        # ⑤ 先跑参数校验：超长/非法 protocol 不 spawn、不落盘、响应无 key
        st, _, body = box.request(
            "POST", "/api/model/config",
            {"protocol": "openai", "model": "m" * 96, "url": llm.url(),
             "api_key": FAKE_KEY}, box.cookie_headers())
        j = jbody(body)
        c.check("mc-long-model-400", st == 400, (st, body[:200]))
        c.check("mc-long-model-result", j.get("result") == "invalid", j)
        c.check("mc-long-model-no-key",
                FAKE_KEY not in body.decode("utf-8", "replace"))
        st, _, body = box.request(
            "POST", "/api/model/config",
            {"protocol": "bogus", "model": MODEL, "url": llm.url(),
             "api_key": FAKE_KEY}, box.cookie_headers())
        j = jbody(body)
        c.check("mc-bad-proto-400", st == 400, (st, body[:200]))
        c.check("mc-bad-proto-result", j.get("result") == "invalid", j)
        st, _, body = box.request(
            "POST", "/api/model/config",
            {"protocol": "openai", "model": MODEL, "url": llm.url(),
             "api_key": "k" * 768}, box.cookie_headers())
        c.check("mc-long-key-400", st == 400, (st, body[:200]))
        c.check("mc-no-file-after-invalid",
                not os.path.exists(box.model_toml()), box.model_toml())

        # ① TEST + APPLY
        st, _, body = box.request(
            "POST", "/api/model/config",
            {"protocol": "openai", "model": MODEL, "url": llm.url(),
             "api_key": FAKE_KEY}, box.cookie_headers())
        j = jbody(body)
        text = body.decode("utf-8", "replace")
        c.check("mc-applied-200", st == 200, (st, text[:300]))
        c.check("mc-applied-ok", j.get("ok") is True, j)
        c.check("mc-applied-result", j.get("result") == "applied", j)
        c.check("mc-applied-model", j.get("model") == MODEL, j)
        c.check("mc-applied-no-key", FAKE_KEY not in text)

        # ② 文件卫生
        path = box.model_toml()
        c.check("mc-file-exists", os.path.isfile(path), path)
        if os.path.isfile(path):
            mode = stat.S_IMODE(os.stat(path).st_mode)
            c.check("mc-file-0600", mode == 0o600, oct(mode))
            with open(path, "r", encoding="utf-8") as fh:
                conf = fh.read()
            c.check("mc-file-model", MODEL in conf, conf[:200])
            c.check("mc-file-key", FAKE_KEY in conf, "key should be stored")
        c.check("mc-log-no-key", FAKE_KEY not in box.log_text(),
                "desktopd.log contains key")
        c.check("mc-log-method-path",
                "POST /api/model/config -> 200" in box.log_text(),
                box.log_text()[-400:])
        c.check("mc-probe-called", len(llm.calls) >= 1, len(llm.calls))
        if llm.calls:
            c.check("mc-probe-path", llm.calls[0]["path"].endswith(
                "/chat/completions"), llm.calls[0]["path"])
            c.check("mc-probe-model",
                    llm.calls[0]["body"].get("model") == MODEL,
                    llm.calls[0]["body"].get("model"))

        # ③ 真 occ -p 用保存的配置
        out, rc = run_occ_p(box.home, "ping")
        c.check("mc-occ-p-rc", rc == 0, (rc, out[-300:]))
        c.check("mc-occ-p-reply", "pong" in out, out[-300:])

        # ④ 再起一个 desktopd（同 HOME，stub）发一句 chat
        with Seat(seat="vga", root="tmp", home=box.home) as box2:
            st, _, body = box2.chat("配置后聊一句")
            j = jbody(body)
            c.check("mc-desktopd-chat-200", st == 200, (st, body[:200]))
            c.check("mc-desktopd-chat-reply",
                    j.get("reply") == "echo:配置后聊一句", j.get("reply"))
    finally:
        box.close()
        llm.close()


def test_probe_failure(c):
    ensure_real_occ()
    box = Seat(seat="vga", real_occ=True)
    try:
        box.__enter__()
        url = "http://127.0.0.1:%d/v1" % free_closed_port()
        st, _, body = box.request(
            "POST", "/api/model/config",
            {"protocol": "openai", "model": MODEL, "url": url,
             "api_key": FAKE_KEY}, box.cookie_headers())
        j = jbody(body)
        text = body.decode("utf-8", "replace")
        c.check("mc-probe-failed-status", st in (502, 504), (st, text[:300]))
        c.check("mc-probe-failed-ok", j.get("ok") is False, j)
        c.check("mc-probe-failed-result", j.get("result") == "probe_failed", j)
        c.check("mc-probe-failed-error", bool(j.get("error")), j)
        c.check("mc-probe-failed-no-key", FAKE_KEY not in text)
        c.check("mc-probe-failed-no-file",
                not os.path.exists(box.model_toml()), box.model_toml())
        c.check("mc-probe-failed-log-no-key", FAKE_KEY not in box.log_text())
    finally:
        box.close()


def main():
    ensure_built()
    c = Case("test_model_config")
    test_success(c)
    test_probe_failure(c)
    return c.done()


if __name__ == "__main__":
    sys.exit(main())
