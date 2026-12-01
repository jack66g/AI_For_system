#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-2.0
"""test_no_direct_model.py - 桌面不再直连模型、不再读 model.toml.

断言：
  ① 源码：dtchat.c / desktopd.c / Makefile / README 里没有硬编码模型端点，
     没有 cloud/http 出网底座（grep 0 命中）；
  ② 行为：在隔离 HOME 里放一份指向本地“假模型端点”的 model.toml，跑一轮
     聊天，假端点 0 连接（desktopd 既没读 base_url，也没出网）；
  ③ 行为：/api/model 不再回显 base_url/model，只报 backend=occ。
运行：python3 tests/desktop/web-demo/test_no_direct_model.py
"""
import os
import socket
import sys
import threading

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))

from _seatbox import REPO, WEB, Case, Seat, ensure_built, jbody


def grep_file(path, needle):
    with open(path, "r", encoding="utf-8", errors="replace") as fh:
        return [i + 1 for i, line in enumerate(fh) if needle in line]


def test_source(c):
    dtchat = os.path.join(WEB, "dtchat.c")
    desktopd = os.path.join(WEB, "desktopd.c")
    makefile = os.path.join(WEB, "Makefile")

    c.check("src-dtchat-no-endpoint", grep_file(dtchat, "api.deepseek.com") == [],
            grep_file(dtchat, "api.deepseek.com"))
    c.check("src-dtchat-no-https-post", grep_file(dtchat, "https_post_stream") == [],
            grep_file(dtchat, "https_post_stream"))
    c.check("src-dtchat-uses-occ", len(grep_file(dtchat, "--desktop-chat")) >= 1)
    c.check("src-desktopd-no-https-init", grep_file(desktopd, "https_init") == [],
            grep_file(desktopd, "https_init"))
    c.check("src-desktopd-no-cloud-http", grep_file(desktopd, "cloud/http") == [],
            grep_file(desktopd, "cloud/http"))
    c.check("src-makefile-no-mbedtls", grep_file(makefile, "libmbedtls.a") == [],
            grep_file(makefile, "libmbedtls.a"))
    c.check("src-makefile-no-http-client",
            grep_file(makefile, "HTTP_CLIENT_OBJ") == [] and
            grep_file(makefile, "http_client.c") == [],
            grep_file(makefile, "http_client.c"))

    # 整个 web-demo 目录（含 README）不得再出现硬编码端点
    hits = []
    for root, _dirs, files in os.walk(WEB):
        for name in files:
            if not name.endswith((".c", ".h", ".md", ".json", ".js", ".html")):
                continue
            p = os.path.join(root, name)
            hits.extend("%s:%d" % (os.path.relpath(p, REPO), ln)
                        for ln in grep_file(p, "api.deepseek.com"))
    c.check("web-demo-no-endpoint", hits == [], hits)


class Sink:
    """本地“模型端点”陷阱：只统计连接数，永不回包。"""

    def __init__(self):
        self.sock = socket.socket(socket.AF_INET, socket.SOCK_STREAM)
        self.sock.setsockopt(socket.SOL_SOCKET, socket.SO_REUSEADDR, 1)
        self.sock.bind(("127.0.0.1", 0))
        self.sock.listen(8)
        self.sock.settimeout(0.2)
        self.port = self.sock.getsockname()[1]
        self.hits = 0
        self.stop = False
        self.thread = threading.Thread(target=self._run, daemon=True)
        self.thread.start()

    def _run(self):
        while not self.stop:
            try:
                conn, _ = self.sock.accept()
            except socket.timeout:
                continue
            except OSError:
                break
            self.hits += 1
            try:
                conn.close()
            except OSError:
                pass

    def close(self):
        self.stop = True
        try:
            self.sock.close()
        except OSError:
            pass
        self.thread.join(timeout=1)


def test_behavior(c):
    sink = Sink()
    try:
        with Seat(seat="vga") as box:
            conf_dir = os.path.join(box.home, ".aikernel")
            os.makedirs(conf_dir, mode=0o700, exist_ok=True)
            with open(os.path.join(conf_dir, "model.toml"), "w",
                      encoding="utf-8") as fh:
                fh.write("[models.cloud]\n")
                fh.write('base_url = "http://127.0.0.1:%d/v1"\n' % sink.port)
                fh.write('api_key = "fake-key-for-test"\n')
                fh.write('model_name = "fake-model"\n')

            st, _, body = box.chat("只走 OCC")
            j = jbody(body)
            c.check("chat-still-works", st == 200 and
                    j.get("reply") == "echo:只走 OCC", (st, body[:200]))
            c.check("sink-no-connect", sink.hits == 0, sink.hits)

            st, _, body = box.request("GET", "/api/model",
                                      headers=box.cookie_headers())
            j = jbody(body)
            c.check("model-endpoint-200", st == 200, (st, body[:200]))
            c.check("model-no-base-url", j.get("base_url") is None, j)
            c.check("model-no-model-name", j.get("model") is None, j)
            c.check("model-backend-occ", j.get("backend") == "occ", j)
            c.check("model-key-loaded-false", j.get("key_loaded") is False, j)
    finally:
        sink.close()


def main():
    ensure_built()
    c = Case("test_no_direct_model")
    test_source(c)
    test_behavior(c)
    return c.done()


if __name__ == "__main__":
    sys.exit(main())
