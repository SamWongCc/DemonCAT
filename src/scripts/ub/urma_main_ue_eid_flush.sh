#!/bin/sh
# rUB_urma_main_ue_eid_flush: flush the URMA main UE EID table via urma_admin (inject-only).
. "$(dirname "$0")/_common.sh"

case "${DCAT_OP:-inject}" in
    inject)
        ub_require_cmd urma_admin || exit 1
        if urma_admin main_ue_eid flush >/dev/null 2>&1; then
            echo "flushed main UE EID table"
        else
            echo "failed to flush main UE EID table (need root / urma_admin)" >&2
            exit 1
        fi
        ;;
    *) echo "unknown op: $DCAT_OP (rUB_urma_main_ue_eid_flush is inject-only)" >&2; exit 1 ;;
esac
