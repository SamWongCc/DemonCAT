# DemonCAT 故障目录

当前共 145 条故障，覆盖 CPU / 内存 / 存储 / 网络 / 进程 / NPU / UB / Docker / 文件系统 / 系统十个模块。

## CPU 模块（5 条）

| UID | 必填参数 | 可选参数 | 说明 |
| --- | --- | --- | --- |
| `rCPU_overload` | cores | load_pct | CPU overload (multi-core burn, pure user-space) |
| `rCPU_core_offline` | cores | — | CPU core offline via sysfs |
| `rCPU_core_hang` | cores | — | CPU core hang (isolating core, migration stop) |
| `rCPU_freq` | cores,freq_mhz | — | CPU frequency limit (cpufreq scaling) |
| `rCPU_quota` | cores,quota_pct | — | CPU core max utilization via cgroup |

## 存储模块（5 条）

| UID | 必填参数 | 可选参数 | 说明 |
| --- | --- | --- | --- |
| `rDISK_write_overload` | device | workers,size_mb | Disk write IO overload (dd writers) |
| `rDISK_part_full` | path | size | Partition fill (dd file creation) |
| `rDISK_inode_exhaust` | path | count | Inode exhaustion (small file creation) |
| `rDISK_io_delay` | device,delay_ms | — | Disk IO delay (device-mapper delay) |
| `rDISK_io_error` | device | — | Disk IO error (device-mapper error) |

## 网络模块（13 条）

| UID | 必填参数 | 可选参数 | 说明 |
| --- | --- | --- | --- |
| `rNET_delay` | iface,delay_ms | — | Network egress delay via tc netem |
| `rNET_loss` | iface,loss_pct | — | Network packet loss (tc netem) |
| `rNET_reorder` | iface,reorder_pct | — | Network packet reorder (tc netem) |
| `rNET_down` | iface | — | NIC down (ip link) |
| `rNET_degrade` | iface | speed_mbps | NIC speed degrade (tc tbf rate-limit) |
| `rNET_port_occupy` | port | protocol | Port occupation (socket holder) |
| `rNET_service_stop` | service | — | Service stop (systemctl) |
| `rNET_link_flap` | iface | cycle_sec,count | Link flap (ip link down/up loop) |
| `rNET_bw_limit` | iface,rate_kbps | — | Bandwidth limit (tc tbf) |
| `rNET_jitter` | iface,delay_ms,jitter_ms | — | Delay + jitter (tc netem) |
| `rNET_tcp_loss` | port | direction | TCP packet loss (iptables DROP) |
| `rNET_conn_exhaust` | target | count | Connection exhaustion (socket flood) |
| `rNET_corrupt` | iface,corrupt_pct | — | Packet corruption (tc netem) |

## 进程模块（5 条）

| UID | 必填参数 | 可选参数 | 说明 |
| --- | --- | --- | --- |
| `rPROC_exit` | pid | — | Process exit (kill -9, irreversible) |
| `rPROC_hang` | pid | — | Process hang (SIGSTOP) |
| `rPROC_zstate` | pid | — | Zombie process (kill target → zombie) |
| `rPROC_fork_bomb` | count | — | Fork bomb (controlled process explosion) |
| `rPROC_fd_exhaust` | — | count | File descriptor exhaustion |

## 内存模块（4 条）

| UID | 必填参数 | 可选参数 | 说明 |
| --- | --- | --- | --- |
| `rMEM_leak` | size_mb | — | Memory leak (progressive allocation) |
| `rMEM_oom` | — | rate_mb | OOM pressure (rapid allocation) |
| `rMEM_fragment` | — | blocks,block_kb | Memory fragmentation (scatter allocation) |
| `rMEM_swap_overload` | size_mb | — | Swap overload (force swapping) |

## 文件系统模块（2 条）

| UID | 必填参数 | 可选参数 | 说明 |
| --- | --- | --- | --- |
| `rFS_file_lock` | path,mode | — | File lock (chmod+chattr+mount --bind: noread/nowrite/norw/nodelete) |
| `rFS_iowait_high` | path | workers | High iowait (parallel dd readers) |

## Docker 模块（2 条）

| UID | 必填参数 | 可选参数 | 说明 |
| --- | --- | --- | --- |
| `rDOCKER_kill` | container | — | Docker container kill |
| `rDOCKER_mem_overload` | container,size | — | Docker container memory overload (stress) |

## NPU 模块（20 条）

| UID | 必填参数 | 可选参数 | 说明 |
| --- | --- | --- | --- |
| `rNPU_link_down` | chip | — | RoCE link down (hccn_tool) |
| `rNPU_ip_change` | chip,address,netmask | — | RoCE IP change |
| `rNPU_gw_change` | chip,gateway | — | RoCE gateway change |
| `rNPU_netdetect_change` | chip,address | — | Netdetect IP change |
| `rNPU_arp` | chip,dev,ip,mac | — | ARP poison (inject adds fake ARP entry, clean deletes it) |
| `rNPU_route` | chip,address,netmask,gateway | — | RoCE route (inject adds route, clean deletes it) |
| `rNPU_iprule` | chip,dir,ip,table | — | ip rule (inject adds rule, clean deletes it) |
| `rNPU_iproute` | chip,ip,ip_mask,table,via,dev | — | ip route (inject adds route, clean deletes it) |
| `rNPU_bw_limit` | chip,bw_limit | — | RoCE bandwidth shaping limit |
| `rNPU_mtu_mismatch` | chip,size | — | RoCE MTU mismatch |
| `rNPU_dscp_tc_change` | chip,dscp,tc | — | DSCP-to-TC mapping change |
| `rNPU_roce_port_change` | chip,port | — | RoCE UDP port change |
| `rNPU_pcie_down` | npu_id | gen | PCIe link speed downgrade (Gen4→Gen1, setpci) |
| `rNPU_aic_load` | chip | load_pct | AICore stress (aclnnMatmul FP16) |
| `rNPU_aicpu_load` | chip | load_pct | AICpu stress (aclnnTopk FP64) |
| `rNPU_aiv_load` | chip | load_pct | AIVector stress (aclnnExp FP16) |
| `rNPU_hbm_load` | chip,size | — | HBM stress (aclrtMalloc+memset) |
| `rNPU_chip_reset` | npu_id | core | NPU chip reset (npu-smi set -t reset, 多芯片卡可能整卡重启) |
| `rNPU_driver_unbind` | chip | — | NPU driver unbind (PCIe unbind, inject-only, needs reboot to recover) |
| `rNPU_pcie_remove` | chip | — | NPU PCIe remove (simulate card loss, inject-only, needs cold boot) |

## 系统模块（2 条）

| UID | 必填参数 | 可选参数 | 说明 |
| --- | --- | --- | --- |
| `rSYS_panic` | — | — | Kernel panic via sysrq 'c' (inject-only, irreversible) |
| `rSYS_poweroff` | mode | — | Machine power off / reboot (inject-only, irreversible; mode=0 reboot, 1 poweroff) |

## UB 模块（87 条）

| UID | 必填参数 | 可选参数 | 说明 |
| --- | --- | --- | --- |
| `rUB_pcie_down` | pci | gen | UB PCIe link speed downgrade (setpci LnkCtl2 + retrain) |
| `rUB_pcie_remove` | pci | — | UB PCIe remove (simulate UB device loss; inject-only) |
| `rUB_driver_unbind` | pci | driver | UB device driver unbind (simulate driver abnormality; inject-only) |
| `rUB_module_unload` | module | — | UB kernel module unload via rmmod (inject-only, whitelisted modules) |
| `rUB_service_stop` | service | — | UB component service stop (systemctl; clean restarts it) |
| `rUB_pcie_reset` | pci | — | UB PCIe function reset (inject-only) |
| `rUB_sriov_numvfs` | pci | numvfs | UB SR-IOV VF count change (default 0 = disable VFs) |
| `rUB_fault_event` | — | — | Inject UBFM test fault event via faultmgr sysfs (UBFM_DEBUG only, inject-only) |
| `rUB_ras_local` | devid,regs | chip,die,body,port,module,sub_module | Inject LocalRAS error via UBFM debug sysfs (UBFM_DEBUG only, inject-only) |
| `rUB_ras_protoc` | devid | chip,die,eid,cna,port | Inject protocol RAS error via UBFM debug sysfs (UBFM_DEBUG only, inject-only) |
| `rUB_ras_notify` | devid | die | Trigger RAS interrupt via UBFM debug sysfs (UBFM_DEBUG only, inject-only) |
| `rUB_obmm_pool_exhaust` | size | node,count | Exhaust OBMM memory export capacity via obmmctl |
| `rUB_urma_eid_del` | dev,idx | — | Delete UB device EID via urma_admin (link/EID failure) |
| `rUB_urma_agg_del` | eid,dev | — | Delete URMA aggregation device via urma_admin (link failure) |
| `rUB_urma_jetty_exhaust` | dev | jettys,eid_idx,port,extra | Exhaust URMA jetty resources via urma_diag holder |
| `rUB_urma_jfr_exhaust` | dev | jettys,eid_idx,port,extra | Exhaust URMA JFR resources via urma_diag holder |
| `rUB_urma_api_fail` | api,cmd | after | Fail selected URMA API calls via LD_PRELOAD hook (dlsym-aware) |
| `rUB_umq_api_fail` | api,cmd | after | Fail selected UMQ API calls via LD_PRELOAD hook (dlsym-aware) |
| `rUB_ummu_api_fail` | api,cmd | after | Fail selected libummu API calls via LD_PRELOAD hook (dlsym-aware) |
| `rUB_obmm_api_fail` | api,cmd | after | Fail selected libobmm API calls via LD_PRELOAD hook (dlsym-aware) |
| `rUB_ubsocket_env` | envs,cmd | — | Launch command with UBSocket env overrides |
| `rUB_obmm_mempool_limit` | limit | node | Limit OBMM memory pool via sysfs max_total |
| `rUB_urma_system_sharing` | kind,mode | — | Toggle urma_admin system dev_sharing/eid_sharing |
| `rUB_urma_eid_mode` | dev,idx,mode | — | Change EID mode (static/dynamic) via urma_admin (inject-only) |
| `rUB_urma_dataplane_fail` | cmd | api,after | URMA data-plane send/recv/poll failure via LD_PRELOAD hook |
| `rUB_umq_dataplane_fail` | cmd | api,after | UMQ data-plane post/poll/enqueue failure via LD_PRELOAD hook |
| `rUB_urma_path_fail` | cmd | api,after | URMA/UVS communication path failure via LD_PRELOAD hook |
| `rUB_urma_auth_fail` | cmd | api,after | URMA import/advise/token auth failure via LD_PRELOAD hook |
| `rUB_urma_ctrlplane_fail` | cmd | api,after | URMA/UMQ/UVS control-plane path failure via LD_PRELOAD hook |
| `rUB_urma_tpn_exchange_fail` | cmd | api,after | URMA TPN exchange/modify failure via LD_PRELOAD hook |
| `rUB_urma_release_fail` | cmd | api,after | Resource release failure via LD_PRELOAD hook |
| `rUB_urma_state_fail` | cmd | api,after | Link establishment / state transition failure via LD_PRELOAD hook |
| `rUB_uvs_init_fail` | cmd | api,after | UVS topology/init EID-table failure via LD_PRELOAD hook |
| `rUB_uvs_api_fail` | api,cmd | after | Fail selected UVS API calls via LD_PRELOAD hook |
| `rUB_urma_link_create_fail` | cmd | api,after | Link creation failure (import/advise/bind/umq_bind) via LD_PRELOAD hook |
| `rUB_urma_link_delete_fail` | cmd | api,after | Link deletion failure (unbind/unimport/unadvise/umq_destroy) via LD_PRELOAD hook |
| `rUB_urma_device_fail` | cmd | api,after | URMA/UVS device lookup/context/agg-dev failure via LD_PRELOAD hook |
| `rUB_urma_tp_exchange_channel_fail` | cmd | api,after | TP info exchange / well-known jetty channel creation failure via LD_PRELOAD hook |
| `rUB_urma_driver_tp_write_fail` | cmd | api,after | Driver/control-plane TP write failure via LD_PRELOAD hook |
| `rUB_urma_jetty_create_fail` | cmd | api,after | Jetty/JFS/JFR/JFC creation failure via LD_PRELOAD hook |
| `rUB_urma_jetty_release_fail` | cmd | api,after | Jetty/JFS/JFR/JFC release failure via LD_PRELOAD hook |
| `rUB_urma_register_mem_fail` | cmd | api,after | Memory/segment registration failure via LD_PRELOAD hook |
| `rUB_urma_unregister_mem_fail` | cmd | api,after | Memory/segment unregistration failure via LD_PRELOAD hook |
| `rUB_urma_cqe_error` | cmd | api,after | CQE/data-plane completion failure via LD_PRELOAD hook |
| `rUB_urma_netlink_fail` | cmd | api,after | Control-plane/netlink path failure via LD_PRELOAD hook |
| `rUB_urma_lib_init_fail` | cmd | api,after | UMDK userspace library init failure via LD_PRELOAD hook |
| `rUB_urma_lib_uninit_fail` | cmd | api,after | UMDK userspace library uninit failure via LD_PRELOAD hook |
| `rUB_module_load_fail` | cmd | api,after | Kernel module load failure (init_module/finit_module) via LD_PRELOAD hook |
| `rUB_module_unload_fail` | cmd | api,after | Kernel module unload failure (delete_module) via LD_PRELOAD hook |
| `rUB_urma_tpn_exhaust` | dev | jettys,eid_idx,port,extra | TPN/TPGN/DA ID exhaustion via urma_diag resource holder |
| `rUB_urma_async_event_fail` | cmd | api,after | URMA async event/interrupt/notify failure via LD_PRELOAD hook |
| `rUB_urma_async_link_fail` | cmd | api,after | URMA async link establish/teardown failure via LD_PRELOAD hook |
| `rUB_urma_alloc_fail` | cmd | api,after | URMA alloc-style resource/event-channel creation failure via LD_PRELOAD hook |
| `rUB_urma_opt_fail` | cmd | api,after | URMA resource/context set/get option failure via LD_PRELOAD hook |
| `rUB_urma_query_fail` | cmd | api,after | URMA query/get_rjetty/get_seg_ctx/ip-eid mapping failure via LD_PRELOAD hook |
| `rUB_umq_interrupt_fail` | cmd | api,after | UMQ interrupt/event/notify failure via LD_PRELOAD hook |
| `rUB_umq_dev_route_fail` | cmd | api,after | UMQ device/route/create-state failure via LD_PRELOAD hook |
| `rUB_umq_dfx_fail` | cmd | api,after | UMQ cfg/log/perf/trace DFX failure via LD_PRELOAD hook |
| `rUB_umq_pool_resource_fail` | cmd | api,after | UMQ transport-pool/mempool resource failure via LD_PRELOAD hook |
| `rUB_umq_state_fail` | cmd | api,after | UMQ create/state/bind/unbind/destroy failure via LD_PRELOAD hook |
| `rUB_ubsocket_api_fail` | cmd | api,after | UBSocket init/uninit/logger/iobuf API failure via LD_PRELOAD hook |
| `rUB_ubsocket_protocol_degrade` | cmd | extra | UBSocket protocol degrade (force tcp) via env preset |
| `rUB_ubsocket_flowctl_off` | cmd | extra | UBSocket flow-control off via env preset |
| `rUB_ubsocket_buf_pool_small` | cmd | extra | UBSocket small buffer pool via env preset |
| `rUB_ubsocket_jetty_pool_small` | cmd | extra | UBSocket small/dedicated jetty pool via env preset |
| `rUB_ubsocket_connect_sync` | cmd | extra | UBSocket connect mode sync / single poll thread via env preset |
| `rUB_ubsocket_poller_low` | cmd | extra | UBSocket low poller depth/batch/in-flight via env preset |
| `rUB_ubsocket_fd_prealloc_off` | cmd | extra | UBSocket disable fd table pre-allocation via env preset |
| `rUB_ubsocket_timeouts` | cmd | extra | UBSocket tight timeouts/cooldown via env preset |
| `rUB_urma_dev_ns` | dev,netns | — | Move URMA device to a netns via urma_admin (inject-only) |
| `rUB_urma_eid_ns` | dev,idx,netns | — | Move URMA EID to a netns via urma_admin (inject-only) |
| `rUB_urma_dev_sl` | dev,sl,priority | — | Change URMA device SL/priority mapping via urma_admin (inject-only) |
| `rUB_urma_main_ue_eid_flush` | — | — | Flush URMA main UE EID table via urma_admin (inject-only) |
| `rUB_urma_main_ue_eid_delete` | eid | — | Delete URMA main UE EID entry via urma_admin (inject-only) |
| `rUB_urpc_init_fail` | cmd | api,after | URPC init/config/async-event/allocator failure via LD_PRELOAD hook |
| `rUB_urpc_channel_fail` | cmd | api,after | URPC channel/server attach/detach failure via LD_PRELOAD hook |
| `rUB_urpc_queue_fail` | cmd | api,after | URPC queue create/destroy/modify/rx_post failure via LD_PRELOAD hook |
| `rUB_urpc_func_fail` | cmd | api,after | URPC function register/call/poll/perf failure via LD_PRELOAD hook |
| `rUB_urpc_mem_fail` | cmd | api,after | URPC memory segment register/remote-access failure via LD_PRELOAD hook |
| `rUB_dlock_init_fail` | cmd | api,after | DLock client/server library init/deinit/start/stop failure via LD_PRELOAD hook |
| `rUB_dlock_client_fail` | cmd | api,after | DLock client init/reinit/deinit/heartbeat failure via LD_PRELOAD hook |
| `rUB_dlock_lock_fail` | cmd | api,after | DLock get/release/lock/unlock/batch lock failure via LD_PRELOAD hook |
| `rUB_urma_diag_bitflip` | dev,server_ip,inject | op,eid_idx,size,iters,port,extra | Inject data-plane bit errors via urma_diag --inject (inject-only) |
| `rUB_pcie_aer` | pci | error_type | Inject PCIe AER error via aer_inject debugfs (inject-only) |
| `rUB_kernel_einj` | error_type | param1,param2,param3,param4 | Inject hardware error via ACPI EINJ debugfs (inject-only) |
| `rUB_ums_agent_stop` | — | — | Stop UMS (USOCK) agent service (clean restarts it) |
| `rUB_ums_agent_auth_fail` | — | uid,gid | Make UMS agent auth uid/gid invalid via sysfs module params |
