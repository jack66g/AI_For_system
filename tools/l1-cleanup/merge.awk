#!/usr/bin/awk -f
# merge.awk — build per-file.tsv / per-tree.tsv / unique/unique-files.tsv
# Run from the dirty/ directory:
#   awk -f raw/merge.awk raw/detail.tsv raw/wt-*.tsv
# detail.tsv columns (200 candidate rows, no header):
#   tree path status sha size mtime path_commit head_magic wt_magic rule head
# raw/wt-*.tsv columns (948 rows, no header):
#   treepath path status sha in_store commit
function shortname(s) { sub(/^.*wt-/, "", s); return "wt-" s }
BEGIN {
    FS = "\t"
    print "tree\tpath\tstatus\tsha\tcommit" > "per-file.tsv"
    print "tree\tpath\tstatus\tsha\tsize_bytes\tmtime\tsame_path_committed_as\thead_lines" > "unique/unique-files.tsv"
}
FNR == NR {   # detail.tsv (tree column is the short name without "wt-")
    key = "wt-" $1 "\t" $2
    dsize[key] = $5; dmtime[key] = $6; dpc[key] = $7; dhead[key] = $11
    nd++
    next
}
{
    t = shortname($1)
    key = t "\t" $2
    commit = $6
    if (commit != "" && commit != "NONE") cls = "committed"
    else if ($2 == "user/ai-runtime/occ/occ" || \
             $2 == "user/services/aipd/aipd" || \
             $2 == "user/services/event-stream/aistreamd" || \
             $2 == "user/desktop/native/desktop_lang_tab.h" || \
             $2 == "build/i18n/cjk_strings_baseline.txt") cls = "build"
    else cls = "unique"
    printf "%s\t%s\t%s\t%s\t%s\n", t, $2, $3, $4, \
        (cls == "committed" ? commit : "") > "per-file.tsv"
    n[t]++
    if (cls == "committed") nc[t]++
    else if (cls == "build") nb[t]++
    else {
        nu[t]++
        printf "%s\t%s\t%s\t%s\t%s\t%s\t%s\t%s\n", t, $2, $3, $4, \
            dsize[key], dmtime[key], dpc[key], dhead[key] > "unique/unique-files.tsv"
        usha[$4]++; upath[$2]++
        if (!((key) in dsize)) { print "NO-DETAIL " key > "/dev/stderr"; nmiss++ }
    }
}
END {
    if (nd != 200) printf "detail rows=%d (expected 200)\n", nd > "/dev/stderr"
    split("wt-acc3 wt-acc4e wt-acc4w wt-cA wt-cB wt-cC wt-cD wt-p0r3 wt-p1 wt-p2 wt-p3 wt-p4 wt-p5a wt-p5b wt-p5d wt-p6 wt-p6m wt-r2 wt-r6 wt-sec1 wt-sec1m wt-w4 wt-w4m wt-x1 wt-x1r2m", order, " ")
    print "tree\tdirty\tcommitted\tbuild\tunique\tverdict" > "per-tree.tsv"
    tot = tc = tb = tu = 0
    for (i = 1; i <= 25; i++) {
        t = order[i]
        if (!(t in n)) { print "MISSING " t > "/dev/stderr"; continue }
        v = ((t in nu) && nu[t] > 0) ? "有别处没有的文件,不删" : "删树不丢东西"
        printf "%s\t%d\t%d\t%d\t%d\t%s\n", t, n[t], nc[t]+0, nb[t]+0, nu[t]+0, v > "per-tree.tsv"
        tot += n[t]; tc += nc[t]+0; tb += nb[t]+0; tu += nu[t]+0
    }
    printf "TOTAL\t%d\t%d\t%d\t%d\n", tot, tc, tb, tu > "per-tree.tsv"
    ds = 0; for (s in usha) ds++
    dp = 0; for (p in upath) dp++
    printf "unique_rows=%d distinct_sha=%d distinct_path=%d committed=%d build=%d total=%d no_detail=%d\n", \
        tu, ds, dp, tc, tb, tot, nmiss+0 > "/dev/stderr"
}
