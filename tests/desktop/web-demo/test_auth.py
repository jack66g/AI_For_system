#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-2.0
"""test_auth.py - 浏览器侧身份：Host / Origin / token / cookie（零 UI 改动）.

断言：
  ① /api/* 无 token → 401 纯文本（提示读 $AIK_DESKTOP_ROOT/url）；
  ② Host 不是 127.0.0.1|localhost:[::1] + 本端口 → 403；
  ③ 有 Origin 但跨站 → 403；
  ④ ?token=<hex> 命中 → Set-Cookie(aik_seat, HttpOnly, SameSite=Strict) + 302
     到去掉 query 的同路径；错 token → 401；
  ⑤ Cookie / Authorization: Bearer 两种都能过 /api/*；
  ⑥ /api/theme 与静态资源免 token；token/url 文件 0600。
运行：python3 tests/desktop/web-demo/test_auth.py
"""
import os
import stat
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))

from _seatbox import Case, Seat, ensure_built, jbody


def test_auth(c):
    with Seat(seat="vga") as box:
        tok = box.token()
        host = "127.0.0.1:%d" % box.port

        st, hdr, body = box.request("GET", "/api/chat/history?session=default")
        c.check("no-token-401", st == 401, (st, body[:120]))
        c.check("no-token-text",
                hdr.get("content-type", "").startswith("text/plain"),
                hdr.get("content-type"))
        c.check("no-token-hint", b"/url" in body, body[:200])

        st, hdr, _ = box.request("GET", "/api/health", host="evil.example:%d" % box.port)
        c.check("bad-host-403", st == 403, st)

        st, _, _ = box.request("GET", "/api/health", host="localhost:%d" % (box.port + 1))
        c.check("host-port-mismatch-403", st == 403, st)

        st, _, _ = box.request("GET", "/api/health",
                               headers={"Origin": "http://evil.example"})
        c.check("cross-origin-403", st == 403, st)

        st, _, _ = box.request("GET", "/api/health",
                               headers={"Origin": "http://127.0.0.1:%d" % box.port})
        c.check("same-origin-401-without-token", st == 401, st)

        st, hdr, _ = box.request("GET", "/?token=%s" % tok)
        c.check("token-302", st == 302, st)
        c.check("token-location", hdr.get("location") == "/", hdr.get("location"))
        cookie = hdr.get("set-cookie", "")
        c.check("token-set-cookie", ("aik_seat=%s" % tok) in cookie, cookie)
        c.check("token-cookie-httponly", "HttpOnly" in cookie, cookie)
        c.check("token-cookie-samesite", "SameSite=Strict" in cookie, cookie)
        c.check("token-cookie-path", "Path=/" in cookie, cookie)

        st, hdr, body = box.request("GET", "/api/chat/history?session=default",
                                    headers={"Cookie": "aik_seat=%s" % tok})
        c.check("cookie-200", st == 200, (st, body[:120]))
        j = jbody(body)
        c.check("history-shape", j.get("session") == "default" and
                isinstance(j.get("messages"), list), j)

        st, _, body = box.request("GET", "/api/health",
                                  headers={"Authorization": "Bearer %s" % tok})
        c.check("bearer-200", st == 200, (st, body[:120]))

        st, _, _ = box.request("GET", "/api/health",
                               headers={"Cookie": "aik_seat=%s" % ("0" * 64)})
        c.check("wrong-cookie-401", st == 401, st)

        st, _, _ = box.request("GET", "/?token=%s" % ("0" * 64))
        c.check("wrong-token-401", st == 401, st)

        st, _, body = box.request("GET", "/api/theme")
        c.check("theme-exempt-200", st == 200, (st, body[:120]))

        st, _, body = box.request("GET", "/")
        c.check("static-exempt-200", st == 200, st)
        c.check("static-html", b"<html" in body.lower() or b"<!doctype" in body.lower(),
                body[:80])

        # 带 cookie 的 POST /api/chat 走 stub（证明鉴权后聊天路径通）
        st, _, body = box.request("POST", "/api/chat",
                                  {"message": "鉴权后聊天", "session": "default"},
                                  {"Cookie": "aik_seat=%s" % tok})
        j = jbody(body)
        c.check("chat-with-cookie-200", st == 200, (st, body[:200]))
        c.check("chat-with-cookie-reply", j.get("reply") == "echo:鉴权后聊天",
                j.get("reply"))

        # 文件卫生：token/url 0600，url 指向本端口
        for name in ("token", "url"):
            p = os.path.join(box.root, name)
            mode = stat.S_IMODE(os.stat(p).st_mode)
            c.check("%s-0600" % name, mode == 0o600, oct(mode))
        c.check("url-content", box.url() ==
                "http://127.0.0.1:%d/?token=%s" % (box.port, tok), box.url())
        c.check("token-hex64", len(tok) == 64 and
                all(ch in "0123456789abcdef" for ch in tok), tok)

        logp = os.path.join(box.root, "desktopd.log")
        c.check("seat-log-exists", os.path.isfile(logp), logp)
        if os.path.isfile(logp):
            mode = stat.S_IMODE(os.stat(logp).st_mode)
            c.check("seat-log-0600", mode == 0o600, oct(mode))
            c.check("seat-log-mode", "seat=vga" in box.log_text(),
                    box.log_text()[-200:])
        c.check("url-file-address", box.url().startswith(
            "http://127.0.0.1:%d/?token=" % box.port), box.url())


def main():
    ensure_built()
    c = Case("test_auth")
    test_auth(c)
    return c.done()


if __name__ == "__main__":
    sys.exit(main())
