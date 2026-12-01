#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-2.0
"""test_confirm.py - B5.2 桌面确认卡：C/A 帧、pending 注册表、y/n/s 三键.

断言：
  ① y：pending 字段齐全（turn/id/tool/risk/why/digest/ses_allow）→ POST y →
     桩落文件、聊天返回 confirm:y:created:…；turn 结束 pending 清空；
  ② n：拒绝后桩不落文件，聊天返回 confirm:n:refused:…；
  ③ s：本 turn 放行且入库；下一 turn 的 OCC_DESKTOP_SES_ALLOW 带该键、
     不再问确认（桩回 session-allow:…）；
  ④ 同 session 并发第二个 /api/chat → 409；错 turn / 错 id → 409 no_pending；
     answer 非法 → 400；GET 无 token → 401；
  ⑤ ses_allow=0 时 s 被拒（409 s_not_allowed）且不入表；
  ⑥ 超时退出的 turn 结束即清 pending；坏 C 帧 / 半帧 → 502 协议错；
  ⑦ 响应与 desktopd.log 不出现 HOME 里的假 API key。

AIK_TEST_REAL_OCC=1 时改用工作树真 occ（基线尚无 A 帧模式，本套预期失败）。
运行：python3 tests/desktop/web-demo/test_confirm.py
"""
import os
import re
import sys
import threading
import time

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))

from _seatbox import WEB, Case, Seat, ensure_built, jbody

FAKE_KEY = "test-key-not-real"


def fake_model_conf(box):
    """HOME 里塞一份带假 key 的 model.toml：desktopd 不应读取/回显它。"""
    conf_dir = os.path.join(box.home, ".aikernel")
    os.makedirs(conf_dir, mode=0o700, exist_ok=True)
    with open(os.path.join(conf_dir, "model.toml"), "w", encoding="utf-8") as fh:
        fh.write("[models.cloud]\n")
        fh.write('api_key = "%s"\n' % FAKE_KEY)
        fh.write('model_name = "fake-model"\n')


def start_chat(box, message, sid="default"):
    out = {}

    def run():
        try:
            out["r"] = box.chat(message, sid, timeout=40)
        except Exception as exc:  # noqa: BLE001 - 结果如实报给断言
            out["e"] = exc

    thread = threading.Thread(target=run, daemon=True)
    thread.start()
    return thread, out


def expect_pending(c, box, label):
    p = box.wait_pending("default", timeout=15)
    c.check(label + "-pending", isinstance(p, dict), p)
    if not isinstance(p, dict):
        return None
    c.check(label + "-turn", isinstance(p.get("turn"), str) and
            re.fullmatch(r"[0-9a-f]{16}", p["turn"]) is not None, p.get("turn"))
    c.check(label + "-id", p.get("id") == 1, p.get("id"))
    c.check(label + "-tool", p.get("tool") == "write", p.get("tool"))
    c.check(label + "-risk", p.get("risk") == "W1", p.get("risk"))
    c.check(label + "-why", "写入演示文件" in (p.get("why") or ""), p.get("why"))
    c.check(label + "-digest", "path=" in (p.get("digest") or ""),
            p.get("digest"))
    c.check(label + "-ses-allow-bool", isinstance(p.get("ses_allow"), bool),
            p.get("ses_allow"))
    c.check(label + "-no-key-field", "key" not in p, sorted(p))
    return p


def test_confirm_y(c):
    with Seat(seat="vga", stub_mode="confirm-y") as box:
        fake_model_conf(box)
        thread, out = start_chat(box, "写一个文件")
        p = expect_pending(c, box, "y")
        if p:
            st, j = box.confirm_post("default", p["turn"], p["id"], "y")
            c.check("y-answer-200", st == 200 and j.get("ok") is True, (st, j))
        thread.join(30)
        c.check("y-chat-done", not thread.is_alive(), "chat still running")
        r = out.get("r")
        c.check("y-chat-200", r is not None and r[0] == 200,
                out.get("e") or (r and (r[0], r[2][:200])))
        if r:
            j = jbody(r[2])
            c.check("y-reply", j.get("reply") == "confirm:y:created:写一个文件",
                    j.get("reply"))
            c.check("y-source", j.get("source") == "occ", j.get("source"))
            c.check("y-no-key", FAKE_KEY not in r[2].decode("utf-8", "replace"),
                    "response contains fake key")
        c.check("y-effect-file",
                os.path.exists(os.path.join(box.tmp, "stub-effect-y.txt")),
                box.effect_paths())
        st, j = box.confirm_get()
        c.check("y-pending-cleared", st == 200 and j.get("pending") is None, j)
        recs = [x for x in box.stub_records() if x["kind"] == "chat"]
        c.check("y-stub-record", len(recs) == 1, len(recs))
        if recs:
            c.check("y-prompt", recs[0]["extra"].get("prompt") == "写一个文件",
                    recs[0]["extra"])
            env = recs[0]["env"]
            c.check("y-env-confirm", env.get("OCC_DESKTOP_CONFIRM") == "1", env)
            c.check("y-env-no-ses-allow", env.get("OCC_DESKTOP_SES_ALLOW") is None,
                    env)
            c.check("y-env-no-timeout-ms",
                    env.get("OCC_DESKTOP_CONFIRM_TIMEOUT_MS") is None, env)
        c.check("y-log-no-key", FAKE_KEY not in box.log_text(), "log contains key")


def test_confirm_n(c):
    with Seat(seat="vga", stub_mode="confirm-n") as box:
        thread, out = start_chat(box, "别写")
        p = expect_pending(c, box, "n")
        if p:
            st, j = box.confirm_post("default", p["turn"], p["id"], "n")
            c.check("n-answer-200", st == 200 and j.get("ok") is True, (st, j))
        thread.join(30)
        c.check("n-chat-done", not thread.is_alive(), "chat still running")
        r = out.get("r")
        c.check("n-chat-200", r is not None and r[0] == 200,
                out.get("e") or (r and (r[0], r[2][:200])))
        if r:
            c.check("n-reply",
                    jbody(r[2]).get("reply") == "confirm:n:refused:别写",
                    jbody(r[2]).get("reply"))
        c.check("n-no-effect",
                not os.path.exists(os.path.join(box.tmp, "stub-effect-n.txt")),
                box.effect_paths())
        c.check("n-no-y-effect",
                not os.path.exists(os.path.join(box.tmp, "stub-effect-y.txt")),
                box.effect_paths())
        st, j = box.confirm_get()
        c.check("n-pending-cleared", st == 200 and j.get("pending") is None, j)


def test_confirm_s(c):
    with Seat(seat="vga", stub_mode="confirm-s") as box:
        thread, out = start_chat(box, "本会话都放行")
        p = expect_pending(c, box, "s")
        c.check("s-ses-allow", p is not None and p.get("ses_allow") is True,
                p and p.get("ses_allow"))
        if p:
            st, j = box.confirm_post("default", p["turn"], p["id"], "s")
            c.check("s-answer-200", st == 200 and j.get("ok") is True, (st, j))
        thread.join(30)
        c.check("s-chat-done", not thread.is_alive(), "chat still running")
        r = out.get("r")
        c.check("s-chat-200", r is not None and r[0] == 200,
                out.get("e") or (r and (r[0], r[2][:200])))
        if r:
            c.check("s-reply",
                    jbody(r[2]).get("reply") == "confirm:s:created:本会话都放行",
                    jbody(r[2]).get("reply"))
        c.check("s-effect-file",
                os.path.exists(os.path.join(box.tmp, "stub-effect-s.txt")),
                box.effect_paths())

        # 第二 turn：desktopd 用 OCC_DESKTOP_SES_ALLOW 预载，桩直接放行
        st2, _, body2 = box.chat("再写一次")
        j2 = jbody(body2)
        c.check("s-second-200", st2 == 200, (st2, body2[:200]))
        c.check("s-second-no-confirm",
                j2.get("reply") == "session-allow:再写一次", j2.get("reply"))
        recs = [x for x in box.stub_records() if x["kind"] == "chat"]
        c.check("s-two-chats", len(recs) == 2, len(recs))
        if len(recs) == 2:
            allow = recs[1]["env"].get("OCC_DESKTOP_SES_ALLOW")
            c.check("s-env-allow", allow == "write-outzone", allow)
        st, j = box.confirm_get()
        c.check("s-pending-null", st == 200 and j.get("pending") is None, j)


def test_concurrency_and_errors(c):
    with Seat(seat="vga", stub_mode="confirm-y") as box:
        thread, out = start_chat(box, "慢一点")
        p = expect_pending(c, box, "cc")
        if not p:
            thread.join(5)
            return
        st, _, body = box.chat("并发第二条")
        j = jbody(body)
        c.check("cc-second-409", st == 409, (st, body[:200]))
        c.check("cc-second-human", "繁忙" in (j.get("error") or ""), j.get("error"))

        st, j = box.confirm_post("default", "0" * 16, p["id"], "y")
        c.check("cc-wrong-turn-409", st == 409 and j.get("error") == "no_pending",
                (st, j))
        st, j = box.confirm_post("default", p["turn"], 999999, "y")
        c.check("cc-wrong-id-409", st == 409 and j.get("error") == "no_pending",
                (st, j))
        st, j = box.confirm_post("default", p["turn"], p["id"], "x")
        c.check("cc-bad-answer-400", st == 400, (st, j))
        st, j = box.confirm_get("default", headers={})
        c.check("cc-get-no-token-401", st == 401, (st, j))
        st, j = box.confirm_post("default", p["turn"], p["id"], "y",
                                 headers={})
        c.check("cc-post-no-token-401", st == 401, (st, j))

        st, j = box.confirm_post("default", p["turn"], p["id"], "y")
        c.check("cc-answer-200", st == 200 and j.get("ok") is True, (st, j))
        thread.join(30)
        c.check("cc-chat-done", not thread.is_alive(), "chat still running")
        r = out.get("r")
        c.check("cc-chat-200", r is not None and r[0] == 200,
                out.get("e") or (r and (r[0], r[2][:200])))
        st, j = box.confirm_get()
        c.check("cc-pending-cleared", st == 200 and j.get("pending") is None, j)


def test_s_not_allowed(c):
    with Seat(seat="vga", stub_mode="confirm-w2") as box:
        thread, out = start_chat(box, "W2 不许 s")
        p = expect_pending(c, box, "w2")
        c.check("w2-ses-allow-false", p is not None and p.get("ses_allow") is False,
                p and p.get("ses_allow"))
        if p:
            st, j = box.confirm_post("default", p["turn"], p["id"], "s")
            c.check("w2-s-409", st == 409 and j.get("error") == "s_not_allowed",
                    (st, j))
            st, j = box.confirm_post("default", p["turn"], p["id"], "n")
            c.check("w2-n-200", st == 200 and j.get("ok") is True, (st, j))
        thread.join(30)
        c.check("w2-chat-done", not thread.is_alive(), "chat still running")
        r = out.get("r")
        c.check("w2-chat-200", r is not None and r[0] == 200,
                out.get("e") or (r and (r[0], r[2][:200])))
        c.check("w2-no-s-effect",
                not os.path.exists(os.path.join(box.tmp, "stub-effect-s.txt")),
                box.effect_paths())
        # s 被拒不入表：下一 turn 仍带不出 OCC_DESKTOP_SES_ALLOW
        thread2, out2 = start_chat(box, "下一轮")
        p2 = box.wait_pending("default", timeout=10)
        if p2:
            box.confirm_post("default", p2["turn"], p2["id"], "n")
        thread2.join(30)
        c.check("w2-next-done", not thread2.is_alive(), "chat still running")
        recs = [x for x in box.stub_records() if x["kind"] == "chat"]
        c.check("w2-two-chats", len(recs) == 2, len(recs))
        if len(recs) == 2:
            c.check("w2-s-not-stored",
                    recs[1]["env"].get("OCC_DESKTOP_SES_ALLOW") is None,
                    recs[1]["env"])


def test_timeout_garbage(c):
    with Seat(seat="vga", stub_mode="confirm-timeout") as box:
        st, _, body = box.chat("等到超时", timeout=40)
        j = jbody(body)
        c.check("to-chat-200", st == 200, (st, body[:200]))
        c.check("to-text", j.get("reply") == "confirm-timeout", j.get("reply"))
        st, j = box.confirm_get()
        c.check("to-pending-cleared", st == 200 and j.get("pending") is None, j)

    with Seat(seat="vga", stub_mode="garbage-c") as box:
        st, _, body = box.chat("坏帧", timeout=40)
        j = jbody(body)
        c.check("garbage-502", st == 502, (st, body[:200]))
        c.check("garbage-human", "帧协议" in (j.get("error") or ""), j.get("error"))
        st, j = box.confirm_get()
        c.check("garbage-pending-cleared",
                st == 200 and j.get("pending") is None, j)

    with Seat(seat="vga", stub_mode="half-frame") as box:
        st, _, body = box.chat("半帧", timeout=40)
        j = jbody(body)
        c.check("half-502", st == 502, (st, body[:200]))
        c.check("half-human", "帧协议" in (j.get("error") or ""), j.get("error"))

    with Seat(seat="vga", stub_mode="confirm-exit4") as box:
        st, _, body = box.chat("忙", timeout=40)
        j = jbody(body)
        c.check("cexit4-409", st == 409, (st, body[:200]))
        c.check("cexit4-human", "繁忙" in (j.get("error") or ""), j.get("error"))


def test_events_optin(c):
    """B7-4a：OCC_DESKTOP_EVENTS=1 时 D/G 进入 confirm 轮询响应。

    D(running) 在工具开始即出现；G(rc=0) 收尾后同一 id 合并为 done。
    """
    with Seat(seat="vga", stub_mode="dg-slow",
              extra_env={"OCC_DESKTOP_EVENTS": "1"}) as box:
        thread, out = start_chat(box, "跑个工具")
        running = None
        end = time.time() + 10
        while time.time() < end:
            st, j = box.confirm_get()
            evs = j.get("events") if isinstance(j, dict) else None
            if isinstance(evs, list) and evs and \
                    evs[0].get("state") == "running":
                running = evs[0]
                break
            time.sleep(0.05)
        c.check("ev-running", isinstance(running, dict), running)
        if isinstance(running, dict):
            c.check("ev-running-title",
                    running.get("title") == "read_file",
                    running.get("title"))
            c.check("ev-running-kind", running.get("kind") == "tool",
                    running.get("kind"))
        thread.join(30)
        c.check("ev-chat-done", not thread.is_alive(), "chat still running")
        r = out.get("r")
        c.check("ev-chat-200", r is not None and r[0] == 200,
                out.get("e") or (r and (r[0], r[2][:200])))
        if r:
            c.check("ev-reply",
                    jbody(r[2]).get("reply") == "dg:slow:跑个工具",
                    jbody(r[2]).get("reply"))
        st, j = box.confirm_get()
        evs = j.get("events")
        c.check("ev-done", isinstance(evs, list) and bool(evs) and
                evs[0].get("state") == "done", evs)
        if isinstance(evs, list) and evs:
            c.check("ev-done-note", evs[0].get("note") == "rc=0", evs[0])
            c.check("ev-done-progress",
                    (evs[0].get("current"), evs[0].get("total")) == (1, 1),
                    evs[0])
        c.check("ev-pending-null", j.get("pending") is None,
                j.get("pending"))


def test_events_off(c):
    """未设 OCC_DESKTOP_EVENTS：plain/默认路径零 D/G。

    响应不带 events，子进程 env 也不带开关。occ 侧 plain 门（confirm 未开
    时即使 EVENTS=1 也零发送）另由 tests/test_events.c 的开关单测钉死。
    """
    with Seat(seat="vga", stub_mode="dg-ok") as box:
        st, _, body = box.chat("默认零事件")
        j = jbody(body)
        c.check("ev-off-200", st == 200, (st, body[:200]))
        c.check("ev-off-reply", j.get("reply") == "dg:echo:默认零事件",
                j.get("reply"))
        st, j = box.confirm_get()
        c.check("ev-off-no-events", "events" not in j, sorted(j))
        recs = [x for x in box.stub_records() if x["kind"] == "chat"]
        c.check("ev-off-env-unset",
                bool(recs) and
                recs[0]["env"].get("OCC_DESKTOP_EVENTS") is None,
                recs[0]["env"] if recs else None)


def _func_body(src, name):
    """粗取 function <name>( … ) { … } 的文本（配平到行首前的大括号）。"""
    start = src.find("function " + name)
    if start < 0:
        return ""
    brace = src.find("{", start)
    if brace < 0:
        return ""
    depth = 0
    for i in range(brace, len(src)):
        if src[i] == "{":
            depth += 1
        elif src[i] == "}":
            depth -= 1
            if depth == 0:
                return src[start:i + 1]
    return src[start:]


def test_ui_source(c):
    app_path = os.path.join(WEB, "static", "app.js")
    index_path = os.path.join(WEB, "static", "index.html")
    with open(app_path, "r", encoding="utf-8") as fh:
        app = fh.read()
    with open(index_path, "r", encoding="utf-8") as fh:
        html = fh.read()

    c.check("ui-src-occ-label", '"OCC 大脑"' in app and
            'src === "occ"' in app, "srcLabel occ")
    c.check("ui-src-badge-connected", "AI:OCC 已接入" in app)
    c.check("ui-src-badge-online", "AI:OCC 在线" in app)
    c.check("ui-src-send-poll", "/api/chat/confirm?session=" in app)
    c.check("ui-src-poll-ms", "400" in app)
    c.check("ui-src-btn-allow", "允许" in app)
    c.check("ui-src-btn-deny", "拒绝" in app)
    c.check("ui-src-btn-session", "本会话同类放行" in app)
    card = _func_body(app, "renderConfirmCard")
    c.check("ui-src-card-fn", bool(card), "renderConfirmCard missing")
    if card:
        c.check("ui-src-card-textcontent", "textContent" in card)
        c.check("ui-src-card-no-innerhtml", "innerHTML" not in card, card[:160])
        c.check("ui-src-card-handled", "已处理" in card or "已处理" in app)
    c.check("ui-src-model-post", "/api/model/config" in app)
    c.check("ui-src-model-key-clear", 'model-key").value = ""' in app)
    c.check("ui-src-no-console-log", "console.log" not in app)
    c.check("ui-src-no-key-storage",
            not re.search(r'localStorage\.setItem\([^)]*api_key', app))

    # B7-4a：工具进度一行（D/G，opt-in；一行文本，无大面板）
    c.check("ui-html-tool-progress", 'id="tool-progress"' in html)
    prog = _func_body(app, "renderToolProgress")
    c.check("ui-src-tool-progress-fn", bool(prog),
            "renderToolProgress missing")
    if prog:
        c.check("ui-src-tool-progress-textcontent", "textContent" in prog)
        c.check("ui-src-tool-progress-no-innerhtml", "innerHTML" not in prog,
                prog[:160])
    c.check("ui-src-tool-states", "完成" in app and "失败" in app)
    c.check("ui-src-tool-events-poll", "renderToolProgress(j && j.events)" in app)

    c.check("ui-html-model-section", "AI 模型（OCC）" in html)
    c.check("ui-html-model-protocol", 'id="model-protocol"' in html)
    c.check("ui-html-model-name", 'id="model-name"' in html)
    c.check("ui-html-model-url", 'id="model-url"' in html)
    c.check("ui-html-model-key-password",
            re.search(r'id="model-key"[^>]*type="password"|type="password"[^>]*id="model-key"',
                      html) is not None, "model-key not password")
    c.check("ui-html-model-save", 'id="model-save"' in html)
    c.check("ui-html-model-status", 'id="model-status"' in html)


def main():
    ensure_built()
    c = Case("test_confirm")
    test_ui_source(c)
    test_confirm_y(c)
    test_confirm_n(c)
    test_confirm_s(c)
    test_concurrency_and_errors(c)
    test_s_not_allowed(c)
    test_timeout_garbage(c)
    test_events_optin(c)
    test_events_off(c)
    return c.done()


if __name__ == "__main__":
    sys.exit(main())
