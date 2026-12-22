#!/bin/sh
# rUB_ubsocket_env: launch a command with UBSocket environment-knob overrides.
# envs = comma-separated KEY=VALUE list (e.g. UBS_FLOW_CONTROL=none,UBS_JETTY_POOL_MODE=dedicated)
# cmd  = command to run in background with those env vars; clean kills it.
# Allowed value chars: A-Za-z0-9 _ | . : = -  (no spaces/commas/slashes).
# Common UBSocket knobs: UBS_ALLOWED_PROTOCOL, UBS_FLOW_CONTROL, UBS_FC_TX_CREDIT_BYTES,
#   UBS_CONNECTS_MODE, UBS_BUF_POOL_SPACE_SIZE, UBS_BUF_INIT_SIZE_MB,
#   UBS_JETTY_POOL_MODE, UBS_JETTY_POOL_SHARED_TX_COUNT, UBS_JETTY_POOL_SHARED_RX_COUNT,
#   UBS_POLLER_COUNT, UBS_POLLER_CQ_DEPTH, UBS_POLL_BATCH_SIZE, UBS_RX_MAX_IN_FLIGHT.
. "$(dirname "$0")/_common.sh"
envs=${DCAT_PARAM_ENVS:-}
cmd=${DCAT_PARAM_CMD:-}
key=$(printf '%s' "$envs" | sed 's/[^A-Za-z0-9_.-]/_/g')
SIDECAR="/tmp/dcat-rUB_ubsocket_env-${key}.pid"
ENVFILE="/tmp/dcat-rUB_ubsocket_env-${key}.envs"
LOG="/tmp/dcat-rUB_ubsocket_env-${key}.log"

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
        [ -n "$envs" ] || { echo "missing required param: envs" >&2; exit 1; }
        [ -n "$cmd" ] || { echo "missing required param: cmd" >&2; exit 1; }
        validate_envs "$envs" || exit 1
        if [ -f "$SIDECAR" ] && kill -0 "$(cat "$SIDECAR" 2>/dev/null)" 2>/dev/null; then
            echo "ubsocket env injection already active for '$envs' (clean first)" >&2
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
            echo "launched command exited immediately (envs=$envs); log:" >&2
            tail -5 "$LOG" >&2 2>/dev/null
            rm -f "$SIDECAR" "$ENVFILE"
            exit 1
        fi
        echo "started cmd with UBSocket env overrides (pid=$pid): $envs"
        ;;
    clean)
        if [ -n "$envs" ]; then files="$SIDECAR"; else
            files=""
            for f in /tmp/dcat-rUB_ubsocket_env-*.pid; do [ -f "$f" ] || continue; files="$files $f"; done
        fi
        cleaned=0
        for f in $files; do
            [ -f "$f" ] || continue
            pid=$(cat "$f" 2>/dev/null)
            if [ -n "$pid" ]; then
                kill -TERM "-$pid" 2>/dev/null; kill -TERM "$pid" 2>/dev/null
                sleep 0.2
                kill -KILL "-$pid" 2>/dev/null; kill -KILL "$pid" 2>/dev/null
                echo "stopped ubsocket env process pid=$pid"
            fi
            rm -f "$f"; cleaned=1
        done
        [ "$cleaned" = 1 ] || echo "no active ubsocket env injection"
        rm -f /tmp/dcat-rUB_ubsocket_env-*.envs
        exit 0
        ;;
    query)
        if [ -n "$envs" ]; then files="$SIDECAR"; else
            files=""
            for f in /tmp/dcat-rUB_ubsocket_env-*.pid; do [ -f "$f" ] || continue; files="$files $f"; done
        fi
        found=0
        for f in $files; do
            [ -f "$f" ] || continue
            pid=$(cat "$f" 2>/dev/null)
            k=${f##*/dcat-rUB_ubsocket_env-}; k=${k%.pid}
            ef="/tmp/dcat-rUB_ubsocket_env-${k}.envs"
            if [ -n "$pid" ] && kill -0 "$pid" 2>/dev/null; then
                if [ -s "$ef" ] && ub_envs_applied "$pid" "$(cat "$ef")"; then
                    echo "FAULT CONFIRMED: ubsocket env applied (key=$k pid=$pid)"; found=1
                else
                    echo "FAULT NOT VERIFIED: ubsocket env process alive (pid=$pid) but expected env vars not found"
                fi
            fi
        done
        [ "$found" = 1 ] && exit 0 || { echo "FAULT NOT ACTIVE"; exit 1; }
        ;;
    *) echo "unknown op: $DCAT_OP" >&2; exit 1 ;;
esac
