#!/bin/sh
# rUB_ums_agent_stop: stop the UMS (USOCK) agent systemd service.
# inject: systemctl stop ums_agent; clean: systemctl start ums_agent (idempotent).
# query:  confirm service is inactive/failed.
SIDECAR="/tmp/dcat-rUB_ums_agent_stop.sidecar"

case "${DCAT_OP:-inject}" in
    inject)
        if command -v systemctl >/dev/null 2>&1; then
            systemctl stop ums_agent || { echo "systemctl stop ums_agent failed" >&2; exit 1; }
        else
            pkill -x ums_agent || { echo "pkill ums_agent failed" >&2; exit 1; }
        fi
        printf 'ums_agent\n' > "$SIDECAR"
        echo "stopped ums_agent"
        ;;
    clean)
        if [ -f "$SIDECAR" ]; then
            if command -v systemctl >/dev/null 2>&1; then
                systemctl start ums_agent 2>/dev/null
            else
                service ums_agent start 2>/dev/null || true
            fi
            rm -f "$SIDECAR"
            echo "started ums_agent"
        else
            echo "no active ums_agent stop injection"
        fi
        exit 0
        ;;
    query)
        if command -v systemctl >/dev/null 2>&1; then
            state=$(systemctl is-active ums_agent 2>/dev/null)
            echo "service=ums_agent state=$state"
            case "$state" in
                inactive|failed|deactivating) echo "FAULT CONFIRMED"; exit 0 ;;
                *) echo "FAULT NOT ACTIVE"; exit 1 ;;
            esac
        else
            if pgrep -x ums_agent >/dev/null 2>&1; then
                echo "service=ums_agent state=active"; echo "FAULT NOT ACTIVE"; exit 1
            fi
            echo "service=ums_agent state=inactive"; echo "FAULT CONFIRMED"; exit 0
        fi
        ;;
    *) echo "unknown op: $DCAT_OP" >&2; exit 1 ;;
esac
