# lead-clean2-audit.sh - read only. For every work tree under aik-gui/wt,
# every file that differs from the tree's own head or is untracked (and not
# ignored) is classified: equal to the integration head's file ("head"),
# equal to a file of a frozen delivery ("frozen <stage>"), a binary build
# product ("binary"), or none of these ("UNIQUE"). A tree is safe to
# remove only when it holds nothing UNIQUE. Removes nothing.
# usage: bash lead-clean2-audit.sh <integration head commit> <frozen table>
set -u
HEADC=${1:?integration head}
TABLE=${2:?frozen table: path<TAB>md5<TAB>stage}
H=$HOME/aik-gui
COMMON=$(git -C "$HOME/wt-gui-accept" rev-parse --git-common-dir 2>/dev/null)
case "$COMMON" in /*) ;; *) COMMON=$HOME/wt-gui-accept/$COMMON ;; esac
echo "=== $(date '+%F %T') integration head $HEADC; frozen table $(wc -l < "$TABLE") rows"

awk -F'\t' '{k=$1"\t"$2; if(!(k in s)) s[k]=$3; else s[k]=s[k]","$3} END{for(k in s) print k"\t"s[k]}' "$TABLE" | sort > "$TABLE.idx"
frozen() {	# frozen <path> <md5> -> stage names or nothing
	awk -F'\t' -v k="$1	$2" '$1"\t"$2==k {print $3; exit}' "$TABLE.idx"
}

for d in "$H"/wt/*/; do
	wt=${d%/}
	name=$(basename "$wt")
	head=$(git -C "$wt" rev-parse --short HEAD 2>/dev/null)
	size=$(du -xsk "$wt" 2>/dev/null | cut -f1)
	# is a process working under this tree?
	busy=$(pgrep -f "$wt[/ ]" 2>/dev/null | wc -l)
	nhead=0; nfroz=0; nhist=0; nbin=0; nuniq=0
	: > "$H/logs/lead-clean2.$name.uniq"
	while IFS= read -r line; do
		st=${line:0:2}; p=${line:3}
		[ -n "$p" ] || continue
		case "$st" in *D) continue ;; esac			# deleted in the tree: nothing to keep
		[ -f "$wt/$p" ] || continue						# a directory or gone
		[ -L "$wt/$p" ] && continue
		m=$(md5sum < "$wt/$p" | cut -c1-32) || continue
		if [ "$st" != "??" ]; then
			hm=$(git -C "$wt" show "$head:$p" 2>/dev/null | md5sum | cut -c1-32)
			[ "$hm" = "$m" ] && continue						# listed but equal to its own head
		fi
		hm=$(git -C "$wt" show "$HEADC:$p" 2>/dev/null | md5sum | cut -c1-32)
		if [ "$hm" = "$m" ]; then nhead=$((nhead + 1)); continue; fi
		f=$(frozen "$p" "$m")
		if [ -n "$f" ]; then nfroz=$((nfroz + 1)); continue; fi
		if [ "$(head -c 4 "$wt/$p" | od -An -tx1 | tr -d ' \n')" = "7f454c46" ] || file -b "$wt/$p" 2>/dev/null | grep -q -E "ELF|executable"; then
			nbin=$((nbin + 1)); continue
		fi
		case "$p" in *.o|*.a|*.so|*.pyc|*.png|*.img|*.qcow2|*.tgz|*.tar|*.tar.gz|*.iso|*.zip|*.class|*.obj|*.lib|*.exe|*.dll)
			nbin=$((nbin + 1)); continue ;;
		esac
		# a version this path had in the history of the integration head (a step's own
		# state before a later step changed the file again): nothing of it is lost
		sha=$(git -C "$wt" hash-object "$wt/$p" 2>/dev/null)
		hist=0
		if [ -n "$sha" ]; then
			for c in $(git -C "$wt" log --format=%H "$HEADC" -- "$p" 2>/dev/null); do
				[ "$(git -C "$wt" rev-parse "$c:$p" 2>/dev/null)" = "$sha" ] && { hist=1; break; }
			done
		fi
		if [ "$hist" = 1 ]; then nhist=$((nhist + 1)); continue; fi
		nuniq=$((nuniq + 1))
		printf '%s\t%s\t%s\t%s\n' "$st" "${p//$wt\//}" "$(stat -c %s "$wt/$p")" "$sha" >> "$H/logs/lead-clean2.$name.uniq"
	done < <(git -C "$wt" status --short -uall 2>/dev/null)
	printf '%-16s head %s  %6sK  busy %s  head %3d  frozen %3d  history %3d  binary %3d  UNIQUE %3d\n' "$name" "$head" "$size" "$busy" "$nhead" "$nfroz" "$nhist" "$nbin" "$nuniq"
done
echo "=== end $(date '+%F %T'); UNIQUE lists in $H/logs/lead-clean2.<name>.uniq"
