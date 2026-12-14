#!/usr/bin/env bash
# clean-20261213.sh — runs the removal list of 2026-12-13 through ev_rm.sh,
# group by group (trees, build, stage, out, tmp), and logs what it does.
# Every file is listed and digested into ~/k10-evidence/eng13-inventory-<date>/
# before anything is removed (ev_rm.sh does that for each path). Names under
# KEEP are refused by ev_rm.sh even if a line of the list named them.
# Start it under nohup from the home directory; the log is
# ~/aik-gui/logs/clean-20261213.log.
set -uo pipefail
cd "$HOME" || exit 2
L="$HOME/aik-gui/tmp/lead-tools"
LOG="$HOME/aik-gui/logs/clean-20261213.log"
LIST="$L/rm-list-20261213.txt"
[ -s "$LIST" ] || { echo "no list at $LIST" >&2; exit 2; }
export KEEP="freeze-build logs salvage tmp/lead-tools tmp/rootgrant tmp/lead-l1disk-3 tmp/imeflk"
{
  echo "# start $(date '+%F %T %z')  list $(wc -l < "$LIST") objects  sha256 $(sha256sum "$LIST" | cut -c1-64)"
  df -h / | tail -1
  for g in wt build stage out tmp; do
    echo "=== group $g  $(date '+%F %T')"
    paths=()
    while IFS= read -r p; do
      case "$p" in "$g"/*) paths+=("$HOME/aik-gui/$p") ;; esac
    done < "$LIST"
    echo "objects in this group: ${#paths[@]}"
    bash "$L/ev_rm.sh" "${paths[@]}"
    echo "=== group $g done rc=$?  $(date '+%F %T')"; df -h / | tail -1
  done
  echo "# end $(date '+%F %T %z')"
  df -h / | tail -1
} >> "$LOG" 2>&1
