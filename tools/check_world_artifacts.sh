#!/bin/sh
# SPDX-License-Identifier: GPL-2.0
# check_world_artifacts.sh —— world 产物核对的下限（顶层 Makefile 的 world 收尾调用）
#
# 背景：收尾原来只判 [ -x ]。一次被中断的增量链接可能留下 0 字节（或内容写坏）
# 的产物且 mtime 比源码新——make 判「无需做任何事」跳过重建，收尾照样打 OK、
# 报「全部一方用户态件在位」。本脚本把逐件核对提为三件事：
#   1) 普通文件且可执行位在位；
#   2) 大小不为 0；
#   3) 文件头可辨认——前 4 字节是 ELF 魔数（7f 45 4c 46），或前 2 字节是
#      shebang（23 21，#!）。清单里 16 件是编译产物（ELF），aikctl 是入库的
#      python3 脚本（git 模式 100755）：内核 exec 对可执行脚本的定义就是
#      这两个字节，所以这不是给杂乱文件开口子。两者都不是 = 构建中断留下
#      的残件或写坏的文件，判 BAD。
# 已知的下限边界（有意为之）：
#   - 「头在体缺」的截断 ELF 按下限放行。实测这种件内核 exec 立即 ENOEXEC
#     （shell 报可执行文件格式错误、rc=126）——不会在构建/打包时坏，而是在
#     目标机首次运行时坏；体长/架构核对属另一层，根治靠链接步原子改名，另案。
#   - shebang 分支只看头两字节：任何 #! 起头的文件都判 (script)，坏解释器要到
#     execve 才报错。清单写死、16 件期望 ELF，哪件被换成脚本件时输出行带
#     (script) 可肉眼辨异；aikctl 是 git 跟踪件、不经编译，不会因构建中断
#     损坏，风险有界。
#   - od 实测（GNU coreutils 与 busybox）：-An -tx1 -N4 都输出小写两位十六进制，
#     与小写比较串一致；若遇大写输出的古老实现只会误红（方向安全）。
#   - 可执行但不可读（如 711）的文件会被 od 读失败判 bad head bytes: none
#     （误红方向；链接产物不会是 711，见到 none 先查读权限）。
#
# 用法：check_world_artifacts.sh <产物路径>...   （路径通常来自 Makefile 清单）
#   退出码：0 全部合格；1 有不合格件；2 用法错误（未给路径）。
#   每件一行 OK/BAD，末行汇总。只读，不改任何文件。
#
# 为什么不用 file(1)：file 依赖 magic 数据库，出厂 / 最小构建环境不保证在位；
# 输出措辞随版本与本地化漂移，解析它做判据不可靠。头四字节用 od(1) 读是
# POSIX 固定行为，零新增依赖（本仓纪律：Makefile 不引新构建依赖）。
set -u

[ $# -ge 1 ] || { printf 'usage: %s <artifact-path>...\n' "$0" >&2; exit 2; }

bad=0
for f in "$@"; do
	if [ ! -f "$f" ]; then
		printf 'BAD   %s (missing or not a regular file)\n' "$f"
		bad=$((bad + 1))
	elif [ ! -x "$f" ]; then
		printf 'BAD   %s (not executable)\n' "$f"
		bad=$((bad + 1))
	elif [ ! -s "$f" ]; then
		printf 'BAD   %s (empty file)\n' "$f"
		bad=$((bad + 1))
	else
		h=$(od -An -tx1 -N4 "$f" 2>/dev/null | tr -d ' \n')
		case "$h" in
		7f454c46) printf 'OK    %s (elf)\n' "$f" ;;
		2321*)    printf 'OK    %s (script)\n' "$f" ;;
		*)        printf 'BAD   %s (bad head bytes: %s)\n' "$f" "${h:-none}"
			  bad=$((bad + 1)) ;;
		esac
	fi
done

printf 'world-artifacts: %d checked, %d bad\n' "$#" "$bad"
[ "$bad" -eq 0 ]
