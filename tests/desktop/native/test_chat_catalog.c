/* SPDX-License-Identifier: GPL-2.0 */
/*
 * test_chat_catalog.c - the desktop's snapshot queries against the committed
 * models.dev snapshot (occ-catalog-snapshot/2):
 *   1. the context ring: a known model answers the window the snapshot
 *      records (deepseek-v4-pro: 1048576), an unknown one reports unknown
 *      (0, shown as 上限未知) — through the public chat_process_context();
 *   2. chat_process_model_json() and occ_catalog_query_json() answer the
 *      same entries with byte-identical JSON: the text UI and the desktop
 *      agree (probes cover a file canonical that points at the lab id, a
 *      derived provider/id alias, a deprecated entry and audio input);
 *   3. _meta.format is never branched on: a snapshot rewritten to
 *      occ-catalog-snapshot/9 loads and answers the same bytes.
 * usage: test_chat_catalog <snapshot-path>
 */
#define _POSIX_C_SOURCE 200809L
#include "chat_process.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#include "occ_llm/occ_catalog.h"

static int n_ok, n_fail;

#define OK(cond, name) do { \
	if (cond) { n_ok++; } \
	else { n_fail++; printf("FAIL %s (line %d)\n", name, __LINE__); } \
} while (0)

static const char *const probes[] = {
	"deepseek/deepseek-v4-pro",		/* effort default high */
	"anthropic/claude-sonnet-5-5",
	"openai/gpt-6.2-sol",			/* limit.input recorded */
	"zhipuai/glm-5.4",			/* three api styles + compat */
	"google/gemma-4-26b-a4b-it",		/* file canonical points at the lab id */
	"302ai/MiniMax-M1",			/* no canonical_id: provider/id alias */
	"google/gemini-3.1-flash-lite",		/* derived alias, deprecated, audio */
	NULL,
};

int main(int argc, char **argv)
{
	occ_catalog cat;
	struct chat_context ctx;
	char desk[CHAT_MODEL_JSON_MAX], occ[OCC_CAT_QUERY_JSON_MAX];
	char known[CHAT_MODEL_JSON_MAX] = "";
	char name[96];

	if (argc != 2) {
		printf("usage: test_chat_catalog <snapshot-path>\n");
		return 2;
	}
	setenv("OCC_CATALOG", argv[1], 1);

	/* 1. the context ring, through the public query. The probe is a model
	 * id unique across the whole file (a bare id can first match an
	 * aggregator's entry of a shared model, in file order — find
	 * semantics the ring has always had). */
	chat_process_context(&ctx, "probe", "Beam-1.0-501B-A23B");
	OK(ctx.limit == 1048576, "ring-known-limit");
	OK(ctx.used == 0 && ctx.quality == CHAT_CONTEXT_NONE,
	   "ring-no-backend-numbers");
	chat_process_context(&ctx, "probe", "no-such-model-anywhere");
	OK(ctx.limit == 0, "ring-unknown-limit");

	/* 2. the two ends answer byte-identically */
	if (occ_catalog_load(&cat, argv[1]) != 0) {
		printf("FAIL occ-load\n");
		return 1;
	}
	OK(cat.nmodels > 9000, "occ-models");
	OK(!strcmp(cat.format, "occ-catalog-snapshot/2"), "occ-format");
	for (size_t i = 0; probes[i]; ++i) {
		int d = chat_process_model_json(probes[i], desk, sizeof(desk));
		int o = occ_catalog_query_json(&cat, NULL, probes[i], occ,
					       sizeof(occ));

		snprintf(name, sizeof(name), "resolved %.60s", probes[i]);
		OK(d == 1 && o == 1, name);
		snprintf(name, sizeof(name), "bytes %.60s", probes[i]);
		OK(d == 1 && o == 1 && !strcmp(desk, occ), name);
		if (d == 1 && o == 1 && strcmp(desk, occ)) {
			size_t at = 0;

			while (desk[at] == occ[at] && desk[at])
				++at;
			printf("  diff at %zu, lens %zu/%zu\n"
			       "  desk: %s\n  occ:  %s\n",
			       at, strlen(desk), strlen(occ), desk, occ);
		}
		if (i == 0)
			snprintf(known, sizeof(known), "%s", desk);
	}
	OK(chat_process_model_json("no-such-model-anywhere", desk,
				   sizeof(desk)) == 0, "desktop-unknown");
	OK(occ_catalog_query_json(&cat, NULL, "no-such-model-anywhere", occ,
				  sizeof(occ)) == 0, "occ-unknown");

	/* 3. the format string of the snapshot is nobody's key */
	{
		FILE *input = fopen(argv[1], "rb");
		char *text, path[] = "/tmp/occ-fmt9-XXXXXX";
		long length;
		char *at;
		int fd;
		FILE *output;
		int d;
		occ_catalog c9;

		if (!input || fseek(input, 0, SEEK_END) != 0 ||
		    (length = ftell(input)) < 0 || fseek(input, 0, SEEK_SET) != 0 ||
		    !(text = malloc((size_t)length + 1)) ||
		    fread(text, 1, (size_t)length, input) != (size_t)length) {
			printf("FAIL fmt9-read\n");
			return 1;
		}
		fclose(input);
		text[length] = 0;
		at = strstr(text, "occ-catalog-snapshot/2");
		OK(at != NULL, "fmt9-token-found");
		if (at)
			at[21] = '9';
		fd = mkstemp(path);
		if (fd < 0) {
			printf("FAIL fmt9-stage\n");
			return 1;
		}
		output = fdopen(fd, "wb");
		if (!output || fwrite(text, 1, (size_t)length, output) !=
			       (size_t)length || fclose(output) != 0) {
			printf("FAIL fmt9-write\n");
			return 1;
		}
		free(text);
		OK(occ_catalog_load(&c9, path) == 0 &&
		   !strcmp(c9.format, "occ-catalog-snapshot/9"), "fmt9-occ");
		occ_catalog_free(&c9);
		setenv("OCC_CATALOG", path, 1);
		d = chat_process_model_json(probes[0], desk, sizeof(desk));
		OK(d == 1 && !strcmp(desk, known), "fmt9-desktop-same-bytes");
		unlink(path);
	}

	printf("test_chat_catalog: %s (%d ok, %d fail)\n",
	       n_fail ? "FAIL" : "ALL GREEN", n_ok, n_fail);
	return n_fail ? 1 : 0;
}
