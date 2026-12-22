#!/bin/sh
# rUB_umq_api_fail: fail selected UMQ API calls in a launched command via LD_PRELOAD hook.
# api   = comma-separated list: umq_init,umq_create,umq_destroy,umq_bind,umq_unbind,
#         umq_post,umq_poll,umq_enqueue,umq_dev_add,umq_get_route_list,umq_state_set,
#         umq_transport_pool_resource_create,umq_transport_pool_resource_destroy,umq_mempool_state_get,
#         umq_bind_info_get,umq_get_async_event,umq_cfg_get,umq_user_ctl,umq_uninit,
#         umq_transport_pool_resource_modify,umq_rearm_interrupt
# after = number of calls to let through before failing (default 0 = fail from first call)
# cmd   = command to run under LD_PRELOAD (required; runs in background, clean kills it)
. "$(dirname "$0")/_common.sh"
api=${DCAT_PARAM_API:-}
after=${DCAT_PARAM_AFTER:-0}
cmd=${DCAT_PARAM_CMD:-}
SIDECAR="/tmp/dcat-rUB_umq_api_fail-${api}.pid"
HITS="/tmp/dcat-rUB_umq_api_fail-${api}.hits"
LOG="/tmp/dcat-rUB_umq_api_fail-${api}.log"

validate_api_list() {
    for t in $(printf '%s' "$1" | tr ',' ' '); do
        case "$t" in
            umq_init|umq_create|umq_destroy|umq_bind|umq_unbind|umq_post|umq_poll|umq_enqueue|umq_dev_add|umq_get_route_list|umq_state_set|umq_transport_pool_resource_create|umq_transport_pool_resource_destroy|umq_mempool_state_get|umq_bind_info_get|umq_get_async_event|umq_cfg_get|umq_user_ctl|umq_uninit|umq_transport_pool_resource_modify|umq_notify|umq_ack_interrupt|umq_ack_async_event|umq_get_cq_event|umq_rearm_interrupt|umq_interrupt_fd_get|umq_transport_pool_eventfd_get|umq_dev_info_get|umq_mempool_state_refresh|umq_log_config_set|umq_stats_perf_start|umq_stats_perf_stop|umq_stats_trace_start|umq_stats_trace_stop) ;;
            *) echo "unsupported UMQ api: '$t'" >&2; return 1 ;;
        esac
    done
    return 0
}

find_hook() {
    if [ -n "${DCAT_URMA_HOOK_SO:-}" ]; then
        [ -f "$DCAT_URMA_HOOK_SO" ] && { echo "$DCAT_URMA_HOOK_SO"; return 0; }
        return 1
    fi
    root=$(cd "$(dirname "$0")/../../.." && pwd)
    for f in "$root/build/libdcat_urma_hook.so" /usr/local/lib/libdcat_urma_hook.so \
             /usr/lib64/libdcat_urma_hook.so /usr/lib/libdcat_urma_hook.so; do
        if [ -f "$f" ]; then echo "$f"; return 0; fi
    done
    return 1
}

case "${DCAT_OP:-inject}" in
    inject)
        [ -n "$api" ] || { echo "missing required param: api" >&2; exit 1; }
        [ -n "$cmd" ] || { echo "missing required param: cmd" >&2; exit 1; }
        validate_api_list "$api" || exit 1
        ub_validate_uint "$after" || { echo "invalid after value: '$after'" >&2; exit 1; }
        hook=$(find_hook) || {
            echo "libdcat_urma_hook.so not found (build: cmake --build build --target dcat_urma_hook, or set DCAT_URMA_HOOK_SO)" >&2
            exit 1
        }
        if [ -f "$SIDECAR" ] && kill -0 "$(cat "$SIDECAR" 2>/dev/null)" 2>/dev/null; then
            echo "UMQ api_fail already active for api '$api' (clean first)" >&2
            exit 1
        fi
        rm -f "$SIDECAR" "$HITS"
        DCAT_URMA_HOOK_API="$api" DCAT_URMA_HOOK_AFTER="$after" \
            DCAT_HOOK_EVENT_FILE="$HITS" \
            LD_PRELOAD="$hook${LD_PRELOAD:+:$LD_PRELOAD}" \
            setsid sh -c "$cmd" > "$LOG" 2>&1 &
        pid=$!
        printf '%s\n' "$pid" > "$SIDECAR"
        sleep 0.2
        if ! kill -0 "$pid" 2>/dev/null; then
            echo "launched command exited immediately (api=$api); log:" >&2
            tail -5 "$LOG" >&2 2>/dev/null
            rm -f "$SIDECAR" "$HITS"
            exit 1
        fi
        echo "started cmd under UMQ API hook (api=$api after=$after pid=$pid)"
        ;;
    clean)
        if [ -n "$api" ]; then files="$SIDECAR"; else
            files=""
            for f in /tmp/dcat-rUB_umq_api_fail-*.pid; do [ -f "$f" ] || continue; files="$files $f"; done
        fi
        cleaned=0
        for f in $files; do
            [ -f "$f" ] || continue
            pid=$(cat "$f" 2>/dev/null)
            if [ -n "$pid" ]; then
                kill -TERM "-$pid" 2>/dev/null; kill -TERM "$pid" 2>/dev/null
                sleep 0.2
                kill -KILL "-$pid" 2>/dev/null; kill -KILL "$pid" 2>/dev/null
                echo "stopped UMQ api_fail process pid=$pid"
            fi
            rm -f "$f"; cleaned=1
        done
        [ "$cleaned" = 1 ] || echo "no active UMQ api_fail injection"
        rm -f /tmp/dcat-rUB_umq_api_fail-*.hits
        exit 0
        ;;
    query)
        if [ -n "$api" ]; then files="$SIDECAR"; else
            files=""
            for f in /tmp/dcat-rUB_umq_api_fail-*.pid; do [ -f "$f" ] || continue; files="$files $f"; done
        fi
        found=0
        for f in $files; do
            [ -f "$f" ] || continue
            pid=$(cat "$f" 2>/dev/null)
            key=${f##*/dcat-rUB_umq_api_fail-}; key=${key%.pid}
            hf="/tmp/dcat-rUB_umq_api_fail-${key}.hits"
            if [ -n "$pid" ] && kill -0 "$pid" 2>/dev/null && ub_hits_contains_any "$hf" "$key"; then
                echo "FAULT CONFIRMED: UMQ api_fail active and triggered (api=$key pid=$pid)"; found=1
            elif [ -n "$pid" ] && kill -0 "$pid" 2>/dev/null; then
                echo "FAULT NOT VERIFIED: UMQ api_fail process alive (pid=$pid) but no hooked API triggered yet"
            fi
        done
        [ "$found" = 1 ] && exit 0 || { echo "FAULT NOT ACTIVE"; exit 1; }
        ;;
    *) echo "unknown op: $DCAT_OP" >&2; exit 1 ;;
esac
