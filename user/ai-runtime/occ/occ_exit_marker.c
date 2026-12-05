/* SPDX-License-Identifier: GPL-2.0 */
/* occ_exit_marker.c - P-47/P-2a：终局退出 marker 路径/写面（纯 libc） */
#include <stdio.h>
#include <string.h>

#include "occ_exit_marker.h"

#define EXIT_MARKER_PATH_MAX 320
#define EXIT_MARKER_RUN_PREFIX "/run/"
#define EXIT_MARKER_TMP_PREFIX "/tmp/"

const char *occ_exit_marker_path(char *buf, size_t buflen, uid_t uid,
				 const char *env_override)
{
	if (env_override && env_override[0]) {
		/* 测试显式覆盖：整路径照用（P-47 M1-M3 契约不变） */
		snprintf(buf, buflen, "%s", env_override);
		return buf;
	}
	if (uid == 0)
		snprintf(buf, buflen, "%s", "/run/aik-occ-exit");
	else
		snprintf(buf, buflen, "/run/aik-occ-exit.%u", (unsigned)uid);
	return buf;
}

/* 载荷原样落盘 + 换行（路径选择与 /run→/tmp 回落唯一实现） */
static int marker_write_payload(uid_t uid, const char *payload,
				const char *env_override,
				char *path_out, size_t path_out_len)
{
	char p[EXIT_MARKER_PATH_MAX];
	char fb[EXIT_MARKER_PATH_MAX];
	const char *use = p;
	FILE *fp;

	occ_exit_marker_path(p, sizeof(p), uid, env_override);
	fp = fopen(p, "w");
	if (!fp && strncmp(p, EXIT_MARKER_RUN_PREFIX,
			   sizeof(EXIT_MARKER_RUN_PREFIX) - 1) == 0) {
		/* /run 不可写回落 /tmp 同名（env 显式路径不回落——
		 * 老口径：显式给路径就认这一条） */
		snprintf(fb, sizeof(fb), "%s%s", EXIT_MARKER_TMP_PREFIX,
			 p + sizeof(EXIT_MARKER_RUN_PREFIX) - 1);
		use = fb;
		fp = fopen(fb, "w");
	}
	if (path_out && path_out_len)
		snprintf(path_out, path_out_len, "%s", use);
	if (!fp)
		return -1;
	fprintf(fp, "%s\n", payload);
	if (fflush(fp) != 0 || fclose(fp) != 0)
		return -1;
	return 0;
}

int occ_exit_marker_write(uid_t uid, int code, const char *env_override,
			  char *path_out, size_t path_out_len)
{
	char payload[32];

	snprintf(payload, sizeof(payload), "%d", code);
	return marker_write_payload(uid, payload, env_override, path_out,
				    path_out_len);
}

int occ_exit_marker_write_kind(uid_t uid, int code, const char *kind,
			       const char *env_override,
			       char *path_out, size_t path_out_len)
{
	static const char allowed[] = "abcdefghijklmnopqrstuvwxyz-";
	char payload[64];

	/* kind 只收固定词（小写字母与连字符；调用方传字面量）。越界即
	 * 退回纯数字载荷：首字段必须仍是十进制退出码，旧版 aik-console
	 * 按 "71" 整串相等判定、其它值原样落 occ-exit-marker 行。 */
	if (!kind || !kind[0] || kind[strspn(kind, allowed)] != '\0')
		return occ_exit_marker_write(uid, code, env_override,
					     path_out, path_out_len);
	snprintf(payload, sizeof(payload), "%d:%s", code, kind);
	return marker_write_payload(uid, payload, env_override, path_out,
				    path_out_len);
}
