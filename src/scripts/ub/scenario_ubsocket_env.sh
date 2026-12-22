#!/bin/sh
# scenario_ubsocket_env.sh — UBSocket environment-preset injections (keyed by DCAT_UID).
# Params: cmd (required, launched in background), extra (optional extra K=V env pairs, comma-separated).
# ops: inject / clean / query (clean & query need no params; keyed by DCAT_UID).
. "$(dirname "$0")/_common.sh"
uid=${DCAT_UID:-}
cmd=${DCAT_PARAM_CMD:-}
extra=${DCAT_PARAM_EXTRA:-}
SIDECAR="/tmp/dcat-${uid}.pid"
ENVFILE="/tmp/dcat-${uid}.envs"
LOG="/tmp/dcat-${uid}.log"

preset_envs() {
    case "$1" in
        rUB_ubsocket_protocol_degrade)
            echo "UBS_ALLOWED_PROTOCOL=tcp" ;;
        rUB_ubsocket_flowctl_off)
            echo "UBS_FLOW_CONTROL=none,UBS_FC_TX_CREDIT_BYTES=0,UBS_FC_RX_CREDIT_BYTES=0" ;;
        rUB_ubsocket_buf_pool_small)
            echo "UBS_BUF_POOL_SPACE_SIZE=2,UBS_BUF_INIT_SIZE_MB=1,UBS_BUF_DIRECT_INIT_SIZE_MB=1,UBS_CONN_SHARED_BUF_PAGE_COUNT=1" ;;
        rUB_ubsocket_jetty_pool_small)
            echo "UBS_JETTY_POOL_MODE=dedicated,UBS_JETTY_POOL_SHARED_TX_COUNT=1,UBS_JETTY_POOL_SHARED_RX_COUNT=4,UBS_JETTY_POOL_SHARED_TX_DEPTH=1" ;;
        rUB_ubsocket_connect_sync)
            echo "UBS_CONNECTS_MODE=sync,UBS_CONNECTS_POLL_THREAD_NUM=1" ;;
        rUB_ubsocket_poller_low)
            echo "UBS_POLLER_COUNT=1,UBS_POLLER_CQ_DEPTH=4096,UBS_POLL_BATCH_SIZE=16,UBS_RX_MAX_IN_FLIGHT=1" ;;
        rUB_ubsocket_fd_prealloc_off)
            echo "UBS_PRE_ALLOC_SYSTEM_FD_NUM=0" ;;
        rUB_ubsocket_timeouts)
            echo "UBS_JFS_ERR_TIMEOUT=0,UBS_TX_ACK_TIMEOUT_MS=1,UBS_PORT_COOLDOWN_SEC=1" ;;
        *) return 1 ;;
    esac
}

validate_envs() {
    for pair in $(printf '%s' "$1" | tr ',' ' '); do
        k=${pair%%=*}
        v=${pair#*=}
        if [ "$pair" = "$k" ]; then
            echo "invalid env pair '$pair' (expect KEY=VALUE)" >&2
            return 1
        fi
        case "$k" in
            ''|[0-9]*|*[!A-Za-z0-9_]*) echo "invalid env name '$k'" >&2; return 1 ;;
        esac
        case "$v" in
            *[!A-Za-z0-9_|.:=-]*) echo "invalid env value for $k (allowed: A-Za-z0-9_|.:=-)" >&2; return 1 ;;
        esac
    done
    return 0
}

case "${DCAT_OP:-inject}" in
    inject)
        [ -n "$uid" ] || { echo "missing DCAT_UID" >&2; exit 1; }
        preset=$(preset_envs "$uid") || { echo "unsupported ubsocket env scenario uid: '$uid'" >&2; exit 1; }
        envs=$preset
        if [ -n "$extra" ]; then envs="${envs},${extra}"; fi
        [ -n "$cmd" ] || { echo "missing required param: cmd" >&2; exit 1; }
        validate_envs "$envs" || exit 1
        if [ -f "$SIDECAR" ] && kill -0 "$(cat "$SIDECAR" 2>/dev/null)" 2>/dev/null; then
            echo "$uid already active (clean first)" >&2
            exit 1
        fi
        rm -f "$SIDECAR" "$ENVFILE"
        printf '%s\n' "$envs" > "$ENVFILE"
        env_vars=$(printf '%s' "$envs" | tr ',' ' ')
        # shellcheck disable=SC2086
        env $env_vars setsid sh -c "$cmd" > "$LOG" 2>&1 &
        pid=$!
        printf '%s\n' "$pid" > "$SIDECAR"
        sleep 0.2
        if ! kill -0 "$pid" 2>/dev/null; then
            echo "launched command exited immediately ($uid); log:" >&2
            tail -5 "$LOG" >&2 2>/dev/null
            rm -f "$SIDECAR" "$ENVFILE"
            exit 1
        fi
        echo "started $uid (envs=$envs pid=$pid)"
        ;;
    clean)
        if [ -f "$SIDECAR" ]; then
            pid=$(cat "$SIDECAR" 2>/dev/null)
            if [ -n "$pid" ]; then
                kill -TERM "-$pid" 2>/dev/null; kill -TERM "$pid" 2>/dev/null
                sleep 0.2
                kill -KILL "-$pid" 2>/dev/null; kill -KILL "$pid" 2>/dev/null
                echo "stopped $uid process pid=$pid"
            fi
            rm -f "$SIDECAR"
        else
            echo "no active $uid injection"
        fi
        rm -f "$ENVFILE"
        exit 0
        ;;
    query)
        if [ -f "$SIDECAR" ]; then
            pid=$(cat "$SIDECAR" 2>/dev/null)
            if [ -n "$pid" ] && kill -0 "$pid" 2>/dev/null; then
                if [ -s "$ENVFILE" ] && ub_envs_applied "$pid" "$(cat "$ENVFILE")"; then
                    echo "FAULT CONFIRMED: $uid active and applied (pid=$pid)"
                    exit 0
                fi
                echo "FAULT NOT VERIFIED: $uid process alive (pid=$pid) but expected env vars not found"
            fi
        fi
        echo "FAULT NOT ACTIVE"
        exit 1
        ;;
    *) echo "unknown op: $DCAT_OP" >&2; exit 1 ;;
esac
