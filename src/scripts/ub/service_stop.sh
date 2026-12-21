#!/bin/sh
# rUB_service_stop: stop a UB component systemd service (sync).
# service = systemd unit / process name (alphanumeric, underscore, hyphen only).
# inject: systemctl stop <service> (falls back to pkill -x).
# clean:  systemctl start <service>; idempotent.
# query:  confirm the service is inactive/failed.
. "$(dirname "$0")/_common.sh"
svc=${DCAT_PARAM_SERVICE:-}
SIDECAR="/tmp/dcat-rUB_service_stop-${svc}.sidecar"

case "${DCAT_OP:-inject}" in
    inject)
        [ -n "$svc" ] || { echo "missing required param: service" >&2; exit 1; }
        ub_validate_service "$svc" || exit 1
        if command -v systemctl >/dev/null 2>&1; then
            systemctl stop "$svc" || { echo "systemctl stop $svc failed" >&2; exit 1; }
        else
            pkill -x "$svc" || { echo "pkill $svc failed" >&2; exit 1; }
        fi
        printf '%s\n' "$svc" > "$SIDECAR"
        echo "stopped $svc"
        ;;
    clean)
        if [ -n "$svc" ]; then
            ub_validate_service "$svc" || exit 1
            svcs="$svc"
        else
            svcs=""
            for sc in /tmp/dcat-rUB_service_stop-*.sidecar; do
                [ -f "$sc" ] || continue
                v=${sc##*/dcat-rUB_service_stop-}; v=${v%.sidecar}
                svcs="$svcs $v"
            done
        fi
        cleaned=0
        for s in $svcs; do
            [ -n "$s" ] || continue
            if command -v systemctl >/dev/null 2>&1; then
                systemctl start "$s" 2>/dev/null
            else
                service "$s" start 2>/dev/null || true
            fi
            rm -f "/tmp/dcat-rUB_service_stop-${s}.sidecar"
            cleaned=1
        done
        if [ "$cleaned" = 1 ]; then echo "started [$svcs]";
        else echo "started (no active injection)"; fi
        exit 0
        ;;
    query)
        if [ -n "$svc" ]; then
            svcs="$svc"
        else
            svcs=""
            for sc in /tmp/dcat-rUB_service_stop-*.sidecar; do
                [ -f "$sc" ] || continue
                v=${sc##*/dcat-rUB_service_stop-}; v=${v%.sidecar}
                svcs="$svcs $v"
            done
        fi
        found=0
        for s in $svcs; do
            [ -n "$s" ] || continue
            if command -v systemctl >/dev/null 2>&1; then
                state=$(systemctl is-active "$s" 2>/dev/null)
                echo "service=$s state=$state"
                case "$state" in inactive|failed|deactivating) found=1 ;; esac
            else
                if pgrep -x "$s" >/dev/null 2>&1; then
                    echo "service=$s state=active"
                else
                    echo "service=$s state=inactive"
                    found=1
                fi
            fi
        done
        [ "$found" = 1 ] && exit 0 || { echo "FAULT NOT ACTIVE"; exit 1; }
        ;;
    *) echo "unknown op: $DCAT_OP" >&2; exit 1 ;;
esac
