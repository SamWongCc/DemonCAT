#!/bin/sh
# rUB_urma_main_ue_eid_delete: delete one entry from the URMA main UE EID table (inject-only).
# eid = EID key stored in the main UE EID table.
. "$(dirname "$0")/_common.sh"
eid=${DCAT_PARAM_EID:-}
case "$eid" in
    '') ;;
    *[!0-9a-fA-F:.-]*) echo "invalid eid: '$eid'" >&2; exit 1 ;;
esac

case "${DCAT_OP:-inject}" in
    inject)
        [ -n "$eid" ] || { echo "missing required param: eid" >&2; exit 1; }
        ub_require_cmd urma_admin || exit 1
        if urma_admin main_ue_eid delete "$eid" >/dev/null 2>&1; then
            echo "deleted main UE EID entry $eid"
        else
            echo "failed to delete main UE EID entry $eid (need root / urma_admin)" >&2
            exit 1
        fi
        ;;
    *) echo "unknown op: $DCAT_OP (rUB_urma_main_ue_eid_delete is inject-only)" >&2; exit 1 ;;
esac
