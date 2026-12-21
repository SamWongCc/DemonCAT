#!/bin/sh
# rUB_urma_eid_del: delete a UB device EID via urma_admin (simulate link/EID failure).
# dev = URMA device name (e.g. udma1); idx = EID index.
# inject: record current EID, run `urma_admin eid del <dev> <idx>` (legacy del_eid fallback).
# clean:  `urma_admin eid add <dev> <idx> <eid>` using recorded EID (idempotent).
# query:  confirm the EID is no longer present in `urma_admin show --all`.
. "$(dirname "$0")/_common.sh"
dev=${DCAT_PARAM_DEV:-}
idx=${DCAT_PARAM_IDX:-}
case "$dev" in
    '') ;;
    *[!a-zA-Z0-9_-]*) echo "invalid dev name: '$dev'" >&2; exit 1 ;;
esac
if [ -n "$idx" ]; then
    ub_validate_uint "$idx" || { echo "invalid idx: '$idx'" >&2; exit 1; }
fi
SIDECAR="/tmp/dcat-rUB_urma_eid_del-${dev}-${idx}.bak"

show_eid() {
    urma_admin show --all 2>/dev/null | awk -v d="$1" -v i="$2" '$2 == d && $4 == "eid" i { print $5; exit }'
}

case "${DCAT_OP:-inject}" in
    inject)
        [ -n "$dev" ] || { echo "missing required param: dev" >&2; exit 1; }
        [ -n "$idx" ] || { echo "missing required param: idx" >&2; exit 1; }
        ub_require_cmd urma_admin || exit 1
        eid=$(show_eid "$dev" "$idx")
        if [ -z "$eid" ]; then
            echo "cannot find current EID for $dev eid$idx in 'urma_admin show --all'" >&2
            exit 1
        fi
        printf '%s|%s|%s\n' "$dev" "$idx" "$eid" > "$SIDECAR"
        if urma_admin eid del "$dev" "$idx" >/dev/null 2>&1 || \
           urma_admin del_eid --dev "$dev" --idx "$idx" >/dev/null 2>&1; then
            echo "deleted EID $eid on $dev eid$idx"
        else
            rm -f "$SIDECAR"
            echo "failed to delete EID on $dev eid$idx (need root / supported device)" >&2
            exit 1
        fi
        ;;
    clean)
        if [ -n "$dev" ] && [ -n "$idx" ]; then
            files="$SIDECAR"
        else
            files=""
            for f in /tmp/dcat-rUB_urma_eid_del-*.bak; do
                [ -f "$f" ] || continue
                files="$files $f"
            done
        fi
        cleaned=0
        for f in $files; do
            [ -f "$f" ] || continue
            state=$(cat "$f" 2>/dev/null)
            _dev=${state%%|*}; _rest=${state#*|}
            _idx=${_rest%%|*}; _eid=${_rest#*|}
            if [ -z "$_dev" ] || [ -z "$_idx" ] || [ -z "$_eid" ]; then
                rm -f "$f"; continue
            fi
            if urma_admin eid add "$_dev" "$_idx" "$_eid" >/dev/null 2>&1 || \
               urma_admin add_eid --dev "$_dev" --idx "$_idx" --eid "$_eid" >/dev/null 2>&1; then
                echo "restored EID $_eid on $_dev eid$_idx"
                rm -f "$f"
                cleaned=1
            else
                echo "failed to restore EID $_eid on $_dev eid$_idx" >&2
                exit 1
            fi
        done
        [ "$cleaned" = 1 ] || echo "no active EID del injection"
        exit 0
        ;;
    query)
        if [ -n "$dev" ] && [ -n "$idx" ]; then
            files="$SIDECAR"
        else
            files=""
            for f in /tmp/dcat-rUB_urma_eid_del-*.bak; do
                [ -f "$f" ] || continue
                files="$files $f"
            done
        fi
        found=0
        for f in $files; do
            [ -f "$f" ] || continue
            state=$(cat "$f" 2>/dev/null)
            _dev=${state%%|*}; _rest=${state#*|}
            _idx=${_rest%%|*}; _eid=${_rest#*|}
            [ -n "$_dev" ] && [ -n "$_idx" ] || continue
            cur=$(show_eid "$_dev" "$_idx")
            if [ -z "$cur" ] || [ "$cur" != "$_eid" ]; then
                echo "FAULT CONFIRMED: EID $_eid absent on $_dev eid$_idx"
                found=1
            fi
        done
        [ "$found" = 1 ] && exit 0 || { echo "FAULT NOT ACTIVE"; exit 1; }
        ;;
    *) echo "unknown op: $DCAT_OP" >&2; exit 1 ;;
esac
