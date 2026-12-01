#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-2.0
"""test_occ_contract.py - 桌面聊天 → occ 子进程契约（stub occ，真 desktopd）.

断言：
  ① 首条消息：spawn `occ --desktop-session-new <db>`，把 `ses_<32hex>` 落进
     chats/<sid>.json 的 occ_sid，随后 spawn `--desktop-chat <db> <sid> <dev:ino>`；
  ② 后续消息复用同一 sid（session-new 只发生一次）；
  ③ T/R 帧拼接正确（中间 R 重置）；
  ④ 超长 prompt（>4096 字节）→ 400 诚实错误且不 spawn chat；
  ⑤ 退出码 3→503、4→409、超时→504，均为人话且不回退 demo；
  ⑥ 子进程 argv/env 与契约一致（三个读工具开关=1、无 --allow-w2、
     不置 OCC_ORCH_TOOLS）。

隔离：HOME/ROOT/端口/stub 全在临时目录，不碰真实 ~/.occ。
运行：python3 tests/desktop/web-demo/test_occ_contract.py
"""
import os
import sys
import time

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))

from _seatbox import Case, Seat, ensure_built, jbody, valid_occ_sid


def test_main_flow(c):
    with Seat(seat="vga", extra_env={"OCC_ORCH_TOOLS": "1"}) as box:
        st, hdr, body = box.chat("你好")
        j = jbody(body)
        c.check("chat-200", st == 200, (st, body[:200]))
        c.check("chat-reply", j.get("reply") == "echo:你好", j.get("reply"))
        c.check("chat-source-occ", j.get("source") == "occ", j.get("source"))
        c.check("chat-session", j.get("session") == "default", j.get("session"))
        c.check("chat-actions-array", isinstance(j.get("actions"), list),
                j.get("actions"))
        c.check("chat-took-ms", isinstance(j.get("took_ms"), int), j.get("took_ms"))

        chat = box.chats("default")
        c.check("chat-json-object", isinstance(chat, dict), type(chat).__name__)
        sid = chat.get("occ_sid") if isinstance(chat, dict) else None
        c.check("occ-sid-present", valid_occ_sid(sid), sid)
        msgs = chat.get("messages") if isinstance(chat, dict) else []
        c.check("chat-msgs-2", isinstance(msgs, list) and len(msgs) == 2,
                len(msgs) if isinstance(msgs, list) else msgs)
        if isinstance(msgs, list) and len(msgs) == 2:
            c.check("chat-msg-user", msgs[0].get("role") == "user" and
                    msgs[0].get("content") == "你好", msgs[0])
            c.check("chat-msg-assistant", msgs[1].get("role") == "assistant" and
                    msgs[1].get("content") == "echo:你好", msgs[1])

        # 第二条：复用同一 OCC 会话
        st2, _, body2 = box.chat("再问一句")
        j2 = jbody(body2)
        c.check("chat2-200", st2 == 200, (st2, body2[:200]))
        chat2 = box.chats("default")
        c.check("chat2-same-sid", chat2.get("occ_sid") == sid, chat2.get("occ_sid"))
        c.check("chat2-msgs-4", len(chat2.get("messages", [])) == 4)

        recs = box.stub_records()
        news = [r for r in recs if r["kind"] == "session-new"]
        chats = [r for r in recs if r["kind"] == "chat"]
        c.check("session-new-once", len(news) == 1, len(news))
        c.check("chat-twice", len(chats) == 2, len(chats))
        if news:
            c.check("session-new-argv",
                    news[0]["argv"] == ["--desktop-session-new", box.db_path()],
                    news[0]["argv"])
        if chats:
            first = chats[0]
            c.check("chat-argv",
                    first["argv"] == ["--desktop-chat", box.db_path(), sid,
                                      box.identity()], first["argv"])
            c.check("chat-no-allow-w2",
                    all("--allow-w2" not in a for a in first["argv"]),
                    first["argv"])
            env = first["env"]
            c.check("env-read-tools", env.get("OCC_READ_TOOLS") == "1", env)
            c.check("env-recall-tool", env.get("OCC_RECALL_TOOL") == "1", env)
            c.check("env-netcfg-tools", env.get("OCC_NETCFG_TOOLS") == "1", env)
            c.check("env-no-orch", env.get("OCC_ORCH_TOOLS") is None, env)
            c.check("env-seat", env.get("AIK_DESKTOP_SEAT") == "vga", env)
            c.check("chat-prompt", first["extra"].get("prompt") == "你好",
                    first["extra"])
            c.check("chat-ident", first["extra"].get("ident") == box.identity(),
                    first["extra"].get("ident"))
        if len(chats) == 2:
            c.check("chat2-same-sid-argv", chats[1]["argv"][2] == sid,
                    chats[1]["argv"])


def test_limits(c):
    with Seat(seat="vga") as box:
        before = len([r for r in box.stub_records() if r["kind"] == "chat"])
        long_msg = "长" * 1700  # 5100 字节 UTF-8，仍在 2000 码点内
        st, _, body = box.chat(long_msg)
        j = jbody(body)
        c.check("long-400", st == 400, (st, body[:200]))
        c.check("long-error-text", "4096" in (j.get("error") or ""), j.get("error"))
        after = len([r for r in box.stub_records() if r["kind"] == "chat"])
        c.check("long-no-chat-spawn", after == before, (before, after))
        c.check("long-no-session-file",
                not os.path.exists(os.path.join(box.root, "chats", "default.json")),
                "chat json 不应被创建")


def test_exit_codes(c):
    with Seat(seat="vga", stub_mode="exit3") as box:
        st, _, body = box.chat("hi")
        j = jbody(body)
        c.check("exit3-503", st == 503, (st, body[:200]))
        c.check("exit3-human", "未配置模型" in (j.get("error") or ""),
                j.get("error"))

    with Seat(seat="vga", stub_mode="exit4") as box:
        st, _, body = box.chat("hi")
        j = jbody(body)
        c.check("exit4-409", st == 409, (st, body[:200]))
        c.check("exit4-human", "繁忙" in (j.get("error") or ""), j.get("error"))

    with Seat(seat="vga", stub_mode="exit1") as box:
        st, _, body = box.chat("hi")
        j = jbody(body)
        c.check("exit1-502", st == 502, (st, body[:200]))
        c.check("exit1-stderr", "boom" in (j.get("error") or ""), j.get("error"))

    with Seat(seat="vga", stub_mode="bad-session") as box:
        st, _, body = box.chat("hi")
        j = jbody(body)
        c.check("bad-session-502", st == 502, (st, body[:200]))
        c.check("bad-session-human", "格式不对" in (j.get("error") or ""),
                j.get("error"))
        c.check("bad-session-no-chat",
                not [r for r in box.stub_records() if r["kind"] == "chat"])

    with Seat(seat="vga", stub_mode="fail-session-new") as box:
        st, _, body = box.chat("hi")
        j = jbody(body)
        c.check("fail-session-502", st == 502, (st, body[:200]))
        c.check("fail-session-human",
                "read-only" in (j.get("error") or ""), j.get("error"))
        c.check("fail-session-no-chat",
                not [r for r in box.stub_records() if r["kind"] == "chat"])

    with Seat(seat="vga", stub_mode="garbage") as box:
        st, _, body = box.chat("hi")
        j = jbody(body)
        c.check("garbage-502", st == 502, (st, body[:200]))
        c.check("garbage-human", "帧协议" in (j.get("error") or ""), j.get("error"))

    with Seat(seat="vga", stub_mode="slow",
              extra_env={"AIK_DESKTOP_CHAT_TIMEOUT": "1"}) as box:
        t0 = time.time()
        st, _, body = box.chat("hi")
        took = time.time() - t0
        j = jbody(body)
        c.check("timeout-504", st == 504, (st, body[:200]))
        c.check("timeout-human", "超时" in (j.get("error") or ""), j.get("error"))
        c.check("timeout-fast", took < 15, took)


def test_bad_occ_binary(c):
    with Seat(seat="vga", use_stub=False) as box:
        # 缺省 /usr/local/bin/occ 在这台打版机上不存在 → 503 诚实错误
        if os.access("/usr/local/bin/occ", os.X_OK):
            c.check("occ-binary-skip", True)
            return
        st, _, body = box.chat("hi")
        j = jbody(body)
        c.check("no-occ-503", st == 503, (st, body[:200]))
        c.check("no-occ-human", "occ" in (j.get("error") or ""), j.get("error"))
        c.check("no-occ-no-demo", j.get("reply") is None, j.get("reply"))


def test_dg_frames(c):
    """B7-4a：D/G 工具进度帧接收契约。

    好帧：D(running) + G(rc=0) 按 id 合并 → GET /api/chat/confirm 的
    events 为 5 段字段（id/state/kind/title/detail + current/total/unit/
    note），长度与字段上限内。坏帧（段数/state/unit/标题超长/非 UTF-8/
    控制字符/孤儿 G/超帧长）一律按现有协议错 502，不静默。
    """
    with Seat(seat="vga", stub_mode="dg-ok",
              extra_env={"OCC_DESKTOP_EVENTS": "1"}) as box:
        st, _, body = box.chat("看看工具")
        j = jbody(body)
        c.check("dg-chat-200", st == 200, (st, body[:200]))
        c.check("dg-reply", j.get("reply") == "dg:echo:看看工具",
                j.get("reply"))
        st, j = box.confirm_get()
        evs = j.get("events")
        c.check("dg-events-list", isinstance(evs, list) and len(evs) == 1,
                evs)
        if isinstance(evs, list) and evs:
            e = evs[0]
            c.check("dg-id", e.get("id") == 1, e.get("id"))
            c.check("dg-state", e.get("state") == "done", e.get("state"))
            c.check("dg-kind", e.get("kind") == "tool", e.get("kind"))
            c.check("dg-title", e.get("title") == "read_file",
                    e.get("title"))
            c.check("dg-detail", e.get("detail") == "", e.get("detail"))
            c.check("dg-progress",
                    (e.get("current"), e.get("total"), e.get("unit")) ==
                    (1, 1, "items"), e)
            c.check("dg-note", e.get("note") == "rc=0", e.get("note"))
            c.check("dg-no-key-field",
                    "key" not in e and "args" not in e, sorted(e))
        recs = [r for r in box.stub_records() if r["kind"] == "chat"]
        c.check("dg-env-passed",
                bool(recs) and
                recs[0]["env"].get("OCC_DESKTOP_EVENTS") == "1",
                recs[0]["env"] if recs else None)

    # 失败工具：G note=rc=1 → failed
    with Seat(seat="vga", stub_mode="dg-fail",
              extra_env={"OCC_DESKTOP_EVENTS": "1"}) as box:
        st, _, body = box.chat("写")
        c.check("dg-fail-200", st == 200, (st, body[:200]))
        st, j = box.confirm_get()
        evs = j.get("events")
        c.check("dg-fail-state",
                isinstance(evs, list) and evs and
                evs[0].get("state") == "failed",
                evs)
        if isinstance(evs, list) and evs:
            c.check("dg-fail-note", evs[0].get("note") == "rc=1", evs[0])

    # 未 opt-in：零 D/G（桩只回文本，响应无 events 字段）
    with Seat(seat="vga", stub_mode="dg-ok") as box:
        st, _, body = box.chat("不带开关")
        j = jbody(body)
        c.check("dg-off-200", st == 200, (st, body[:200]))
        c.check("dg-off-reply", j.get("reply") == "dg:echo:不带开关",
                j.get("reply"))
        st, j = box.confirm_get()
        c.check("dg-off-no-events", "events" not in j, sorted(j))
        recs = [r for r in box.stub_records() if r["kind"] == "chat"]
        c.check("dg-off-env-unset",
                bool(recs) and
                recs[0]["env"].get("OCC_DESKTOP_EVENTS") is None,
                recs[0]["env"] if recs else None)

    # 坏帧：段数/state/unit/超长/非 UTF-8/控制字符/孤儿 G/超帧长 → 502
    for kind in ("bad-fields", "bad-state", "bad-title", "bad-utf8",
                 "tab-title", "ctrl-title", "bad-unit", "orphan-g",
                 "long-note", "over-frame"):
        with Seat(seat="vga", stub_mode="dg-" + kind,
                  extra_env={"OCC_DESKTOP_EVENTS": "1"}) as box:
            st, _, body = box.chat("坏帧")
            j = jbody(body)
            c.check("dg-" + kind + "-502", st == 502, (st, body[:200]))
            c.check("dg-" + kind + "-human",
                    "帧协议" in (j.get("error") or ""), j.get("error"))


def main():
    ensure_built()
    c = Case("test_occ_contract")
    test_main_flow(c)
    test_limits(c)
    test_exit_codes(c)
    test_bad_occ_binary(c)
    test_dg_frames(c)
    return c.done()


if __name__ == "__main__":
    sys.exit(main())
