#!/bin/bash
# SPDX-License-Identifier: GPL-2.0
#
# desktop_drill.sh - B5 §4.3（W1）桌面统一后端端到端演练（本地 mock LLM，仅测试）
#
# 覆盖：
#  1) --desktop-session-new：相对路径 rc2；绝对路径自动建库、新建 ~/.occ
#     0700、输出 ses_<32hex> TAB dev:ino、会话真在库里
#  2) --desktop-chat 有工具面：模型发 read → 工具真执行、结果回灌、最终
#     回复非空；审计 $HOME/.aikernel/audit.log 恰一行 danger=R
#     confirm=read-tool result=OK
#  3) 桌面入口只开只读面：write（域内 W1）一律 DENY readonly-entry，目标文件
#     不落盘、审计有 DENY 行；privileged 档同样被拒（门先于 W2/tier）；无
#     --allow-w2。W2 的 tier-deny/unattended 两态由 test_desktop 面4/5 覆盖
#  4) pending（occ unstuck 后的真实形态）→ --desktop-chat 返回 4，
#     stderr 含 pending
#
# 需要先 make（./occ 与 tests/test_desktop）。HOME 全隔离到临时树，
# 不触网、不碰用户资产。
set -u
cd "$(dirname "$0")/.." || exit 1          # 测试树 occ 域目录（tests/ai-runtime/occ）

OCC=../../../user/ai-runtime/occ/occ
T=$(mktemp -d /tmp/occ_desktop.XXXXXX)
PORT=$(( 20000 + RANDOM % 20000 ))
MOCK_PID=
FAIL=0
CHECKS=0

say() { printf '%s\n' "$*"; }
ok()  { CHECKS=$((CHECKS+1)); say "ok $*"; }
bad() { CHECKS=$((CHECKS+1)); say "FAIL $*"; FAIL=$((FAIL+1)); }

cleanup() {
    [ -n "$MOCK_PID" ] && kill "$MOCK_PID" 2>/dev/null
    rm -rf "$T"
}
trap cleanup EXIT

if [ ! -x "$OCC" ] || [ ! -x tests/test_desktop ]; then
    echo "desktop_drill: 需要先 make（缺 $OCC 或 tests/test_desktop）"
    exit 1
fi

# ---- 隔离环境 -----------------------------------------------------------------
export HOME="$T/home"
mkdir -p "$HOME/.aikernel" "$HOME/seats" "$T/req"
unset OCC_DB OCC_MODEL_TOML OCC_PROVIDER_TOML OCC_SESSIONS_DIR OCC_SNAPROOT
unset OCC_TRACE_DIR OCC_READ_TOOLS OCC_RECALL_TOOL OCC_NETCFG_TOOLS
unset OCC_ORCH_TOOLS OCC_KERNEL_TOOLS OCC_MODEL_TOOLS AIKERNEL_POLICY
unset OCC_AC OCC_SME OCC_SANDBOX_BIN
unset OCC_DESKTOP_CONFIRM OCC_DESKTOP_CONFIRM_TIMEOUT_MS OCC_DESKTOP_SES_ALLOW
: > "$T/ctrl"

cat > "$HOME/.aikernel/model.toml" <<EOF
[models.cloud]
provider_type = "openai_compatible"
model_name = "mock-desktop"
base_url = "http://127.0.0.1:$PORT/v1"
api_key = "mock-key-not-real"
EOF

cat > "$T/restricted.conf" <<EOF
[default]
mode = restricted
EOF

cat > "$T/privileged.conf" <<EOF
[user:$(id -un)]
mode = privileged
[default]
mode = restricted
EOF

python3 tests/mock_desktop_llm.py "$PORT" "$T/req" "$T/ctrl" &
MOCK_PID=$!
READY=0
for _ in $(seq 1 50); do
    if (exec 3<>/dev/tcp/127.0.0.1/"$PORT") 2>/dev/null; then
        exec 3<&- 3>&-
        READY=1
        break
    fi
    sleep 0.1
done
[ "$READY" -eq 1 ] && ok "mock-llm-up" || bad "mock-llm-up"

set_ctrl() { printf '%s' "$1" > "$T/ctrl"; }

# stdout 帧（opcode + 2 字节大端长度 + 载荷）→ 拼接 T 文本
frames_text() {
    python3 - "$1" <<'PY'
import sys
data = open(sys.argv[1], 'rb').read()
out = []
i = 0
while i + 3 <= len(data):
    op = data[i]
    n = (data[i + 1] << 8) | data[i + 2]
    i += 3
    if i + n > len(data):
        sys.stderr.write('bad frame length\n')
        sys.exit(2)
    if op == ord('T'):
        out.append(data[i:i + n].decode('utf-8', 'replace'))
    i += n
sys.stdout.write(''.join(out))
PY
}

audit_count() { grep -c -- "$1" "$HOME/.aikernel/audit.log" 2>/dev/null || true; }
audit_has()   { grep -q -- "$1" "$HOME/.aikernel/audit.log" 2>/dev/null; }

# ---- 1) --desktop-session-new --------------------------------------------------
DB="$HOME/.occ/sessions.db"
OUT=$("$OCC" --desktop-session-new "$DB" </dev/null 2>"$T/e_new")
RC=$?
[ "$RC" -eq 0 ] && ok "new-rc0" || bad "new-rc=$RC"
if printf '%s\n' "$OUT" | awk -F'\t' 'NF == 2 && length($1) == 36 &&
        $1 ~ /^ses_[0-9a-f]+$/ && $2 ~ /^[0-9a-f]+:[0-9a-f]+$/ { ok = 1 }
        END { exit ok ? 0 : 1 }'; then
    ok "new-format"
else
    bad "new-format: $OUT"
fi
SID=${OUT%%$'\t'*}
ID=${OUT#*$'\t'}
[ -f "$DB" ] && ok "new-db-created" || bad "new-db-missing"
[ "$(stat -c %a "$HOME/.occ" 2>/dev/null)" = 700 ] && ok "new-occ-dir-0700" \
    || bad "new-occ-dir-mode=$(stat -c %a "$HOME/.occ" 2>/dev/null)"
EXPECT_ID=$(python3 -c 'import os,sys; s=os.stat(sys.argv[1]); print("%x:%x" % (s.st_dev, s.st_ino))' "$DB")
[ "$ID" = "$EXPECT_ID" ] && ok "new-identity-dev-ino" \
    || bad "new-identity: got=$ID want=$EXPECT_ID"
python3 - "$DB" "$SID" <<'PY' && ok "new-session-in-db" || bad "new-session-in-db"
import sqlite3, sys
db = sqlite3.connect(sys.argv[1])
r = db.execute("SELECT id FROM occ_session WHERE id=?", (sys.argv[2],)).fetchone()
sys.exit(0 if r else 1)
PY
"$OCC" --desktop-session-new relative.db </dev/null >/dev/null 2>&1
[ $? -eq 2 ] && ok "new-relative-path-rc2" || bad "new-relative-path-rc"

# ---- 2) --desktop-chat：R 工具真执行 + 审计一行 --------------------------------
echo "hello-read-body" > "$T/data.txt"
set_ctrl "{\"mode\":\"read\",\"path\":\"$T/data.txt\"}"
rm -f "$HOME/.aikernel/audit.log"
printf '读一下文件\n' > "$T/prompt"
"$OCC" --desktop-chat "$DB" "$SID" "$ID" < "$T/prompt" > "$T/f1.bin" 2>"$T/e1"
RC=$?
TEXT1=$(frames_text "$T/f1.bin")
[ "$RC" -eq 0 ] && ok "chat-read-rc0" || bad "chat-read-rc=$RC ($(cat "$T/e1"))"
[ -n "$TEXT1" ] && ok "chat-read-reply-nonempty" || bad "chat-read-reply-empty"
case "$TEXT1" in
    *hello-read-body*) ok "chat-read-tool-result-fed-back" ;;
    *) bad "chat-read-tool-result-missing: $TEXT1" ;;
esac
[ "$(audit_count 'danger=R')" = 1 ] && ok "chat-read-audit-one-danger-R" \
    || bad "chat-read-audit-danger-R-count=$(audit_count 'danger=R')"
audit_has 'tool=read .*result=OK .*danger=R .*confirm=read-tool' \
    && ok "chat-read-audit-fields" || bad "chat-read-audit-fields"

# ---- 3) 桌面入口只开只读面：write 一律 DENY readonly-entry ----------------------
# 域内目标（occ_w2_classify=W1）与 privileged 档都必须被 read_only 先拒——
# 这条门不依赖 W2 确认面/tier（写面确认通道是 B5 后半）。W2 的
# tier-deny/CONFIRM=unattended 两态由 test_desktop 面4/5（read_only=0 的
# 控制台/-p 口径）覆盖。
PROBE="$HOME/B5DESK-write-probe.txt"
set_ctrl "{\"mode\":\"write\",\"path\":\"$PROBE\",\"content\":\"NO-WRITE\"}"
rm -f "$PROBE" "$HOME/.aikernel/audit.log"
printf '写文件\n' > "$T/prompt"
AIKERNEL_POLICY="$T/restricted.conf" \
    "$OCC" --desktop-chat "$DB" "$SID" "$ID" < "$T/prompt" \
    > "$T/f2.bin" 2>"$T/e2"
RC=$?
TEXT2=$(frames_text "$T/f2.bin")
[ "$RC" -eq 0 ] && ok "B5DESK write=deny rc0" \
    || bad "B5DESK write=deny rc=$RC ($(cat "$T/e2"))"
case "$TEXT2" in
    *只开只读面*) ok "B5DESK write=deny readonly-entry" ;;
    *) bad "B5DESK write=deny text: $TEXT2" ;;
esac
[ ! -e "$PROBE" ] && ok "B5DESK write=deny no-file" \
    || bad "B5DESK write=deny file-written"
audit_has 'tool=write .*result=DENY .*confirm=readonly-entry' \
    && ok "B5DESK write=deny audit" || bad "B5DESK write=deny audit"

rm -f "$HOME/.aikernel/audit.log"
AIKERNEL_POLICY="$T/privileged.conf" \
    "$OCC" --desktop-chat "$DB" "$SID" "$ID" < "$T/prompt" \
    > "$T/f3.bin" 2>"$T/e3"
RC=$?
TEXT3=$(frames_text "$T/f3.bin")
[ "$RC" -eq 0 ] && ok "B5DESK write=deny privileged-rc0" \
    || bad "B5DESK write=deny privileged-rc=$RC ($(cat "$T/e3"))"
case "$TEXT3" in
    *只开只读面*) ok "B5DESK write=deny privileged-still-denied" ;;
    *) bad "B5DESK write=deny privileged-text: $TEXT3" ;;
esac
[ ! -e "$PROBE" ] && ok "B5DESK write=deny privileged-no-file" \
    || bad "B5DESK write=deny privileged-file-written"
audit_has 'tool=write .*result=DENY .*confirm=readonly-entry' \
    && ok "B5DESK write=deny privileged-audit" \
    || bad "B5DESK write=deny privileged-audit"

# ---- 5) B5 后半：confirm 模式 P/A/C 帧（y 放行 / n 拒绝） ----------------------
# 帧协议只在真 occ 子进程里存在：内联 python 驱动发 P → 收 C → 回 A。
confirm_turn() { # <prompt> <answer> <cfile>
    python3 -I - "$OCC" "$DB" "$SID" "$ID" "$1" "$2" "$3" <<'PY'
import subprocess, sys
occ, db, sid, ident, prompt, answer, cfile = sys.argv[1:8]
p = subprocess.Popen([occ, "--desktop-chat", db, sid, ident],
                     stdin=subprocess.PIPE, stdout=subprocess.PIPE)
data = prompt.encode("utf-8")
p.stdin.write(b"P" + len(data).to_bytes(2, "big") + data)
p.stdin.flush()
buf = b""
cframes = []
text = []


def next_frame():
    global buf
    while len(buf) < 3:
        ch = p.stdout.read(3 - len(buf))
        if not ch:
            return None
        buf += ch
    n = (buf[1] << 8) | buf[2]
    while len(buf) < 3 + n:
        ch = p.stdout.read(3 + n - len(buf))
        if not ch:
            return None
        buf += ch
    op = buf[0:1]
    payload = buf[3:3 + n]
    buf = buf[3 + n:]
    return op, payload


while True:
    fr = next_frame()
    if fr is None:
        break
    op, payload = fr
    if op == b"C":
        cframes.append(payload)
        cid = payload.split(b"\t")[0].decode("ascii")
        reply = (cid + " " + answer).encode("ascii")
        p.stdin.write(b"A" + len(reply).to_bytes(2, "big") + reply)
        p.stdin.flush()
    elif op == b"T":
        text.append(payload)
p.stdin.close()
rc = p.wait()
with open(cfile, "wb") as f:
    f.write(b"\n".join(cframes))
sys.stdout.write(b"".join(text).decode("utf-8", "replace"))
sys.exit(rc)
PY
}

# C 帧恰一条、7 段 TAB、关键字段相符（id=1/write/W1/ses_allow=1/key=write）
confirm_cfields() {
    python3 -I - "$1" <<'PY'
import sys
rows = open(sys.argv[1], "rb").read().splitlines()
if len(rows) != 1:
    sys.exit(1)
f = rows[0].split(b"\t")
if len(f) != 7 or f[0] != b"1" or f[1] != b"write" or f[2] != b"W1" \
        or f[3] != b"1" or f[4] != b"write" or not f[6].startswith(b"path="):
    sys.exit(1)
PY
}

PROBE_Y="$HOME/B5DESK-confirm-y.txt"
set_ctrl "{\"mode\":\"write\",\"path\":\"$PROBE_Y\",\"content\":\"CONFIRMED\"}"
rm -f "$PROBE_Y" "$HOME/.aikernel/audit.log"
TEXTY=$(AIKERNEL_POLICY="$T/restricted.conf" OCC_DESKTOP_CONFIRM=1 \
    confirm_turn '写文件' 'y' "$T/c1.txt" 2>"$T/e5")
RC=$?
[ "$RC" -eq 0 ] && ok "confirm-y rc0" || bad "confirm-y rc=$RC ($(cat "$T/e5"))"
[ -f "$PROBE_Y" ] && ok "confirm-y file" || bad "confirm-y no-file"
[ "$(cat "$PROBE_Y" 2>/dev/null)" = CONFIRMED ] && ok "confirm-y content" \
    || bad "confirm-y content=$(cat "$PROBE_Y" 2>/dev/null)"
confirm_cfields "$T/c1.txt" && ok "confirm-y cframe" \
    || bad "confirm-y cframe: $(cat "$T/c1.txt" 2>/dev/null)"
case "$TEXTY" in
    *DESKTOP-TOOL-RESULT*) ok "confirm-y tool-result-fed-back" ;;
    *) bad "confirm-y tool-result-missing: $TEXTY" ;;
esac
[ "$(audit_count 'tool=write .*result=CONFIRM=yes .*confirm=desktop')" = 1 ] \
    && ok "confirm-y audit" \
    || bad "confirm-y audit: $(cat "$HOME/.aikernel/audit.log" 2>/dev/null)"

PROBE_N="$HOME/B5DESK-confirm-n.txt"
set_ctrl "{\"mode\":\"write\",\"path\":\"$PROBE_N\",\"content\":\"NO-WRITE\"}"
rm -f "$PROBE_N" "$HOME/.aikernel/audit.log"
TEXTN=$(AIKERNEL_POLICY="$T/restricted.conf" OCC_DESKTOP_CONFIRM=1 \
    confirm_turn '写文件' 'n' "$T/c2.txt" 2>"$T/e6")
RC=$?
[ "$RC" -eq 0 ] && ok "confirm-n rc0" || bad "confirm-n rc=$RC ($(cat "$T/e6"))"
[ ! -e "$PROBE_N" ] && ok "confirm-n no-file" || bad "confirm-n file-written"
confirm_cfields "$T/c2.txt" && ok "confirm-n cframe" \
    || bad "confirm-n cframe: $(cat "$T/c2.txt" 2>/dev/null)"
case "$TEXTN" in
    *DESKTOP-TOOL-DENIED*) ok "confirm-n denial-fed-back" ;;
    *) bad "confirm-n denial-missing: $TEXTN" ;;
esac
[ "$(audit_count 'tool=write .*result=CONFIRM=no .*confirm=desktop-refused')" = 1 ] \
    && ok "confirm-n audit" \
    || bad "confirm-n audit: $(cat "$HOME/.aikernel/audit.log" 2>/dev/null)"

# ---- 4) pending 会话 → BUSY(4) + stderr 含 pending -----------------------------
DB2="$HOME/.occ/sessions-pending.db"
OUT2=$(tests/test_desktop --make-pending "$DB2")
SID2=${OUT2%%$'\t'*}
ID2=${OUT2#*$'\t'}
set_ctrl '{"mode":"plain"}'
printf '继续\n' > "$T/prompt"
"$OCC" --desktop-chat "$DB2" "$SID2" "$ID2" < "$T/prompt" \
    > "$T/f4.bin" 2>"$T/e4"
RC=$?
[ "$RC" -eq 4 ] && ok "chat-pending-rc4" || bad "chat-pending-rc=$RC"
grep -qi 'pending' "$T/e4" && ok "chat-pending-stderr" \
    || bad "chat-pending-stderr: $(cat "$T/e4")"

# ---- 汇总 ----------------------------------------------------------------------
if [ "$FAIL" -eq 0 ]; then
    say "desktop_drill: $CHECKS checks ALL GREEN"
    exit 0
fi
say "desktop_drill: $CHECKS checks, $FAIL FAIL"
exit 1
