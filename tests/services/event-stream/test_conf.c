/* SPDX-License-Identifier: GPL-2.0 */
/*
 * test_conf.c - conf 解析单测（好值通过、坏值/未知键/重复键拒绝；
 * SENSE_REDACT 缺省/显式/坏值口径）
 */
#define _POSIX_C_SOURCE 200809L

#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <unistd.h>

#include "as_conf.h"
#include "as_redact.h"

static int fails;

#define CHECK(cond, msg) do { \
	if (!(cond)) { \
		printf("FAIL: %s\n", msg); \
		fails++; \
	} \
} while (0)

static char tmpdir[64];

/* 写临时 conf 文件并加载；返回 load rc */
static int load_str(const char *content, struct as_conf *c, char *err,
		    size_t errcap)
{
	char path[128];
	FILE *f;

	snprintf(path, sizeof(path), "%s/t.conf", tmpdir);
	f = fopen(path, "w");
	if (!f)
		return -99;
	fputs(content, f);
	fclose(f);
	as_conf_defaults(c);
	return as_conf_load(c, path, err, errcap);
}

int main(void)
{
	struct as_conf c;
	char err[256];

	snprintf(tmpdir, sizeof(tmpdir), "/tmp/as-conf-%d", (int)getpid());
	{
		char cmd[128];

		snprintf(cmd, sizeof(cmd), "mkdir -p %s", tmpdir);
		if (system(cmd) != 0)
			return 2;
	}

	/* ---- 1) 全默认（空文件） ---- */
	CHECK(load_str("# comment only\n\n", &c, err, sizeof(err)) == 0,
	      "comment-only file OK");
	CHECK(c.rate_per_min == 60 && c.daily_max == 5000 &&
	      c.stream_daily_max == 1000 && c.dedup_window_ms == 10000 &&
	      c.ring_size == 4096 && c.importance == 0.3,
	      "defaults match spec");
	CHECK(c.enable_event == 1 && c.enable_taskstats == 1, "enables=1");
	CHECK(strcmp(c.sme_url, "http://127.0.0.1:8000") == 0, "sme url");

	/* ---- 2) 合法覆盖 ---- */
	CHECK(load_str("RATE_PER_MIN=120\nIMPORTANCE=0.7\n"
		       "ENABLE_NFLOG=0\nAI_MOCK_PROTO=2\n"
		       "STATS_FILE=/tmp/x.stats\n", &c, err,
		       sizeof(err)) == 0, "good overrides");
	CHECK(c.rate_per_min == 120, "rate 120");
	CHECK(c.importance > 0.699 && c.importance < 0.701, "importance");
	CHECK(c.enable_nflog == 0, "nflog off");
	CHECK(c.ai_mock_proto == 2, "mock proto 2");
	CHECK(strcmp(c.stats_file, "/tmp/x.stats") == 0, "stats path");

	/* ---- 3) 坏值拒绝 ---- */
	CHECK(load_str("RATE_PER_MIN=abc\n", &c, err, sizeof(err)) != 0,
	      "garbage int rejected");
	CHECK(load_str("RATE_PER_MIN=-5\n", &c, err, sizeof(err)) != 0,
	      "negative rejected");
	CHECK(load_str("RATE_PER_MIN=0\n", &c, err, sizeof(err)) != 0,
	      "zero rate rejected");
	CHECK(load_str("IMPORTANCE=1.5\n", &c, err, sizeof(err)) != 0,
	      "importance >1 rejected");
	CHECK(load_str("IMPORTANCE=0\n", &c, err, sizeof(err)) != 0,
	      "importance 0 rejected");
	CHECK(load_str("ENABLE_PROC=2\n", &c, err, sizeof(err)) != 0,
	      "enable=2 rejected");
	CHECK(load_str("AI_MOCK_PROTO=1\n", &c, err, sizeof(err)) != 0,
	      "mock proto 1 rejected");
	CHECK(load_str("AI_MOCK_PROTO=3\n", &c, err, sizeof(err)) != 0,
	      "mock proto 3 rejected");
	CHECK(load_str("RING_SIZE=99999999\n", &c, err, sizeof(err)) != 0,
	      "ring overflow rejected");
	CHECK(load_str("DEDUP_WINDOW_MS=10\n", &c, err, sizeof(err)) != 0,
	      "tiny dedup window rejected");

	/* ---- 4) 未知键/重复键/缺等号 ---- */
	CHECK(load_str("UNKNOWN_KEY=1\n", &c, err, sizeof(err)) != 0,
	      "unknown key rejected");
	CHECK(strstr(err, "unknown key") != NULL, "err mentions unknown");
	CHECK(load_str("RATE_PER_MIN=60\nRATE_PER_MIN=70\n", &c, err,
		       sizeof(err)) != 0, "duplicate key rejected");
	CHECK(load_str("RATE_PER_MIN 60\n", &c, err, sizeof(err)) != 0,
	      "missing = rejected");

	/* ---- 4b) SENSE_REDACT 缺省口径：配置项缺失=soft（与出厂配置
	 *         一致，2026-12-11 起）；显式 off/soft/strict 照旧尊重；
	 *         坏值启动拒绝照旧 ---- */
	as_conf_defaults(&c);
	CHECK(c.sense_redact_level == AS_REDACT_SOFT,
	      "built-in default (no conf at all) = soft");
	CHECK(load_str("# comment only\n\n", &c, err, sizeof(err)) == 0 &&
	      c.sense_redact_level == AS_REDACT_SOFT,
	      "conf without SENSE_REDACT key = soft");
	CHECK(load_str("SENSE_REDACT=off\n", &c, err, sizeof(err)) == 0 &&
	      c.sense_redact_level == AS_REDACT_OFF,
	      "explicit off honored");
	CHECK(load_str("SENSE_REDACT=soft\n", &c, err, sizeof(err)) == 0 &&
	      c.sense_redact_level == AS_REDACT_SOFT,
	      "explicit soft honored");
	CHECK(load_str("SENSE_REDACT=strict\n", &c, err, sizeof(err)) == 0 &&
	      c.sense_redact_level == AS_REDACT_STRICT,
	      "explicit strict honored");
	CHECK(load_str("SENSE_REDACT=bogus\n", &c, err, sizeof(err)) != 0 &&
	      strstr(err, "bad SENSE_REDACT") != NULL,
	      "invalid value rejected (unchanged)");
	CHECK(load_str("SENSE_REDACT=\n", &c, err, sizeof(err)) != 0,
	      "empty value rejected (unchanged)");
	CHECK(load_str("SENSE_REDACT=OFF\n", &c, err, sizeof(err)) != 0,
	      "wrong-case value rejected (unchanged)");

	/* ---- L1 棒②：三层保留 conf 面 ---- */
	{
		struct as_conf d;

		CHECK(load_str("# c\n", &d, err, sizeof(err)) == 0,
		      "stick2 defaults reload");
		CHECK(d.parquet_retention_days == 7 &&
		      d.curated_retention_days == 90 &&
		      d.curated_max_gb == 2 && d.n_cat_retention == 0,
		      "L1 stick2 defaults (7d/90d/2GB)");
	}
	CHECK(load_str("RETENTION_DAYS_FOO=30\n", &c, err, sizeof(err)) == 0,
	      "cat override accepted");
	CHECK(c.n_cat_retention == 1 &&
	      strcmp(c.cat_retention[0].cat, "FOO") == 0 &&
	      c.cat_retention[0].days == 30, "cat override parsed");
	CHECK(load_str("RETENTION_DAYS_FOO=abc\n", &c, err, sizeof(err)) != 0,
	      "cat override bad value rejected");
	CHECK(load_str("RETENTION_DAYS_=30\n", &c, err, sizeof(err)) != 0,
	      "cat override empty cat rejected");
	CHECK(load_str("RETENTION_DAYS_B@D=30\n", &c, err, sizeof(err)) != 0,
	      "cat override bad cat char rejected");
	CHECK(load_str("RETENTION_DAYS_FOO=1\nRETENTION_DAYS_FOO=2\n", &c,
		       err, sizeof(err)) != 0, "cat override dup rejected");
	CHECK(load_str("PARQUET_RETENTION_DAYS=14\nCURATED_RETENTION_DAYS"
		       "=120\nCURATED_MAX_GB=3\n", &c, err, sizeof(err)) == 0,
	      "three new keys accepted");
	CHECK(c.parquet_retention_days == 14 &&
	      c.curated_retention_days == 120 && c.curated_max_gb == 3,
	      "three new keys parsed");
	CHECK(load_str("PARQUET_RETENTION_DAYS=-1\n", &c, err,
		       sizeof(err)) != 0, "negative ttl rejected");

	/* ---- 5) 缺文件拒绝 ---- */
	as_conf_defaults(&c);
	CHECK(as_conf_load(&c, "/nonexistent/as.conf", err, sizeof(err)) !=
	      0, "missing file rejected");

	{
		char cmd[128];

		snprintf(cmd, sizeof(cmd), "rm -rf %s", tmpdir);
		(void)!system(cmd);
	}
	if (fails) {
		printf("test_conf: %d failures\n", fails);
		return 1;
	}
	printf("test_conf: OK\n");
	return 0;
}
