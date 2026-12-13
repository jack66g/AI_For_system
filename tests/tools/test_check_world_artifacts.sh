#!/bin/sh
# SPDX-License-Identifier: GPL-2.0
# test_check_world_artifacts.sh —— world 产物核对下限（tools/check_world_artifacts.sh）的单元测试
#
# 测的是核对脚本的判定合同（与顶层 Makefile 的 world 收尾下限一致）：
# 在位且可执行、非空、头可辨认（ELF 魔数或 shebang）。夹具全部在本测试自己
# 建的私有临时目录里，不读不写任何真实产物；夹具内容都是不像密钥的假字节。
# 临时目录自管：设了 TMPDIR 就沿用调用方的；没设就在当前目录自建一个私有
# 目录（mktemp 0700）、结束即删——两条路都绝不把夹具写进共享 /tmp：
#   TMPDIR=<私有目录> sh tests/tools/test_check_world_artifacts.sh   # 不设直接跑也行
#
# 「改之前红」的对照件：只判 [ -x ] 的旧收尾语义（旧 world 循环的等价物），
# 对本测试的 empty / text / noexec / missing / multi 各例必红——见交付报告。
set -u

here=$(CDPATH= cd -- "$(dirname -- "$0")" && pwd) || exit 2
wc="$here/../../tools/check_world_artifacts.sh"
[ -f "$wc" ] || { echo "test: checker not found: $wc" >&2; exit 2; }

td=$(mktemp -d "${TMPDIR:-.}/aik-wc-test.XXXXXX") || { echo "test: mktemp failed (set TMPDIR to a private dir)" >&2; exit 2; }
trap 'rm -rf "$td"' EXIT
trap 'rm -rf "$td" && exit 1' INT TERM

pass=0; fail=0
run_case() {  # run_case <期望退出码> <夹具路径> <输出须含的片段> <用例名>
	want_rc=$1; fixture=$2; needle=$3; name=$4
	out=$("$wc" "$fixture" 2>&1); rc=$?
	if [ "$rc" -eq "$want_rc" ] && printf '%s\n' "$out" | grep -qF -e "$needle"; then
		printf 'PASS  %s\n' "$name"; pass=$((pass + 1))
	else
		printf 'FAIL  %s\n' "$name"; fail=$((fail + 1))
		printf '      rc=%s (want %s), output:\n' "$rc" "$want_rc"
		printf '%s\n' "$out" | sed 's/^/      /'
	fi
}

# ---- 夹具（私有临时目录内；全部假字节）--------------------------------
printf '\177ELF-fixture-body' > "$td/ok.elf";      chmod 755 "$td/ok.elf"
printf '#!/bin/sh\nprintf fixture\n' > "$td/ok.sh"; chmod 755 "$td/ok.sh"
: > "$td/empty.bin";                                chmod 755 "$td/empty.bin"
printf 'fixture text, not an executable at all\n' > "$td/text.bin"; chmod 755 "$td/text.bin"
printf '\177ELF-fixture-body' > "$td/noexec.elf";   chmod 644 "$td/noexec.elf"
printf '\177ELF' > "$td/trunc-body.elf";            chmod 755 "$td/trunc-body.elf"
mkdir "$td/dirx"

# ---- 合格件：ELF 与脚本各一 --------------------------------------------
run_case 0 "$td/ok.elf"  '(elf)'    "valid-elf-passes"
run_case 0 "$td/ok.sh"   '(script)' "shebang-script-passes"

# ---- 不合格件：下限要拦的四种 ------------------------------------------
# 0 字节但有可执行位：正是中断增量链接留下的那种（mtime 不参与判定）
run_case 1 "$td/empty.bin" 'empty file' "zero-byte-rejected"
# 非空、可执行、但头部既非 ELF 也非 shebang
run_case 1 "$td/text.bin"  'bad head bytes' "text-not-elf-rejected"
# 头对、非空，但没有可执行位
run_case 1 "$td/noexec.elf" 'not executable' "no-exec-bit-rejected"
# 路径不存在 / 不是普通文件
run_case 1 "$td/absent.bin" 'missing or not a regular file' "missing-rejected"
run_case 1 "$td/dirx"       'missing or not a regular file' "directory-rejected"

# ---- 已知边界：截断体但头完好的 ELF 按下限放行 --------------------------
# 这是下限有意不拦的形状（体长 / 架构核对另案）。若未来加强下限，
# 这条断言要连同核对脚本一起改。
run_case 0 "$td/trunc-body.elf" '(elf)' "truncated-body-still-passes-floor"

# ---- 多件一次核对：汇总行与退出码 --------------------------------------
out=$("$wc" "$td/ok.elf" "$td/empty.bin" "$td/text.bin" 2>&1); rc=$?
if [ "$rc" -eq 1 ] && printf '%s\n' "$out" | grep -qF -e '3 checked, 2 bad'; then
	printf 'PASS  %s\n' "multi-check-summary"; pass=$((pass + 1))
else
	printf 'FAIL  %s\n' "multi-check-summary"; fail=$((fail + 1))
	printf '%s\n' "$out" | sed 's/^/      /'
fi

# ---- 用法错误：不给路径 -------------------------------------------------
out=$("$wc" 2>&1); rc=$?
if [ "$rc" -eq 2 ]; then
	printf 'PASS  %s\n' "usage-exit-2"; pass=$((pass + 1))
else
	printf 'FAIL  %s\n' "usage-exit-2 (rc=$rc)"; fail=$((fail + 1))
fi

printf '\nSUMMARY: pass=%d fail=%d\n' "$pass" "$fail"
if [ "$fail" -ne 0 ]; then exit 1; fi
echo "ALL PASS"
