#!/bin/sh
# rUB_urma_dev_sl: change a URMA device SL/priority mapping (inject-only).
# dev = device name; sl = SL value; priority = 0-15.
. "$(dirname "$0")/_common.sh"
dev=${DCAT_PARAM_DEV:-}
sl=${DCAT_PARAM_SL:-}
priority=${DCAT_PARAM_PRIORITY:-}
case "$dev" in
    ''|*[!a-zA-Z0-9_-]*) echo "invalid dev name: '$dev'" >&2; exit 1 ;;
esac
if [ -n "$sl" ]; then
    ub_validate_uint "$sl" || { echo "invalid sl: '$sl'" >&2; exit 1; }
fi
if [ -n "$priority" ]; then
    ub_validate_uint "$priority" || { echo "invalid priority: '$priority'" >&2; exit 1; }
    [ "$priority" -le 15 ] || { echo "priority must be 0-15" >&2; exit 1; }
fi

case "${DCAT_OP:-inject}" in
    inject)
        [ -n "$dev" ] || { echo "missing required param: dev" >&2; exit 1; }
        [ -n "$sl" ] || { echo "missing required param: sl" >&2; exit 1; }
        [ -n "$priority" ] || { echo "missing required param: priority" >&2; exit 1; }
        ub_require_cmd urma_admin || exit 1
        if urma_admin dev set "$dev" sl --sl "$sl" --priority "$priority" >/dev/null 2>&1; then
            echo "set $dev SL mapping: sl=$sl priority=$priority"
        else
            echo "failed to set SL mapping for $dev (need root / urma_admin)" >&2
            exit 1
        fi
        ;;
    *) echo "unknown op: $DCAT_OP (rUB_urma_dev_sl is inject-only)" >&2; exit 1 ;;
esac
