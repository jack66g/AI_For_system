# The language test asserted that a hit returns the very pointer of the
# table's row. The test and desktop_lang.c each include the table header, so
# that only holds when the linker merges the literals of the two units: it
# does in a normal build and does not under the sanitizer, where the test
# failed on the first key (the acceptance gate found it). The assertion is
# on the content now; a miss still shows as the input pointer coming back.
# usage: patch_lang_test.py <current test, LF> <out>
import io
import sys

raw = io.open(sys.argv[1], encoding="utf-8", newline="").read()
assert "\r" not in raw
s = raw


def rep(old, new):
    global s
    assert s.count(old) == 1, (s.count(old), old[:60])
    s = s.replace(old, new)


rep(u"""	/* ---- E1：en 档整表全命中（二分路径逐键断言：返回值必须是表内
	 * 那一行的 en 本尊——指针相等；表外键回落入参，见下） ---- */
	for (i = 0; i < N_KEYS; i++) {
		const char *got = desktop_lang_get(L_TAB[i].zh);

		if (got != L_TAB[i].en || strcmp(got, L_TAB[i].zh) == 0) {
""", u"""	/* ---- E1：en 档整表全命中（二分路径逐键断言：返回值必须等于表内
	 * 那一行的 en）。比内容，不比指针：本测试和 desktop_lang.c 各包含
	 * 一份表头，两份字面量只在普通构建下被链接器并成一个地址，消毒器
	 * 构建下不是，指针相等在那里恒假。表外键回落入参，见下。 ---- */
	for (i = 0; i < N_KEYS; i++) {
		const char *got = desktop_lang_get(L_TAB[i].zh);

		if (got == L_TAB[i].zh || strcmp(got, L_TAB[i].en) != 0) {
""")
io.open(sys.argv[2], "w", encoding="utf-8", newline="").write(s)
print("written %d lines" % s.count("\n"))
