#!/bin/sh
# test_lang.sh - P0 aikctl lang get|set 测试（桌面+文字端共用开关）。
#
# 隔离：UI_LANG_CONF / UI_LANG_USER_CONF 指向临时文件（不碰
# /etc/aikernel 与真实 ~/.aikernel）；HOME 指临时根（顺带验用户文件
# 缺省路径推导）。无需 root（lang set 的 root 门槛经 UI_LANG_CONF
# 测试接缝放行——与 C 侧 ui_lang.c 同名接缝；非 root 拒绝路径直接测）。
#
# 断言面：get 四行面（系统默认/用户文件/生效语言/OCC_LANG）× 优先级
# 全序（env>用户>系统>zh、非法 env 落下一级）→ set 写面（内容/0644/
# 无临时残留）→ 非法值拒绝 → 非 root 无接缝拒绝 → 注释/未知键容忍 →
# HOME 缺省路径推导。
set -u
cd "$(dirname "$0")/../../../../user/services/aikctl" || exit 2          # → user/services/aikctl
AIKCTL="python3 ./aikctl"

T=$(mktemp -d /tmp/p0-lang.XXXXXX)
SYS="$T/sys-lang.conf"
USER="$T/user-lang.conf"
export UI_LANG_CONF="$SYS"
export UI_LANG_USER_CONF="$USER"
export HOME="$T/home"
unset OCC_LANG

pass=0
fail=0
has() { printf '%s' "$1" | grep -qF -- "$2"; }
ck() {
    if eval "$2"; then
        pass=$((pass+1)); echo "  PASS $1"
    else
        fail=$((fail+1)); echo "  FAIL $1"
    fi
}
cleanup() { rm -rf "$T"; }
trap cleanup EXIT INT TERM

echo "== 1. 缺省：无文件 =="
out=$($AIKCTL lang get 2>&1); rc=$?
ck "get rc=0" "[ '$rc' = 0 ]"
ck "系统默认=zh（缺省）" "has '$out' '系统默认：zh'"
ck "用户文件 未设置" "has '$out' '用户文件（$USER）：未设置'"
ck "生效语言 zh（缺省）" "has '$out' '生效语言：zh（来源：缺省（出厂 zh））'"
ck "OCC_LANG 未设置" "has '$out' 'OCC_LANG：未设置'"

echo "== 2. 系统文件 en → 生效 en（来源：系统文件） =="
printf '# 注释\n\nlang = en\n' > "$SYS"
out=$($AIKCTL lang get 2>&1)
ck "系统默认 en" "has '$out' '系统默认（$SYS）：en'"
ck "生效 en 来源系统文件" "has '$out' '生效语言：en（来源：系统文件）'"

echo "== 3. 用户文件 zh 压过系统文件 =="
printf 'lang = zh\n' > "$USER"
out=$($AIKCTL lang get 2>&1)
ck "生效 zh 来源用户文件" "has '$out' '生效语言：zh（来源：用户文件）'"

echo "== 4. OCC_LANG=en 压过用户文件 =="
out=$(env OCC_LANG=en $AIKCTL lang get 2>&1)
ck "生效 en 来源 env" "has '$out' '生效语言：en（来源：环境变量 OCC_LANG）'"
ck "OCC_LANG 行标合法" "has '$out' 'OCC_LANG：en（合法值，最高优先级）'"

echo "== 5. OCC_LANG 非法 → 落下一级 =="
out=$(env OCC_LANG=fr_FR $AIKCTL lang get 2>&1)
ck "非法 env 落用户文件" "has '$out' '生效语言：zh（来源：用户文件）'"
ck "OCC_LANG 行标非法" "has '$out' 'OCC_LANG：fr_FR（非法值——不生效，落到下一级）'"
unset OCC_LANG

echo "== 6. lang set en（UI_LANG_CONF 接缝放行写面） =="
out=$($AIKCTL lang set en 2>&1); rc=$?
ck "set rc=0" "[ '$rc' = 0 ]"
ck "写入内容 lang = en" "has \"$(cat "$SYS")\" 'lang = en'"
ck "文件 0644" "[ \"\$(stat -c %a "$SYS")\" = 644 ]"
ck "无临时文件残留" "[ -z \"\$(ls "$T" | grep 'tmp\.')\" ]"

echo "== 7. lang set 非法值拒绝 =="
$AIKCTL lang set fr >/dev/null 2>&1; rc=$?
ck "set fr rc!=0" "[ '$rc' != 0 ]"
ck "set fr 不落盘" "has \"$(cat "$SYS")\" 'lang = en'"

echo "== 8. 非 root 且无接缝 → 人话拒绝 =="
if [ "$(id -u)" = 0 ]; then
    echo "  SKIP 非 root 拒绝（当前 euid=0）"
else
    out=$(env -u UI_LANG_CONF $AIKCTL lang set zh 2>&1); rc=$?
    ck "拒绝 rc!=0" "[ '$rc' != 0 ]"
    ck "拒绝话术点名 root 与用户级路径" \
       "has '$out' '需要 root' && has '$out' '~/.aikernel/lang.conf'"
fi

echo "== 9. 注释/未知键/空白容忍（lang 取合法行） =="
printf '# lang = en（注释不算）\n\n   \nunknown = 1\n  lang =  en  \n' > "$SYS"
out=$($AIKCTL lang get 2>&1)
ck "容忍后取 en" "has '$out' '系统默认（$SYS）：en'"

echo "== 10. 用户文件缺省路径（HOME/.aikernel/lang.conf）推导 =="
unset UI_LANG_USER_CONF
mkdir -p "$HOME/.aikernel"
printf 'lang = en\n' > "$HOME/.aikernel/lang.conf"
out=$($AIKCTL lang get 2>&1)
ck "HOME 缺省路径被读" "has '$out' '用户文件（$HOME/.aikernel/lang.conf）：en'"
ck "生效 en 来源用户文件" "has '$out' '生效语言：en（来源：用户文件）'"
# 清掉再确认未设置态
rm -f "$HOME/.aikernel/lang.conf"
out=$($AIKCTL lang get 2>&1)
ck "删后未设置" "has '$out' '用户文件（$HOME/.aikernel/lang.conf）：未设置'"

echo "== 11. argparse：lang 缺子命令拒绝 =="
$AIKCTL lang >/dev/null 2>&1; rc=$?
ck "lang 无子命令 rc!=0" "[ '$rc' != 0 ]"

echo "== 12. lang set 大小写宽容（EN/Zh 归一成小写）=="
out=$($AIKCTL lang set EN 2>&1); rc=$?
ck "set EN rc=0" "[ '$rc' = 0 ]"
ck "EN 归一为小写 en" "has \"$(cat "$SYS")\" 'lang = en'"
out=$($AIKCTL lang set Zh 2>&1); rc=$?
ck "set Zh rc=0" "[ '$rc' = 0 ]"
ck "Zh 归一为小写 zh" "has \"$(cat "$SYS")\" 'lang = zh'"
$AIKCTL lang set fr >/dev/null 2>&1; rc=$?
ck "set fr 仍拒绝" "[ '$rc' != 0 ]"
ck "set fr 不落盘" "has \"$(cat "$SYS")\" 'lang = zh'"

echo "== 13. 自 pid 残留临时文件不论新旧都清掉重写（与 C 侧同款）=="
# 残留必须埋在写入进程自己的 pid 下才能触发同 pid 判定——
# 用同一个 python 进程先埋残留再直调 _lang_atomic_write。
printf 'lang = zh\n' > "$SYS"
out=$(python3 - "$SYS" <<'PYEOF'
import importlib.util, io, os, sys
from importlib.machinery import SourceFileLoader
spec = importlib.util.spec_from_file_location(
    "aikctl", "./aikctl", loader=SourceFileLoader("aikctl", "./aikctl"))
m = importlib.util.module_from_spec(spec)
spec.loader.exec_module(m)
path = sys.argv[1]
tmp = '%s.tmp.%d' % (path, os.getpid())
io.open(tmp, 'w').write('stale garbage' + chr(10))
err = m._lang_atomic_write(path, 'en')
print('ERR=%r' % (err,))
print('TMP-GONE=%s' % (not os.path.exists(tmp)))
print('CONTENT=%s' % ('lang = en' in io.open(path, encoding='utf-8').read()))
PYEOF
); rc=$?
ck "同 pid 残留在场时写入成功 rc=0" "[ '$rc' = 0 ]"
ck "ERR 为空（写入成功）" "has '$out' 'ERR=None'"
ck "残留同名临时文件被清除" "has '$out' 'TMP-GONE=True'"
ck "写出正确内容" "has '$out' 'CONTENT=True'"
echo "test_lang: $pass passed, $fail failed"
[ "$fail" = 0 ]
