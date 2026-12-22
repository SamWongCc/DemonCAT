#!/bin/sh
# scenario_api_fail.sh — scenario-oriented LD_PRELOAD API failure injection.
# Used by dedicated UID presets (rUB_urma_*_fail / rUB_uvs_init_fail); the UID
# (DCAT_UID) selects a default API list. Optional --api overrides the preset.
# Params: cmd (required, launched in background), api (optional override), after (optional, default 0).
# ops: inject / clean / query (clean & query need no params; keyed by DCAT_UID).
. "$(dirname "$0")/_common.sh"
uid=${DCAT_UID:-}
cmd=${DCAT_PARAM_CMD:-}
api_override=${DCAT_PARAM_API:-}
after=${DCAT_PARAM_AFTER:-0}
SIDECAR="/tmp/dcat-${uid}.pid"
HITS="/tmp/dcat-${uid}.hits"
APIFILE="/tmp/dcat-${uid}.api"
APIS="/tmp/dcat-${uid}.apis"
LOG="/tmp/dcat-${uid}.log"

preset_api() {
    case "$1" in
        rUB_urma_dataplane_fail)
            echo "post_jetty_send_wr,post_jetty_recv_wr,post_jfs_wr,poll_jfc,rearm_jfc,flush_jetty" ;;
        rUB_umq_dataplane_fail)
            echo "umq_post,umq_poll,umq_enqueue" ;;
        rUB_urma_path_fail)
            echo "get_tp_list,get_tp_attr,set_tp_attr,modify_tp,get_tpn,get_net_addr_list,uvs_get_path_set" ;;
        rUB_urma_auth_fail)
            echo "import_jetty,import_jetty_ex,import_jfr,import_jfr_ex,import_seg,advise_jetty,unadvise_jetty,advise_jfr,advise_jfr_async,unadvise_jfr,alloc_token_id,alloc_token_id_ex" ;;
        rUB_urma_ctrlplane_fail)
            echo "get_tp_list,set_tp_attr,get_tp_attr,get_net_addr_list,umq_get_route_list,umq_user_ctl,umq_cfg_get,umq_get_async_event,umq_bind_info_get,uvs_get_topo_info,uvs_get_topo_info_v2,uvs_lookup_main_ue_eid,uvs_insert_main_ue_eid,uvs_delete_main_ue_eid,uvs_flush_main_ue_eid" ;;
        rUB_urma_tpn_exchange_fail)
            echo "get_tpn,modify_tp,get_tp_list,set_tp_attr,get_tp_attr" ;;
        rUB_urma_release_fail)
            echo "delete_jetty,delete_jfs,delete_jfr,delete_jfc,delete_jetty_batch,delete_jfs_batch,delete_jfr_batch,delete_jfc_batch,unimport_jetty,unimport_jfr,unimport_seg,unregister_seg,free_jetty,free_jfs,free_jfr,free_jfc,free_token_id,delete_jetty_grp,delete_notifier,umq_destroy,umq_unbind,umq_transport_pool_resource_destroy,obmm_unexport,obmm_unimport,obmm_unpreimport,ummu_free_tid,ummu_ungrant" ;;
        rUB_urma_state_fail)
            echo "modify_jetty,modify_jfs,modify_jfr,modify_jfc,active_jetty,deactive_jetty,active_jfs,deactive_jfs,active_jfr,deactive_jfr,active_jfc,deactive_jfc,bind_jetty,bind_jetty_ex,unbind_jetty,import_jetty,import_jetty_ex,umq_state_set,umq_bind,umq_unbind" ;;
        rUB_uvs_init_fail)
            echo "uvs_set_topo_info,uvs_set_share_topo_info,uvs_get_topo_info,uvs_get_topo_info_v2,uvs_insert_main_ue_eid,uvs_insert_main_ue_eid_batch,uvs_flush_main_ue_eid" ;;
        rUB_urma_link_create_fail)
            echo "import_jetty,import_jetty_ex,import_jfr,import_jfr_ex,import_seg,advise_jetty,advise_jfr,advise_jfr_async,bind_jetty,bind_jetty_ex,umq_bind,umq_bind_info_get,umq_create" ;;
        rUB_urma_link_delete_fail)
            echo "unbind_jetty,unimport_jetty,unimport_jfr,unadvise_jetty,unadvise_jfr,unimport_seg,umq_unbind,umq_destroy" ;;
        rUB_urma_device_fail)
            echo "get_device_list,get_eid_list,get_device_by_name,query_device,create_context,delete_context,uvs_get_device_name_by_eid,uvs_create_agg_dev,uvs_delete_agg_dev" ;;
        rUB_urma_tp_exchange_channel_fail)
            echo "get_tp_list,set_tp_attr,get_tp_attr,modify_tp,create_jetty,create_jfr,create_jfc,bind_jetty,import_jetty,umq_create,umq_bind,umq_bind_info_get" ;;
        rUB_urma_driver_tp_write_fail)
            echo "modify_tp,set_tp_attr,get_tp_attr,get_tp_list,umq_user_ctl,umq_transport_pool_resource_modify" ;;
        rUB_urma_jetty_create_fail)
            echo "create_jetty,create_jfr,create_jfs,create_jfc,create_jetty_grp,create_notifier,umq_create" ;;
        rUB_urma_jetty_release_fail)
            echo "delete_jetty,delete_jfr,delete_jfs,delete_jfc,delete_jetty_grp,free_jetty,free_jfr,free_jfs,free_jfc,delete_notifier,umq_destroy,umq_unbind" ;;
        rUB_urma_register_mem_fail)
            echo "register_seg,import_seg,ummu_allocate_tid,ummu_grant,obmm_export,obmm_export_useraddr" ;;
        rUB_urma_unregister_mem_fail)
            echo "unregister_seg,unimport_seg,ummu_free_tid,ummu_ungrant,ummu_ungrant_by_token,obmm_unexport,obmm_unimport,obmm_unpreimport" ;;
        rUB_urma_cqe_error)
            echo "poll_jfc,rearm_jfc,flush_jetty,post_jetty_send_wr,post_jetty_recv_wr,post_jfs_wr" ;;
        rUB_urma_netlink_fail)
            echo "get_tp_list,set_tp_attr,get_tp_attr,get_net_addr_list,modify_tp,uvs_get_topo_info,uvs_get_topo_info_v2,uvs_get_path_set,uvs_lookup_main_ue_eid,uvs_flush_main_ue_eid,umq_get_route_list,umq_user_ctl,umq_cfg_get,umq_bind_info_get" ;;
        rUB_urma_lib_init_fail)
            echo "urma_init,create_context,umq_init,get_device_list,get_device_by_name,get_eid_list" ;;
        rUB_urma_lib_uninit_fail)
            echo "urma_uninit,delete_context,umq_uninit,umq_destroy,umq_unbind" ;;
        rUB_module_load_fail)
            echo "init_module,finit_module" ;;
        rUB_module_unload_fail)
            echo "delete_module" ;;
        rUB_urma_async_event_fail)
            echo "create_jfce,delete_jfce,wait_jfc,ack_jfc,wait_notify,ack_notify,get_async_event,ack_async_event" ;;
        rUB_urma_async_link_fail)
            echo "import_jetty_async,unimport_jetty_async,bind_jetty_async,unbind_jetty_async,advise_jfr_async" ;;
        rUB_urma_alloc_fail)
            echo "alloc_jfc,alloc_jfs,alloc_jfr,alloc_jetty,create_jfce,alloc_token_id,alloc_token_id_ex" ;;
        rUB_urma_opt_fail)
            echo "set_jfc_opt,get_jfc_opt,set_jfs_opt,get_jfs_opt,set_jfr_opt,get_jfr_opt,set_jetty_opt,get_jetty_opt,set_context_opt" ;;
        rUB_urma_query_fail)
            echo "query_jfs,query_jfr,query_jetty,get_rjetty,get_seg_ctx,get_eid_by_ip,get_ip_by_eid" ;;
        rUB_umq_interrupt_fail)
            echo "umq_rearm_interrupt,umq_get_cq_event,umq_interrupt_fd_get,umq_get_async_event,umq_transport_pool_eventfd_get,umq_notify,umq_ack_interrupt,umq_ack_async_event,umq_bind_info_get" ;;
        rUB_umq_dev_route_fail)
            echo "umq_dev_add,umq_get_route_list,umq_dev_info_get,umq_bind_info_get,umq_bind,umq_create,umq_state_set" ;;
        rUB_umq_dfx_fail)
            echo "umq_cfg_get,umq_user_ctl,umq_log_config_set,umq_mempool_state_get,umq_mempool_state_refresh,umq_stats_perf_start,umq_stats_perf_stop,umq_stats_trace_start,umq_stats_trace_stop" ;;
        rUB_umq_pool_resource_fail)
            echo "umq_transport_pool_resource_create,umq_transport_pool_resource_destroy,umq_transport_pool_resource_modify,umq_transport_pool_eventfd_get,umq_mempool_state_get,umq_mempool_state_refresh" ;;
        rUB_umq_state_fail)
            echo "umq_create,umq_state_set,umq_bind,umq_bind_info_get,umq_unbind,umq_destroy" ;;
        rUB_ubsocket_api_fail)
            echo "ubsocket_init,ubsocket_init_options,ubsocket_set_logger,ubsocket_set_log_level,ubsocket_iobuf_allocate,ubsocket_uninit,ubsocket_iobuf_deallocate" ;;
        rUB_urpc_init_fail)
            echo "urpc_init,urpc_uninit,urpc_allocator_register,urpc_allocator_unregister,urpc_log_config_set,urpc_log_config_get,urpc_async_event_get,urpc_async_event_fd_get" ;;
        rUB_urpc_channel_fail)
            echo "urpc_channel_create,urpc_channel_destroy,urpc_channel_cfg_get,urpc_channel_cfg_set,urpc_channel_server_attach,urpc_channel_server_refresh,urpc_channel_server_detach,urpc_server_start" ;;
        rUB_urpc_queue_fail)
            echo "urpc_queue_create,urpc_queue_destroy,urpc_queue_modify,urpc_queue_rx_post" ;;
        rUB_urpc_func_fail)
            echo "urpc_func_register,urpc_func_unregister,urpc_func_call,urpc_func_poll,urpc_func_id_get,urpc_ctrl_msg_cb_register,urpc_perf_recorder_register,urpc_perf_recorder_unregister" ;;
        rUB_urpc_mem_fail)
            echo "urpc_mem_seg_register,urpc_mem_seg_unregister,urpc_mem_seg_remote_access_enable,urpc_mem_seg_remote_access_disable" ;;
        rUB_dlock_init_fail)
            echo "dclient_lib_init,dclient_lib_deinit,dserver_lib_init,dserver_lib_deinit,get_client_debug_stats,clear_client_debug_stats,get_server_debug_stats,clear_server_debug_stats" ;;
        *) return 1 ;;
    esac
}

validate_api_list() {
    for t in $(printf '%s' "$1" | tr ',' ' '); do
        case "$t" in
            create_jetty|delete_jetty|import_jetty|unimport_jetty|bind_jetty|unbind_jetty|create_jfr|delete_jfr|create_jfs|delete_jfs|create_jfc|delete_jfc|urma_init|urma_uninit|create_context|delete_context|modify_jetty|register_seg|unregister_seg|import_seg|unimport_seg|post_jetty_send_wr|post_jetty_recv_wr|post_jfs_wr|poll_jfc|rearm_jfc|flush_jetty|modify_jfc|active_jfc|deactive_jfc|free_jfc|modify_jfs|active_jfs|deactive_jfs|free_jfs|modify_jfr|active_jfr|deactive_jfr|free_jfr|active_jetty|deactive_jetty|free_jetty|delete_jfc_batch|delete_jfs_batch|delete_jfr_batch|delete_jetty_batch|import_jfr|import_jfr_ex|unimport_jfr|import_jetty_ex|bind_jetty_ex|advise_jetty|unadvise_jetty|advise_jfr|advise_jfr_async|unadvise_jfr|get_tpn|modify_tp|get_tp_list|set_tp_attr|get_tp_attr|get_net_addr_list|alloc_token_id|alloc_token_id_ex|free_token_id|create_jetty_grp|delete_jetty_grp|create_notifier|delete_notifier|umq_init|umq_create|umq_destroy|umq_bind|umq_unbind|umq_post|umq_poll|umq_enqueue|umq_dev_add|umq_get_route_list|umq_state_set|umq_transport_pool_resource_create|umq_transport_pool_resource_destroy|umq_mempool_state_get|umq_bind_info_get|umq_get_async_event|umq_cfg_get|umq_user_ctl|umq_uninit|umq_transport_pool_resource_modify|uvs_create_agg_dev|uvs_delete_agg_dev|uvs_get_device_name_by_eid|uvs_set_topo_info|uvs_set_share_topo_info|uvs_insert_main_ue_eid|uvs_insert_main_ue_eid_batch|uvs_delete_main_ue_eid|uvs_lookup_main_ue_eid|uvs_flush_main_ue_eid|uvs_get_topo_info|uvs_get_topo_info_v2|uvs_get_path_set|ummu_allocate_tid|ummu_free_tid|ummu_grant|ummu_ungrant|ummu_ungrant_by_token|obmm_export|obmm_unexport|obmm_export_useraddr|obmm_import|obmm_unimport|obmm_preimport|obmm_unpreimport|obmm_set_ownership|obmm_query_memid_by_pa|obmm_query_pa_by_memid|obmm_switch_begin_import|obmm_switch_begin_export|obmm_switch_end|get_device_list|get_eid_list|get_device_by_name|query_device|delete_module|init_module|finit_module|create_jfce|delete_jfce|alloc_jfc|alloc_jfs|alloc_jfr|alloc_jetty|set_jfc_opt|get_jfc_opt|set_jfs_opt|get_jfs_opt|set_jfr_opt|get_jfr_opt|set_jetty_opt|get_jetty_opt|query_jfs|query_jfr|query_jetty|set_context_opt|get_rjetty|get_seg_ctx|import_jetty_async|unimport_jetty_async|bind_jetty_async|unbind_jetty_async|wait_jfc|ack_jfc|get_async_event|ack_async_event|wait_notify|ack_notify|post_jfr_wr|flush_jfs|get_eid_by_ip|get_ip_by_eid|umq_notify|umq_ack_interrupt|umq_ack_async_event|umq_get_cq_event|umq_rearm_interrupt|umq_interrupt_fd_get|umq_transport_pool_eventfd_get|umq_dev_info_get|umq_mempool_state_refresh|umq_log_config_set|umq_stats_perf_start|umq_stats_perf_stop|umq_stats_trace_start|umq_stats_trace_stop|ubsocket_init|ubsocket_init_options|ubsocket_set_logger|ubsocket_set_log_level|ubsocket_iobuf_allocate|ubsocket_uninit|ubsocket_iobuf_deallocate|urpc_init|urpc_uninit|urpc_allocator_register|urpc_allocator_unregister|urpc_channel_create|urpc_channel_destroy|urpc_channel_cfg_get|urpc_channel_cfg_set|urpc_channel_server_attach|urpc_channel_server_refresh|urpc_channel_server_detach|urpc_server_start|urpc_queue_create|urpc_queue_destroy|urpc_queue_modify|urpc_queue_rx_post|urpc_func_register|urpc_func_unregister|urpc_func_call|urpc_func_poll|urpc_func_id_get|urpc_ctrl_msg_cb_register|urpc_perf_recorder_register|urpc_perf_recorder_unregister|urpc_mem_seg_register|urpc_mem_seg_unregister|urpc_mem_seg_remote_access_enable|urpc_mem_seg_remote_access_disable|urpc_log_config_set|urpc_log_config_get|urpc_async_event_get|urpc_async_event_fd_get|dclient_lib_init|dclient_lib_deinit|dserver_lib_init|dserver_lib_deinit|get_client_debug_stats|clear_client_debug_stats|get_server_debug_stats|clear_server_debug_stats) ;;
            *) echo "unsupported api token: '$t'" >&2; return 1 ;;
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
        [ -n "$uid" ] || { echo "missing DCAT_UID" >&2; exit 1; }
        preset=$(preset_api "$uid") || { echo "unsupported scenario uid: '$uid'" >&2; exit 1; }
        api=${api_override:-$preset}
        [ -n "$cmd" ] || { echo "missing required param: cmd" >&2; exit 1; }
        validate_api_list "$api" || exit 1
        ub_validate_uint "$after" || { echo "invalid after value: '$after'" >&2; exit 1; }
        hook=$(find_hook) || {
            echo "libdcat_urma_hook.so not found (build: cmake --build build --target dcat_urma_hook, or set DCAT_URMA_HOOK_SO)" >&2
            exit 1
        }
        if [ -f "$SIDECAR" ] && kill -0 "$(cat "$SIDECAR" 2>/dev/null)" 2>/dev/null; then
            echo "$uid already active (clean first)" >&2
            exit 1
        fi
        rm -f "$SIDECAR" "$HITS" "$APIFILE" "$APIS"
        printf '%s\n' "$api" > "$APIS"
        SHIM_DIR=""
        case "$uid" in
            rUB_module_load_fail|rUB_module_unload_fail)
                SHIM_DIR="/tmp/dcat-${uid}-bin"
                rm -rf "$SHIM_DIR"
                mkdir -p "$SHIM_DIR"
                if [ "$uid" = "rUB_module_load_fail" ]; then
                    shim_cmds="insmod modprobe"
                else
                    shim_cmds="rmmod modprobe"
                fi
                for c in $shim_cmds; do
                    printf '#!/bin/sh\nprintf "%%s\\n" "%s" >> "%s"\necho "dcat injected %s failure: %s" >&2\nexit 1\n' "$c" "$APIFILE" "$uid" "$c" > "$SHIM_DIR/$c"
                    chmod +x "$SHIM_DIR/$c"
                done
                ;;
        esac
        if [ -n "$SHIM_DIR" ]; then
            PATH="$SHIM_DIR:$PATH" DCAT_URMA_HOOK_API="$api" DCAT_URMA_HOOK_AFTER="$after" \
                DCAT_HOOK_EVENT_FILE="$HITS" \
                LD_PRELOAD="$hook${LD_PRELOAD:+:$LD_PRELOAD}" \
                setsid sh -c "$cmd" > "$LOG" 2>&1 &
        else
            DCAT_URMA_HOOK_API="$api" DCAT_URMA_HOOK_AFTER="$after" \
                DCAT_HOOK_EVENT_FILE="$HITS" \
                LD_PRELOAD="$hook${LD_PRELOAD:+:$LD_PRELOAD}" \
                setsid sh -c "$cmd" > "$LOG" 2>&1 &
        fi
        pid=$!
        printf '%s\n' "$pid" > "$SIDECAR"
        sleep 0.2
        if ! kill -0 "$pid" 2>/dev/null; then
            echo "launched command exited immediately ($uid api=$api); log:" >&2
            tail -5 "$LOG" >&2 2>/dev/null
            rm -f "$SIDECAR" "$HITS" "$APIFILE" "$APIS"
            [ -n "$SHIM_DIR" ] && rm -rf "$SHIM_DIR"
            exit 1
        fi
        echo "started $uid (api=$api after=$after pid=$pid)"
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
        rm -rf "/tmp/dcat-${uid}-bin"
        rm -f "$HITS" "$APIFILE" "$APIS"
        exit 0
        ;;
    query)
        if [ -s "$APIS" ]; then
            preset=$(cat "$APIS")
        else
            preset=$(preset_api "$uid" 2>/dev/null) || { echo "unsupported scenario uid: '$uid'" >&2; exit 1; }
        fi
        if [ -f "$SIDECAR" ]; then
            pid=$(cat "$SIDECAR" 2>/dev/null)
            if [ -n "$pid" ] && kill -0 "$pid" 2>/dev/null; then
                verified=0
                case "$uid" in
                    rUB_module_load_fail|rUB_module_unload_fail)
                        [ -s "$APIFILE" ] && verified=1 ;;
                    *)
                        ub_hits_contains_any "$HITS" "$preset" && verified=1 ;;
                esac
                if [ "$verified" = 1 ]; then
                    echo "FAULT CONFIRMED: $uid active and triggered (pid=$pid)"
                    exit 0
                fi
                echo "FAULT NOT VERIFIED: $uid process alive (pid=$pid) but no injected API triggered yet"
            fi
        fi
        echo "FAULT NOT ACTIVE"
        exit 1
        ;;
    *) echo "unknown op: $DCAT_OP" >&2; exit 1 ;;
esac
