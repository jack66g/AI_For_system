#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-2.0
"""mock_desktop_llm.py - B5 W1 桌面入口演练用可控 LLM（仅测试，明标）

用法: python3 mock_desktop_llm.py <port> <req_dir> <ctrl_file>

每次 POST /v1/chat/completions：
  - 请求体原样落 <req_dir>/req_<n>.json（演练断言用）
  - 读 <ctrl_file>（JSON）决定本轮首请求的行为：
      {"mode":"plain"}                                  -> 纯文本回复
      {"mode":"read","path":"<abs>"}                    -> read 工具调用
      {"mode":"write","path":"<abs>","content":"..."}   -> write 工具调用
  - 若请求的最后一条消息是 role=tool（模型已看到工具结果），回
    "DESKTOP-TOOL-RESULT::<工具输出前 240 字符>"；工具输出以 ERROR
    开头（确认被拒/门拒）时回 "DESKTOP-TOOL-DENIED::..."——演练据此
    断言工具真的执行/拒绝、结果真的回灌。无 ctrl 文件=plain。

仅测试：本地回放固定 SSE，不触网；不读任何用户配置。
"""
import json
import os
import sys
from http.server import BaseHTTPRequestHandler, ThreadingHTTPServer

PORT = int(sys.argv[1])
REQ_DIR = sys.argv[2]
CTRL = sys.argv[3]


def frame(obj):
    return 'data: ' + json.dumps(obj, ensure_ascii=False) + '\n\n'


def text_reply(text):
    return (frame({"choices": [{"delta": {"role": "assistant",
                                          "content": text}}]}) +
            frame({"choices": [{"delta": {}, "finish_reason": "stop"}]}) +
            frame({"choices": [], "usage": {"prompt_tokens": 30,
                                            "completion_tokens": 10}}) +
            'data: [DONE]\n\n')


def tool_reply(name, args_json):
    return (frame({"choices": [{"delta": {
                 "role": "assistant",
                 "tool_calls": [{"index": 0, "id": "call_d1",
                                 "type": "function",
                                 "function": {"name": name,
                                              "arguments": args_json}}]}}]}) +
            frame({"choices": [{"delta": {},
                                "finish_reason": "tool_calls"}]}) +
            frame({"choices": [], "usage": {"prompt_tokens": 40,
                                            "completion_tokens": 8}}) +
            'data: [DONE]\n\n')


def tool_output(req):
    """最后一条消息是 tool 时返回其输出文本，否则 None。"""
    msgs = req.get("messages") or []
    if not msgs or msgs[-1].get("role") != "tool":
        return None
    content = msgs[-1].get("content")
    if isinstance(content, str):
        return content
    if isinstance(content, list):
        parts = []
        for part in content:
            if isinstance(part, dict):
                parts.append(str(part.get("output", "")))
        return "\n".join(parts)
    return str(content)


def read_ctrl():
    try:
        with open(CTRL, "r", encoding="utf-8") as f:
            return json.load(f)
    except (OSError, ValueError):
        return {"mode": "plain"}


class Handler(BaseHTTPRequestHandler):
    protocol_version = "HTTP/1.1"
    seq = 0

    def do_POST(self):
        length = int(self.headers.get("Content-Length") or 0)
        body = self.rfile.read(length)
        Handler.seq += 1
        with open(os.path.join(REQ_DIR, "req_%d.json" % Handler.seq),
                  "wb") as f:
            f.write(body)
        try:
            req = json.loads(body)
        except ValueError:
            req = {}
        seen = tool_output(req)
        if seen is not None:
            tag = "DESKTOP-TOOL-DENIED::" if seen.lstrip().startswith("ERROR") \
                else "DESKTOP-TOOL-RESULT::"
            out = text_reply(tag + seen[:240])
        else:
            ctrl = read_ctrl()
            mode = ctrl.get("mode", "plain")
            if mode == "read":
                out = tool_reply("read", json.dumps({"path": ctrl["path"]}))
            elif mode == "write":
                out = tool_reply("write", json.dumps({
                    "path": ctrl["path"],
                    "content": ctrl.get("content", "x"),
                }))
            else:
                out = text_reply("DESKTOP-PLAIN-OK")
        payload = out.encode("utf-8")
        self.send_response(200)
        self.send_header("Content-Type", "text/event-stream")
        self.send_header("Content-Length", str(len(payload)))
        self.end_headers()
        self.wfile.write(payload)

    def log_message(self, *args):
        pass


def main():
    srv = ThreadingHTTPServer(("127.0.0.1", PORT), Handler)
    srv.serve_forever()


if __name__ == "__main__":
    main()
