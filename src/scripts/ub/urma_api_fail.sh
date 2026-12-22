#!/bin/sh
# rUB_urma_api_fail: fail selected URMA API calls in a launched command via LD_PRELOAD hook.
# api   = comma-separated list: create_jetty,delete_jetty,import_jetty,unimport_jetty,
#         bind_jetty,unbind_jetty,create_jfr,delete_jfr,create_jfs,delete_jfs,create_jfc,delete_jfc,
#         urma_init,urma_uninit,create_context,delete_context,modify_jetty,
#         register_seg,unregister_seg,import_seg,unimport_seg,
#         post_jetty_send_wr,post_jetty_recv_wr,post_jfs_wr,poll_jfc,rearm_jfc,flush_jetty,
#         modify_jfc,active_jfc,deactive_jfc,free_jfc,modify_jfs,active_jfs,deactive_jfs,free_jfs,
#         modify_jfr,active_jfr,deactive_jfr,free_jfr,active_jetty,deactive_jetty,free_jetty,
#         delete_jfc_batch,delete_jfs_batch,delete_jfr_batch,delete_jetty_batch,
#         import_jfr,import_jfr_ex,unimport_jfr,import_jetty_ex,bind_jetty_ex,
#         advise_jetty,unadvise_jetty,advise_jfr,advise_jfr_async,unadvise_jfr,
#         get_tpn,modify_tp,get_tp_list,set_tp_attr,get_tp_attr,get_net_addr_list,
#         alloc_token_id,alloc_token_id_ex,free_token_id,create_jetty_grp,delete_jetty_grp,
#         create_notifier,delete_notifier,
#         get_device_list,get_eid_list,get_device_by_name,query_device
# after = number of calls to let through before failing (default 0 = fail from first call)
# cmd   = command to run under LD_PRELOAD (required; runs in background, clean kills it)
# inject: launch cmd with LD_PRELOAD=libdcat_urma_hook.so; record pid.
# clean:  kill the launched process group (idempotent).
# query:  process is alive and at least one configured API hit the hook.
. "$(dirname "$0")/_common.sh"
api=${DCAT_PARAM_API:-}
after=${DCAT_PARAM_AFTER:-0}
cmd=${DCAT_PARAM_CMD:-}
SIDECAR="/tmp/dcat-rUB_urma_api_fail-${api}.pid"
HITS="/tmp/dcat-rUB_urma_api_fail-${api}.hits"
LOG="/tmp/dcat-rUB_urma_api_fail-${api}.log"

validate_api_list() {
    for t in $(printf '%s' "$1" | tr ',' ' '); do
        case "$t" in
            create_jetty|delete_jetty|import_jetty|unimport_jetty|bind_jetty|unbind_jetty|create_jfr|delete_jfr|create_jfs|delete_jfs|create_jfc|delete_jfc|urma_init|urma_uninit|create_context|delete_context|modify_jetty|register_seg|unregister_seg|import_seg|unimport_seg|post_jetty_send_wr|post_jetty_recv_wr|post_jfs_wr|poll_jfc|rearm_jfc|flush_jetty|modify_jfc|active_jfc|deactive_jfc|free_jfc|modify_jfs|active_jfs|deactive_jfs|free_jfs|modify_jfr|active_jfr|deactive_jfr|free_jfr|active_jetty|deactive_jetty|free_jetty|delete_jfc_batch|delete_jfs_batch|delete_jfr_batch|delete_jetty_batch|import_jfr|import_jfr_ex|unimport_jfr|import_jetty_ex|bind_jetty_ex|advise_jetty|unadvise_jetty|advise_jfr|advise_jfr_async|unadvise_jfr|get_tpn|modify_tp|get_tp_list|set_tp_attr|get_tp_attr|get_net_addr_list|alloc_token_id|alloc_token_id_ex|free_token_id|create_jetty_grp|delete_jetty_grp|create_notifier|delete_notifier|get_device_list|get_eid_list|get_device_by_name|query_device|create_jfce|delete_jfce|alloc_jfc|alloc_jfs|alloc_jfr|alloc_jetty|set_jfc_opt|get_jfc_opt|set_jfs_opt|get_jfs_opt|set_jfr_opt|get_jfr_opt|set_jetty_opt|get_jetty_opt|query_jfs|query_jfr|query_jetty|set_context_opt|get_rjetty|get_seg_ctx|import_jetty_async|unimport_jetty_async|bind_jetty_async|unbind_jetty_async|wait_jfc|ack_jfc|get_async_event|ack_async_event|wait_notify|ack_notify|post_jfr_wr|flush_jfs|get_eid_by_ip|get_ip_by_eid) ;;
            *) echo "unsupported api: '$t'" >&2; return 1 ;;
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
            echo "URMA api_fail already active for api '$api' (clean first)" >&2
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
        echo "started cmd under URMA API hook (api=$api after=$after pid=$pid)"
        ;;
    clean)
        if [ -n "$api" ]; then
            files="$SIDECAR"
        else
            files=""
            for f in /tmp/dcat-rUB_urma_api_fail-*.pid; do
                [ -f "$f" ] || continue
                files="$files $f"
            done
        fi
        cleaned=0
        for f in $files; do
            [ -f "$f" ] || continue
            pid=$(cat "$f" 2>/dev/null)
            if [ -n "$pid" ]; then
                kill -TERM "-$pid" 2>/dev/null
                kill -TERM "$pid" 2>/dev/null
                sleep 0.2
                kill -KILL "-$pid" 2>/dev/null
                kill -KILL "$pid" 2>/dev/null
                echo "stopped URMA api_fail process pid=$pid"
            fi
            rm -f "$f"
            cleaned=1
        done
        [ "$cleaned" = 1 ] || echo "no active URMA api_fail injection"
        rm -f /tmp/dcat-rUB_urma_api_fail-*.hits
        exit 0
        ;;
    query)
        if [ -n "$api" ]; then
            files="$SIDECAR"
        else
            files=""
            for f in /tmp/dcat-rUB_urma_api_fail-*.pid; do
                [ -f "$f" ] || continue
                files="$files $f"
            done
        fi
        found=0
        for f in $files; do
            [ -f "$f" ] || continue
            pid=$(cat "$f" 2>/dev/null)
            key=${f##*/dcat-rUB_urma_api_fail-}; key=${key%.pid}
            hf="/tmp/dcat-rUB_urma_api_fail-${key}.hits"
            if [ -n "$pid" ] && kill -0 "$pid" 2>/dev/null && ub_hits_contains_any "$hf" "$key"; then
                echo "FAULT CONFIRMED: URMA api_fail active and triggered (api=$key pid=$pid)"
                found=1
            elif [ -n "$pid" ] && kill -0 "$pid" 2>/dev/null; then
                echo "FAULT NOT VERIFIED: URMA api_fail process alive (pid=$pid) but no hooked API triggered yet"
            fi
        done
        [ "$found" = 1 ] && exit 0 || { echo "FAULT NOT ACTIVE"; exit 1; }
        ;;
    *) echo "unknown op: $DCAT_OP" >&2; exit 1 ;;
esac
