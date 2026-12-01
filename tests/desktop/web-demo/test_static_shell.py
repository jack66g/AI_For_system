#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-2.0
"""test_static_shell.py - AIK_DESKTOP_SEAT=none = 系统静态壳（无席位会话）.

断言：
  ① POST /api/chat 一律 503 {"error": "no seat session"}（带合法 token 也一样）；
  ② GET /api/chat?fallback=… 也是 503（同一个入口“一律”）；
  ③ 不 spawn occ（stub 日志文件根本不存在）、不建 ~/.occ；
  ④ 其它 UI/静态接口照旧可用（/、/api/theme、/api/health）。
运行：python3 tests/desktop/web-demo/test_static_shell.py
"""
import os
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))

from _seatbox import Case, Seat, ensure_built, jbody


def test_static_shell(c):
    with Seat(seat="none", root="tmp") as box:
        tok = box.token()
        hdr = {"Cookie": "aik_seat=%s" % tok}

        st, _, body = box.request("POST", "/api/chat",
                                  {"message": "hi", "session": "default"}, hdr)
        j = jbody(body)
        c.check("static-chat-503", st == 503, (st, body[:200]))
        c.check("static-chat-error", j.get("error") == "no seat session", j)

        st, _, body = box.request("GET", "/api/chat?fallback=hi", headers=hdr)
        j = jbody(body)
        c.check("static-get-chat-503", st == 503, (st, body[:200]))
        c.check("static-get-chat-error", j.get("error") == "no seat session", j)

        c.check("static-no-stub-spawn", not os.path.exists(box.stub_log_path),
                box.stub_log_path)
        c.check("static-no-occ-dir",
                not os.path.isdir(os.path.join(box.home, ".occ")),
                os.path.join(box.home, ".occ"))
        c.check("static-no-chats",
                not os.path.isdir(os.path.join(box.root, "chats")) or
                not os.listdir(os.path.join(box.root, "chats")),
                os.listdir(os.path.join(box.root, "chats"))
                if os.path.isdir(os.path.join(box.root, "chats")) else "no dir")

        st, _, _ = box.request("GET", "/")
        c.check("static-index-200", st == 200, st)
        st, _, _ = box.request("GET", "/api/theme")
        c.check("static-theme-200", st == 200, st)
        st, _, body = box.request("GET", "/api/health", headers=hdr)
        c.check("static-health-200", st == 200, (st, body[:120]))


def main():
    ensure_built()
    c = Case("test_static_shell")
    test_static_shell(c)
    return c.done()


if __name__ == "__main__":
    sys.exit(main())
