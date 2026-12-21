#!/bin/sh
# rUB_urma_eid_ns: move a URMA EID into a network namespace (inject-only).
# dev = device name; idx = EID index; netns = netns path.
. "$(dirname "$0")/_common.sh"
dev=${DCAT_PARAM_DEV:-}
idx=${DCAT_PARAM_IDX:-}
netns=${DCAT_PARAM_NETNS:-}
case "$dev" in
    ''|*[!a-zA-Z0-9_-]*) echo "invalid dev name: '$dev'" >&2; exit 1 ;;
esac
if [ -n "$idx" ]; then
    ub_validate_uint "$idx" || { echo "invalid idx: '$idx'" >&2; exit 1; }
fi

case "${DCAT_OP:-inject}" in
    inject)
        [ -n "$dev" ] || { echo "missing required param: dev" >&2; exit 1; }
        [ -n "$idx" ] || { echo "missing required param: idx" >&2; exit 1; }
        [ -n "$netns" ] || { echo "missing required param: netns" >&2; exit 1; }
        case "$netns" in
            *[!A-Za-z0-9_./-]*) echo "invalid netns path: '$netns'" >&2; exit 1 ;;
        esac
        ub_require_cmd urma_admin || exit 1
        if urma_admin eid set "$dev" "$idx" ns "$netns" >/dev/null 2>&1; then
            echo "moved EID $dev eid$idx into netns $netns"
        else
            echo "failed to set netns for $dev eid$idx (need root / valid netns / urma_admin)" >&2
            exit 1
        fi
        ;;
    *) echo "unknown op: $DCAT_OP (rUB_urma_eid_ns is inject-only)" >&2; exit 1 ;;
esac
