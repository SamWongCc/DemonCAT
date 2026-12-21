#!/bin/sh
# rUB_urma_eid_mode: switch a UB device EID between static and dynamic mode (inject-only).
# dev = URMA device name (e.g. udma1); idx = EID index; mode = static|dynamic.
# inject: urma_admin eid set <dev> <idx> mode <static|dynamic>.
. "$(dirname "$0")/_common.sh"
dev=${DCAT_PARAM_DEV:-}
idx=${DCAT_PARAM_IDX:-}
mode=${DCAT_PARAM_MODE:-}
case "$dev" in
    '') ;;
    *[!a-zA-Z0-9_-]*) echo "invalid dev name: '$dev'" >&2; exit 1 ;;
esac
if [ -n "$idx" ]; then
    ub_validate_uint "$idx" || { echo "invalid idx: '$idx'" >&2; exit 1; }
fi
case "$mode" in
    ''|static|dynamic) ;;
    *) echo "invalid mode: '$mode' (expect static|dynamic)" >&2; exit 1 ;;
esac

case "${DCAT_OP:-inject}" in
    inject)
        [ -n "$dev" ] || { echo "missing required param: dev" >&2; exit 1; }
        [ -n "$idx" ] || { echo "missing required param: idx" >&2; exit 1; }
        [ -n "$mode" ] || { echo "missing required param: mode" >&2; exit 1; }
        ub_require_cmd urma_admin || exit 1
        if urma_admin eid set "$dev" "$idx" mode "$mode" >/dev/null 2>&1; then
            echo "set EID mode on $dev eid$idx to $mode"
        else
            echo "failed to set EID mode on $dev eid$idx to $mode (need root / urma_admin)" >&2
            exit 1
        fi
        ;;
    *) echo "unknown op: $DCAT_OP (rUB_urma_eid_mode is inject-only)" >&2; exit 1 ;;
esac
