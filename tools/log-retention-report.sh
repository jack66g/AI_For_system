#!/usr/bin/env bash
# SPDX-License-Identifier: GPL-2.0
# Read-only log retention report for the AIKernel maintenance window.
#
# It never deletes, vacuums or reconfigures anything. Unreadable directories and
# journal files are reported as PARTIAL or SKIPPED instead of being hidden.
set -euo pipefail

usage() {
    cat <<'EOF'
Usage: log-retention-report.sh [--json] [--days N] OUTPUT

Collect a read-only log retention report:
  - journal disk usage and effective journald limits
  - journal file count and earliest/latest entry time
  - /var/log total and top-level usage
  - files under /var/log older than N days (default 7)

OUTPUT is a file path, or - for stdout. --json selects JSON instead of TSV.
EOF
}

json=0
days=7
output=
while [[ $# -gt 0 ]]; do
    case $1 in
        --json)
            json=1
            shift
            ;;
        --days)
            [[ $# -ge 2 ]] || { usage >&2; exit 2; }
            days=$2
            shift 2
            ;;
        -h|--help)
            usage
            exit 0
            ;;
        -)
            [[ -z $output ]] || { printf 'Only one OUTPUT is accepted.\n' >&2; exit 2; }
            output=-
            shift
            ;;
        -*)
            printf 'Unknown option: %s\n' "$1" >&2
            usage >&2
            exit 2
            ;;
        *)
            [[ -z $output ]] || { printf 'Only one OUTPUT is accepted.\n' >&2; exit 2; }
            output=$1
            shift
            ;;
    esac
done
[[ -n $output ]] || { usage >&2; exit 2; }
[[ $days =~ ^[0-9]+$ && $days -gt 0 ]] || {
    printf 'Invalid --days value: %s\n' "$days" >&2
    exit 2
}

work=$(mktemp -d "${TMPDIR:-/tmp}/aik-log-retention.XXXXXX")
out_tmp=
cleanup() {
    [[ -n $out_tmp ]] && rm -f -- "$out_tmp" || true
    rm -rf -- "$work"
}
trap cleanup EXIT

now=$(date -u +%FT%TZ)
host=$(hostname 2>/dev/null || printf 'unknown')
user=$(id -un 2>/dev/null || printf 'unknown')

first_line() {
    if [[ -s $1 ]]; then
        head -n 1 -- "$1" | tr '\t\r\n' '   '
    fi
}

human_to_bytes() {
    local h=$1 num unit mult
    if [[ $h =~ ^([0-9]+([.][0-9]+)?)([KMGTPE]?)B?$ ]]; then
        num=${BASH_REMATCH[1]}
        unit=${BASH_REMATCH[3]}
        case $unit in
            '') mult=1 ;;
            K) mult=1024 ;;
            M) mult=1048576 ;;
            G) mult=1073741824 ;;
            T) mult=1099511627776 ;;
            P) mult=1125899906842624 ;;
            E) mult=1152921504606846976 ;;
        esac
        awk -v n="$num" -v m="$mult" 'BEGIN { printf "%.0f", n * m }'
    else
        printf '0'
    fi
}

# ---------------------------------------------------------------------------
# journal
# ---------------------------------------------------------------------------
journal_usage_human=0
journal_usage_bytes=0
journal_usage_status=OK
journal_usage_note="journalctl --disk-usage"
if command -v journalctl >/dev/null 2>&1; then
    if journalctl --disk-usage >"$work/jusage" 2>"$work/jusage.err"; then
        if grep -qi 'no journal files' "$work/jusage"; then
            journal_usage_human=0
            journal_usage_note="journalctl --disk-usage: no journal files"
        else
            journal_usage_human=$(grep -oE '[0-9]+([.][0-9]+)?[KMGTP]?' \
                "$work/jusage" | head -n 1 || true)
            if [[ -z $journal_usage_human ]]; then
                journal_usage_human=$(tr -d '\r\n' < "$work/jusage")
                journal_usage_status=PARTIAL
                journal_usage_note="journalctl --disk-usage output not parsed"
            fi
        fi
        journal_usage_bytes=$(human_to_bytes "$journal_usage_human")
    else
        journal_usage_status=SKIPPED
        journal_usage_note=$(first_line "$work/jusage.err")
        [[ -n $journal_usage_note ]] || journal_usage_note="journalctl --disk-usage failed"
    fi
else
    journal_usage_status=SKIPPED
    journal_usage_note="journalctl not found"
fi

config_status=OK
config_note="systemd-analyze cat-config systemd/journald.conf"
if command -v systemd-analyze >/dev/null 2>&1 &&
        systemd-analyze cat-config systemd/journald.conf >"$work/jconf" 2>"$work/jconf.err"; then
    :
else
    config_status=PARTIAL
    config_note=$(first_line "$work/jconf.err")
    : > "$work/jconf"
    for f in /etc/systemd/journald.conf /etc/systemd/journald.conf.d/*.conf \
             /run/systemd/journald.conf /run/systemd/journald.conf.d/*.conf \
             /usr/lib/systemd/journald.conf /usr/lib/systemd/journald.conf.d/*.conf; do
        [[ -f $f ]] && cat -- "$f" >> "$work/jconf"
    done
    [[ -n $config_note ]] || config_note="fallback file concatenation"
fi

declare -A jcfg=()
JCFG_KEYS=(
    Storage SystemMaxUse SystemKeepFree SystemMaxFileSize SystemMaxFiles
    RuntimeMaxUse RuntimeKeepFree RuntimeMaxFileSize RuntimeMaxFiles
    MaxRetentionSec MaxFileSec
)
while IFS='=' read -r key value; do
    key=$(printf '%s' "$key" | tr -d '[:space:]')
    value=$(printf '%s' "$value" | sed -e 's/^[[:space:]]*//' -e 's/[[:space:]]*$//')
    case " ${JCFG_KEYS[*]} " in
        *" $key "*) jcfg[$key]=$value ;;
    esac
done < <(grep -E '^[[:space:]]*[A-Za-z][A-Za-z0-9]*=' "$work/jconf" 2>/dev/null || true)

sysmax_bytes=0
if [[ -n ${jcfg[SystemMaxUse]:-} ]]; then
    sysmax_bytes=$(human_to_bytes "${jcfg[SystemMaxUse]}")
fi
usage_percent=
if [[ $sysmax_bytes =~ ^[0-9]+$ ]] && (( sysmax_bytes > 0 )) &&
        [[ $journal_usage_bytes =~ ^[0-9]+$ ]] && (( journal_usage_bytes > 0 )); then
    usage_percent=$(awk -v u="$journal_usage_bytes" -v c="$sysmax_bytes" \
        'BEGIN { printf "%.1f", 100 * u / c }')
fi

journal_files_status=OK
journal_files_note="/var/log/journal and /run/log/journal"
: > "$work/jfiles"
: > "$work/jfiles.err"
for d in /var/log/journal /run/log/journal; do
    [[ -d $d ]] || continue
    find "$d" -xdev -type f \( -name '*.journal' -o -name '*.journal~' \) \
        -print >>"$work/jfiles" 2>>"$work/jfiles.err" || true
done
if [[ -s $work/jfiles.err ]]; then
    journal_files_status=PARTIAL
    journal_files_note=$(first_line "$work/jfiles.err")
elif [[ ! -s $work/jfiles ]]; then
    journal_files_note="no journal files found under /var/log/journal or /run/log/journal"
fi
active_count=0
active_bytes=0
rotated_count=0
rotated_bytes=0
while IFS= read -r f; do
    [[ -n $f ]] || continue
    size=$(stat -c '%s' -- "$f" 2>/dev/null || printf '0')
    if [[ $f == *~ ]]; then
        rotated_count=$((rotated_count + 1))
        rotated_bytes=$((rotated_bytes + size))
    else
        active_count=$((active_count + 1))
        active_bytes=$((active_bytes + size))
    fi
done < "$work/jfiles"
journal_total_count=$((active_count + rotated_count))
journal_total_bytes=$((active_bytes + rotated_bytes))

journal_earliest=
journal_latest=
journal_boots=0
journal_entries_status=OK
journal_entries_note="journalctl first/last short-iso entry"
if command -v journalctl >/dev/null 2>&1; then
    earliest_raw=$( { timeout 30s journalctl -q --no-pager -o short-iso \
        2>"$work/jfirst.err" || true; } | head -n 1 || true)
    latest_raw=$(timeout 30s journalctl -q --no-pager -o short-iso -n 1 \
        2>"$work/jlast.err" || true)
    journal_earliest=$(printf '%s\n' "$earliest_raw" | awk 'NF { print $1; exit }')
    journal_latest=$(printf '%s\n' "$latest_raw" | awk 'NF { print $1; exit }')
    if [[ -z $journal_earliest && -z $journal_latest ]]; then
        if grep -qi 'no journal files' "$work/jfirst.err" "$work/jlast.err" 2>/dev/null; then
            journal_entries_note="no journal entries"
        else
            journal_entries_status=SKIPPED
            journal_entries_note=$(first_line "$work/jfirst.err")
            [[ -n $journal_entries_note ]] || journal_entries_note="journalctl failed"
        fi
    elif [[ -z $journal_earliest || -z $journal_latest ]]; then
        journal_entries_status=PARTIAL
        journal_entries_note="only one endpoint was readable"
    fi
    journal_boots=$(journalctl --list-boots --no-pager 2>/dev/null | wc -l | tr -d ' ') || journal_boots=0
else
    journal_entries_status=SKIPPED
    journal_entries_note="journalctl not found"
fi

# ---------------------------------------------------------------------------
# /var/log
# ---------------------------------------------------------------------------
var_log_status=OK
var_log_note=
var_log_total=0
: > "$work/varlog.children"
: > "$work/du.err"
if [[ -d /var/log ]]; then
    total_line=$(du -x -B1 -s /var/log 2>>"$work/du.err" || true)
    var_log_total=$(printf '%s\n' "$total_line" | awk 'NF { print $1; exit }')
    [[ -n $var_log_total ]] || var_log_total=0
    du -x -B1 -d1 /var/log 2>>"$work/du.err" |
        awk -v root=/var/log '{ size=$1; $1=""; sub(/^ /, ""); if ($0 != root) print $0 "\t" size }' \
        > "$work/varlog.raw" || true
    sort -t $'\t' -k2,2nr "$work/varlog.raw" > "$work/varlog.children" || true
    if [[ -s $work/du.err ]]; then
        var_log_status=PARTIAL
        var_log_note=$(first_line "$work/du.err")
    fi
else
    var_log_status=SKIPPED
    var_log_note="/var/log not present"
fi

old_status=OK
old_note=
: > "$work/old.raw"
: > "$work/old.err"
if [[ -d /var/log ]]; then
    find /var/log -xdev -type f -mtime +"$days" \
        -printf '%T@\t%TY-%Tm-%TdT%TH:%TM:%TS\t%s\t%p\n' \
        > "$work/old.raw" 2>"$work/old.err" || true
    if [[ -s $work/old.err ]]; then
        old_status=PARTIAL
        old_note=$(first_line "$work/old.err")
    fi
else
    old_status=SKIPPED
    old_note="/var/log not present"
fi
sort -t $'\t' -k1,1n "$work/old.raw" -o "$work/old.sorted" || true
old_count=$(wc -l < "$work/old.sorted" | tr -d ' ')
old_bytes=$(awk -F'\t' '{ s += $3 } END { printf "%.0f", s + 0 }' "$work/old.sorted")

: > "$work/skipped"
skip_add_if_needed() {
    [[ $2 == OK ]] || printf '%s\t%s\t%s\n' "$1" "$2" "$3" >> "$work/skipped"
}
skip_add_if_needed journal.disk_usage "$journal_usage_status" "$journal_usage_note"
skip_add_if_needed journal.config "$config_status" "$config_note"
skip_add_if_needed journal.files "$journal_files_status" "$journal_files_note"
skip_add_if_needed journal.entries "$journal_entries_status" "$journal_entries_note"
skip_add_if_needed var_log "$var_log_status" "$var_log_note"
skip_add_if_needed old_files "$old_status" "$old_note"

# ---------------------------------------------------------------------------
# output
# ---------------------------------------------------------------------------
tsv_field() { printf '%s' "$1" | tr '\t\r\n' '   '; }
tsv_row() {
    printf '%s\t%s\t%s\t%s\t%s\t%s\n' \
        "$(tsv_field "$1")" "$(tsv_field "$2")" "$(tsv_field "$3")" \
        "$(tsv_field "$4")" "$(tsv_field "$5")" "$(tsv_field "$6")"
}

emit_tsv() {
    printf 'section\tkey\tvalue\tunit\tstatus\tnote\n'
    tsv_row meta generated_at "$now" - OK ""
    tsv_row meta host "$host" - OK ""
    tsv_row meta user "$user" - OK ""
    tsv_row meta threshold_days "$days" days OK "files older than N days"
    tsv_row journal disk_usage "$journal_usage_human" - "$journal_usage_status" "$journal_usage_note"
    tsv_row journal disk_usage_bytes "$journal_usage_bytes" bytes "$journal_usage_status" "$journal_usage_note"
    local key value
    for key in "${JCFG_KEYS[@]}"; do
        value=${jcfg[$key]:-unset}
        tsv_row journal "config.$key" "$value" - "$config_status" "$config_note"
    done
    if [[ -n $usage_percent ]]; then
        tsv_row journal usage_of_cap_percent "$usage_percent" percent OK "disk_usage / SystemMaxUse"
    fi
    tsv_row journal files.active_count "$active_count" files "$journal_files_status" "$journal_files_note"
    tsv_row journal files.active_bytes "$active_bytes" bytes "$journal_files_status" "$journal_files_note"
    tsv_row journal files.rotated_count "$rotated_count" files "$journal_files_status" "$journal_files_note"
    tsv_row journal files.rotated_bytes "$rotated_bytes" bytes "$journal_files_status" "$journal_files_note"
    tsv_row journal files.total_count "$journal_total_count" files "$journal_files_status" "$journal_files_note"
    tsv_row journal files.total_bytes "$journal_total_bytes" bytes "$journal_files_status" "$journal_files_note"
    tsv_row journal earliest "$journal_earliest" - "$journal_entries_status" "$journal_entries_note"
    tsv_row journal latest "$journal_latest" - "$journal_entries_status" "$journal_entries_note"
    tsv_row journal boots "$journal_boots" boots "$journal_entries_status" "$journal_entries_note"
    tsv_row var_log total_bytes "$var_log_total" bytes "$var_log_status" "$var_log_note"
    local path size
    while IFS=$'\t' read -r path size; do
        [[ -n $path ]] || continue
        tsv_row var_log child "$path" "$size" bytes OK ""
    done < "$work/varlog.children"
    tsv_row old_files count "$old_count" files "$old_status" "$old_note"
    tsv_row old_files total_bytes "$old_bytes" bytes "$old_status" "$old_note"
    local epoch mtime
    while IFS=$'\t' read -r epoch mtime size path; do
        [[ -n $path ]] || continue
        tsv_row old_file "$path" "$size" bytes OK "mtime=$mtime"
    done < "$work/old.sorted"
    local section status note
    while IFS=$'\t' read -r section status note; do
        [[ -n $section ]] || continue
        tsv_row skipped "$section" - - "$status" "$note"
    done < "$work/skipped"
}

json_escape() {
    printf '%s' "$1" | sed -e 's/\\/\\\\/g' -e 's/"/\\"/g' | tr '\t\r\n' '   '
}
jstr() { printf '"%s"' "$(json_escape "$1")"; }
jnum() {
    if [[ ${1:-} =~ ^[0-9]+$ ]]; then
        printf '%s' "$1"
    else
        printf '0'
    fi
}
jnum_or_null() {
    if [[ ${1:-} =~ ^[0-9]+([.][0-9]+)?$ ]]; then
        printf '%s' "$1"
    else
        printf 'null'
    fi
}

emit_json() {
    local first key value section status note mtime size path epoch
    printf '{\n'
    printf '  "schema": 1,\n'
    printf '  "generated_at": %s,\n' "$(jstr "$now")"
    printf '  "host": %s,\n' "$(jstr "$host")"
    printf '  "user": %s,\n' "$(jstr "$user")"
    printf '  "journal": {\n'
    printf '    "disk_usage_human": %s,\n' "$(jstr "$journal_usage_human")"
    printf '    "disk_usage_bytes": %s,\n' "$(jnum "$journal_usage_bytes")"
    printf '    "disk_usage_status": %s,\n' "$(jstr "$journal_usage_status")"
    printf '    "disk_usage_note": %s,\n' "$(jstr "$journal_usage_note")"
    printf '    "usage_of_config_percent": %s,\n' "$(jnum_or_null "$usage_percent")"
    printf '    "config": {\n'
    first=1
    for key in "${JCFG_KEYS[@]}"; do
        [[ $first == 1 ]] || printf ',\n'
        first=0
        if [[ -n ${jcfg[$key]+x} ]]; then
            printf '      %s: %s' "$(jstr "$key")" "$(jstr "${jcfg[$key]}")"
        else
            printf '      %s: null' "$(jstr "$key")"
        fi
    done
    printf '\n    },\n'
    printf '    "config_status": %s,\n' "$(jstr "$config_status")"
    printf '    "config_note": %s,\n' "$(jstr "$config_note")"
    printf '    "files": {\n'
    printf '      "active_count": %s,\n' "$(jnum "$active_count")"
    printf '      "active_bytes": %s,\n' "$(jnum "$active_bytes")"
    printf '      "rotated_count": %s,\n' "$(jnum "$rotated_count")"
    printf '      "rotated_bytes": %s,\n' "$(jnum "$rotated_bytes")"
    printf '      "total_count": %s,\n' "$(jnum "$journal_total_count")"
    printf '      "total_bytes": %s,\n' "$(jnum "$journal_total_bytes")"
    printf '      "status": %s,\n' "$(jstr "$journal_files_status")"
    printf '      "note": %s\n' "$(jstr "$journal_files_note")"
    printf '    },\n'
    printf '    "entries": {\n'
    printf '      "earliest": %s,\n' "$( [[ -n $journal_earliest ]] && jstr "$journal_earliest" || printf 'null' )"
    printf '      "latest": %s,\n' "$( [[ -n $journal_latest ]] && jstr "$journal_latest" || printf 'null' )"
    printf '      "boots": %s,\n' "$(jnum "$journal_boots")"
    printf '      "status": %s,\n' "$(jstr "$journal_entries_status")"
    printf '      "note": %s\n' "$(jstr "$journal_entries_note")"
    printf '    }\n'
    printf '  },\n'
    printf '  "var_log": {\n'
    printf '    "total_bytes": %s,\n' "$(jnum "$var_log_total")"
    printf '    "status": %s,\n' "$(jstr "$var_log_status")"
    printf '    "note": %s,\n' "$(jstr "$var_log_note")"
    printf '    "children": ['
    first=1
    while IFS=$'\t' read -r path size; do
        [[ -n $path ]] || continue
        [[ $first == 1 ]] || printf ','
        first=0
        printf '\n      {"path": %s, "bytes": %s}' "$(jstr "$path")" "$(jnum "$size")"
    done < "$work/varlog.children"
    if [[ $first == 1 ]]; then printf ']'; else printf '\n    ]'; fi
    printf '\n  },\n'
    printf '  "old_files": {\n'
    printf '    "threshold_days": %s,\n' "$(jnum "$days")"
    printf '    "count": %s,\n' "$(jnum "$old_count")"
    printf '    "total_bytes": %s,\n' "$(jnum "$old_bytes")"
    printf '    "status": %s,\n' "$(jstr "$old_status")"
    printf '    "note": %s,\n' "$(jstr "$old_note")"
    printf '    "files": ['
    first=1
    while IFS=$'\t' read -r epoch mtime size path; do
        [[ -n $path ]] || continue
        [[ $first == 1 ]] || printf ','
        first=0
        printf '\n      {"path": %s, "bytes": %s, "mtime": %s}' \
            "$(jstr "$path")" "$(jnum "$size")" "$(jstr "$mtime")"
    done < "$work/old.sorted"
    if [[ $first == 1 ]]; then printf ']'; else printf '\n    ]'; fi
    printf '\n  },\n'
    printf '  "skipped": ['
    first=1
    while IFS=$'\t' read -r section status note; do
        [[ -n $section ]] || continue
        [[ $first == 1 ]] || printf ','
        first=0
        printf '\n    {"section": %s, "status": %s, "note": %s}' \
            "$(jstr "$section")" "$(jstr "$status")" "$(jstr "$note")"
    done < "$work/skipped"
    if [[ $first == 1 ]]; then printf ']'; else printf '\n  ]'; fi
    printf '\n}\n'
}

format=tsv
if (( json == 1 )); then
    format=json
fi
if [[ $output == - ]]; then
    if (( json == 1 )); then emit_json; else emit_tsv; fi
else
    [[ ! -d $output ]] || { printf 'OUTPUT is a directory: %s\n' "$output" >&2; exit 2; }
    out_dir=$(dirname -- "$output")
    [[ -d $out_dir ]] || { printf 'OUTPUT directory does not exist: %s\n' "$out_dir" >&2; exit 2; }
    out_tmp=$out_dir/.$(basename -- "$output").tmp.$$
    if (( json == 1 )); then
        emit_json > "$out_tmp"
    else
        emit_tsv > "$out_tmp"
    fi
    mv -f -- "$out_tmp" "$output"
    out_tmp=
    printf 'wrote %s (%s)\n' "$output" "$format"
fi
