/* What a COPY of a folder onto a same-name folder does under each answer
 * of the plain question: the facts the acceptance needs to judge the
 * window's question for a copy. The helpers come from merge_probe2.c. */
#define main merge_probe_main
#include "merge_probe2.c"
#undef main

static int copy_all(struct file_browser *b)
{
	char path[PATH_MAX];

	snprintf(path, sizeof(path), "%s/case/src", root);
	if (file_browser_open(b, path) != 0 || file_browser_refresh(b) != 0) {
		check(0, "open the source");
		return -1;
	}
	file_browser_select_all(b);
	check(file_browser_clipboard_copy(b) == 0, "copy the entries");
	snprintf(path, sizeof(path), "%s/case/dst", root);
	check(file_browser_navigate(b, path) == 0, "go to the destination");
	return 0;
}

/* The source folder A holds a.txt and same.txt; the destination's A holds
 * same.txt (other content) and only-dst.txt. */
static void case_copy_folder(enum file_conflict_policy answer, const char *label)
{
	struct file_browser b = {0};
	struct file_op_result r;
	char first[NAME_MAX + 1] = "";
	size_t conflicts, folders;
	int rc;

	current_case = label;
	fresh();
	mkdirs("case/src/A");
	put("case/src/A/a.txt", "SRC-A");
	put("case/src/A/same.txt", "SRC-SAME");
	mkdirs("case/dst/A");
	put("case/dst/A/same.txt", "DST-SAME");
	put("case/dst/A/only-dst.txt", "DST-ONLY");
	if (copy_all(&b) != 0) {
		file_browser_close(&b);
		return;
	}
	conflicts = file_browser_paste_conflicts(&b, first);
	folders = file_browser_paste_folder_conflict(&b, first);
	printf("  copy: the window would count %zu conflicts and %zu folder pairs, first \"%s\"\n",
	       conflicts, folders, first);
	rc = file_browser_clipboard_paste(&b, answer, &r);
	report("paste", &r, rc);
	printf("    a.txt (from the source) present: %d\n", is_file("case/dst/A/a.txt", "SRC-A"));
	printf("    only-dst.txt (only in the destination) present: %d\n",
	       is_file("case/dst/A/only-dst.txt", "DST-ONLY"));
	printf("    same.txt is the source's: %d, the destination's: %d\n",
	       is_file("case/dst/A/same.txt", "SRC-SAME"), is_file("case/dst/A/same.txt", "DST-SAME"));
	printf("    the source is untouched: %d\n", is_file("case/src/A/same.txt", "SRC-SAME") &&
	       is_file("case/src/A/a.txt", "SRC-A"));
	printf("    A (2) exists: %d\n", exists("case/dst/A (2)"));
	dump();
	file_browser_close(&b);
}

int main(int argc, char **argv)
{
	char cmd[PATH_MAX * 2];

	setvbuf(stdout, NULL, _IOLBF, 0);
	if (argc != 2) {
		puts("usage: copy_folder_probe <sandbox_root>");
		return 2;
	}
	snprintf(root, sizeof(root), "%s", argv[1]);
	snprintf(cmd, sizeof(cmd), "rm -rf '%s'; mkdir -p '%s'", root, root);
	if (system(cmd)) {
		puts("cannot make the sandbox");
		return 2;
	}
	case_copy_folder(FILE_CONFLICT_SKIP, "copy folder onto folder / answer 跳过");
	case_copy_folder(FILE_CONFLICT_AUTORENAME, "copy folder onto folder / answer 自动重命名");
	case_copy_folder(FILE_CONFLICT_OVERWRITE, "copy folder onto folder / answer 替换");
	case_copy_folder(FILE_CONFLICT_MERGE, "copy folder onto folder / policy MERGE (no window answer)");
	printf("PASS=%zu FAIL=%zu\n", pass, fail);
	snprintf(cmd, sizeof(cmd), "chmod -R u+rwX '%s' 2>/dev/null; rm -rf '%s'", root, root);
	if (system(cmd))
		;
	return fail ? 1 : 0;
}
