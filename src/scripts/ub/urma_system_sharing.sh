#!/bin/sh
# rUB_urma_system_sharing: toggle urma_admin system dev/eid namespace sharing.
# kind = dev|eid; mode = on|off.
# inject: save original mode from `urma_admin system show`, set the requested mode.
# clean:  restore original mode (idempotent).
# query:  confirm current mode equals the recorded target.
. "$(dirname "$0")/_common.sh"
kind=${DCAT_PARAM_KIND:-}
mode=${DCAT_PARAM_MODE:-}
case "$kind" in
    dev) label="DEV_NS_SHARED" ;;
    eid) label="EID_NS_SHARED" ;;
    '') ;;
    *) echo "invalid kind: '$kind' (expect dev|eid)" >&2; exit 1 ;;
esac
case "$mode" in
    ''|on|off) ;;
    *) echo "invalid mode: '$mode' (expect on|off)" >&2; exit 1 ;;
esac
SIDECAR="/tmp/dcat-rUB_urma_system_sharing-${kind}.bak"

show_mode() {
    _kind="$1"
    [ "$_kind" = "dev" ] && _lbl="DEV_NS_SHARED" || _lbl="EID_NS_SHARED"
    urma_admin system show 2>/dev/null | awk -v k="$_lbl:" '$1 == k { print $2; exit }'
}

case "${DCAT_OP:-inject}" in
    inject)
        [ -n "$kind" ] || { echo "missing required param: kind" >&2; exit 1; }
        [ -n "$mode" ] || { echo "missing required param: mode" >&2; exit 1; }
        ub_require_cmd urma_admin || exit 1
        orig=$(show_mode "$kind")
        if [ -z "$orig" ] || [ "$orig" = "unknown" ]; then
            echo "cannot read current ${label} state via 'urma_admin system show'" >&2
            exit 1
        fi
        printf '%s|%s\n' "$orig" "$mode" > "$SIDECAR"
        if urma_admin system set "${kind}_sharing" "$mode" >/dev/null 2>&1; then
            echo "set ${kind}_sharing $orig -> $mode"
        else
            rm -f "$SIDECAR"
            echo "failed to set ${kind}_sharing $mode (need root / urma_admin)" >&2
            exit 1
        fi
        ;;
    clean)
        if [ -n "$kind" ]; then files="$SIDECAR"; else
            files=""
            for f in /tmp/dcat-rUB_urma_system_sharing-*.bak; do [ -f "$f" ] || continue; files="$files $f"; done
        fi
        cleaned=0
        for f in $files; do
            [ -f "$f" ] || continue
            state=$(cat "$f" 2>/dev/null)
            orig=${state%%|*}
            k=${f##*/dcat-rUB_urma_system_sharing-}; k=${k%.bak}
            if urma_admin system set "${k}_sharing" "$orig" >/dev/null 2>&1; then
                echo "restored ${k}_sharing to $orig"
                rm -f "$f"; cleaned=1
            else
                echo "failed to restore ${k}_sharing to $orig" >&2
                exit 1
            fi
        done
        [ "$cleaned" = 1 ] || echo "no active system_sharing injection"
        exit 0
        ;;
    query)
        if [ -n "$kind" ]; then files="$SIDECAR"; else
            files=""
            for f in /tmp/dcat-rUB_urma_system_sharing-*.bak; do [ -f "$f" ] || continue; files="$files $f"; done
        fi
        found=0
        for f in $files; do
            [ -f "$f" ] || continue
            state=$(cat "$f" 2>/dev/null)
            target=${state#*|}
            k=${f##*/dcat-rUB_urma_system_sharing-}; k=${k%.bak}
            cur=$(show_mode "$k")
            if [ "$cur" = "$target" ]; then
                echo "FAULT CONFIRMED: ${k}_sharing is $cur"
                found=1
            fi
        done
        [ "$found" = 1 ] && exit 0 || { echo "FAULT NOT ACTIVE"; exit 1; }
        ;;
    *) echo "unknown op: $DCAT_OP" >&2; exit 1 ;;
esac
