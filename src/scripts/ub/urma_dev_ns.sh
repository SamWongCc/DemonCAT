#!/bin/sh
# rUB_urma_dev_ns: move a URMA device into a network namespace (inject-only).
# dev = device name; netns = netns path (e.g. /proc/<pid>/ns/net or /var/run/netns/<name>).
. "$(dirname "$0")/_common.sh"
dev=${DCAT_PARAM_DEV:-}
netns=${DCAT_PARAM_NETNS:-}
case "$dev" in
    ''|*[!a-zA-Z0-9_-]*) echo "invalid dev name: '$dev'" >&2; exit 1 ;;
esac

case "${DCAT_OP:-inject}" in
    inject)
        [ -n "$dev" ] || { echo "missing required param: dev" >&2; exit 1; }
        [ -n "$netns" ] || { echo "missing required param: netns" >&2; exit 1; }
        case "$netns" in
            *[!A-Za-z0-9_./-]*) echo "invalid netns path: '$netns'" >&2; exit 1 ;;
        esac
        ub_require_cmd urma_admin || exit 1
        if urma_admin dev set "$dev" ns "$netns" >/dev/null 2>&1; then
            echo "moved URMA device $dev into netns $netns"
        else
            echo "failed to set netns for $dev (need root / valid netns / urma_admin)" >&2
            exit 1
        fi
        ;;
    *) echo "unknown op: $DCAT_OP (rUB_urma_dev_ns is inject-only)" >&2; exit 1 ;;
esac
