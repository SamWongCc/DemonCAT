#!/bin/sh
# rUB_urma_agg_del: delete a URMA aggregation (bonding) device via urma_admin.
# eid = aggregation device EID; dev = aggregation device name (e.g. bonding_dev_1).
# inject: `urma_admin agg del <eid>` -> removes the aggregation device (links fail).
# clean:  `urma_admin agg add <eid> <dev>` restores it (idempotent).
# query:  confirm dev no longer appears in `urma_admin show --all`.
. "$(dirname "$0")/_common.sh"
eid=${DCAT_PARAM_EID:-}
dev=${DCAT_PARAM_DEV:-}
case "$eid" in
    '') ;;
    *[!0-9a-fA-F:.-]*) echo "invalid eid: '$eid'" >&2; exit 1 ;;
esac
case "$dev" in
    '') ;;
    *[!a-zA-Z0-9_-]*) echo "invalid dev name: '$dev'" >&2; exit 1 ;;
esac
SIDECAR="/tmp/dcat-rUB_urma_agg_del-${dev}.bak"

dev_present() {
    urma_admin show --all 2>/dev/null | grep -qE "(^|[[:space:]])$1([[:space:]]|$)"
}

case "${DCAT_OP:-inject}" in
    inject)
        [ -n "$eid" ] || { echo "missing required param: eid" >&2; exit 1; }
        [ -n "$dev" ] || { echo "missing required param: dev" >&2; exit 1; }
        ub_require_cmd urma_admin || exit 1
        printf '%s|%s\n' "$eid" "$dev" > "$SIDECAR"
        if urma_admin agg del "$eid" >/dev/null 2>&1; then
            echo "deleted aggregation device $dev (eid $eid)"
        else
            rm -f "$SIDECAR"
            echo "failed to delete aggregation device $dev (eid $eid; need root / non-bonding_dev_0)" >&2
            exit 1
        fi
        ;;
    clean)
        if [ -n "$dev" ]; then
            files="$SIDECAR"
        else
            files=""
            for f in /tmp/dcat-rUB_urma_agg_del-*.bak; do
                [ -f "$f" ] || continue
                files="$files $f"
            done
        fi
        cleaned=0
        for f in $files; do
            [ -f "$f" ] || continue
            state=$(cat "$f" 2>/dev/null)
            _eid=${state%%|*}; _dev=${state#*|}
            if [ -z "$_eid" ] || [ -z "$_dev" ]; then
                rm -f "$f"; continue
            fi
            if urma_admin agg add "$_eid" "$_dev" >/dev/null 2>&1; then
                echo "restored aggregation device $_dev (eid $_eid)"
                rm -f "$f"
                cleaned=1
            else
                echo "failed to restore aggregation device $_dev (eid $_eid)" >&2
                exit 1
            fi
        done
        [ "$cleaned" = 1 ] || echo "no active aggregation device del injection"
        exit 0
        ;;
    query)
        if [ -n "$dev" ]; then
            files="$SIDECAR"
        else
            files=""
            for f in /tmp/dcat-rUB_urma_agg_del-*.bak; do
                [ -f "$f" ] || continue
                files="$files $f"
            done
        fi
        found=0
        for f in $files; do
            [ -f "$f" ] || continue
            state=$(cat "$f" 2>/dev/null)
            _dev=${state#*|}
            [ -n "$_dev" ] || continue
            if ! dev_present "$_dev"; then
                echo "FAULT CONFIRMED: aggregation device $_dev is absent"
                found=1
            fi
        done
        [ "$found" = 1 ] && exit 0 || { echo "FAULT NOT ACTIVE"; exit 1; }
        ;;
    *) echo "unknown op: $DCAT_OP" >&2; exit 1 ;;
esac
