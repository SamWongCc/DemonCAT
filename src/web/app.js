/* ============================================================
 * DemonCAT Showcase — app.js
 * 数据驱动渲染:故障目录 / E2E 矩阵 / 模块概览
 * ============================================================ */

"use strict";

/* ----------- 模块定义 ----------- */
const MODULES = [
  { key: "cpu",        name: "CPU",      color: "#3b82f6", icon: "⚙" },
  { key: "storage",    name: "存储",     color: "#f59e0b", icon: "💾" },
  { key: "network",    name: "网络",     color: "#10b981", icon: "🌐" },
  { key: "process",    name: "进程",     color: "#8b5cf6", icon: "⚙" },
  { key: "memory",     name: "内存",     color: "#ec4899", icon: "💾" },
  { key: "filesystem", name: "文件系统", color: "#14b8a6", icon: "📁" },
  { key: "docker",     name: "Docker",   color: "#06b6d4", icon: "🐳" },
  { key: "npu",        name: "NPU",      color: "#ef4444", icon: "🧠" },
  { key: "ub",         name: "UB",       color: "#a855f7", icon: "🔗" },
  { key: "system",     name: "系统",     color: "#6b7280", icon: "🖥" },
];

const MODULE_MAP = Object.fromEntries(MODULES.map(m => [m.key, m]));

/* ----------- 故障目录(145 条, 10 模块, 来自 config/demoncat.conf) ----------- */
// 字段: module, uid, required[], optional[{name, default}], desc
const FAULT_CATALOG = [
  /* CPU 5 */
  { module:"cpu", uid:"rCPU_overload", required:["cores"], optional:[{name:"load_pct",default:"100"}],
    desc:"CPU overload (multi-core burn, pure user-space)" },
  { module:"cpu", uid:"rCPU_core_offline", required:["cores"], optional:[],
    desc:"CPU core offline via sysfs" },
  { module:"cpu", uid:"rCPU_quota", required:["cores","quota_pct"], optional:[],
    desc:"CPU core max utilization via cgroup (1-99%)" },
  { module:"cpu", uid:"rCPU_freq", required:["cores","freq_mhz"], optional:[],
    desc:"CPU scaling_max_freq underclock per core" },
  { module:"cpu", uid:"rCPU_core_hang", required:["cores"], optional:[],
    desc:"CPU core hang (RT-priority busy loop starves normal scheduling)" },

  /* 存储 5 */
  { module:"storage", uid:"rDISK_write_overload", required:["device"],
    optional:[{name:"workers",default:"4"},{name:"size_mb",default:"200"}],
    desc:"Disk write IO overload (dd writers)" },
  { module:"storage", uid:"rDISK_part_full", required:["path"],
    optional:[{name:"size",default:""}],
    desc:"Partition fill (fallocate/dd a large file in path)" },
  { module:"storage", uid:"rDISK_inode_exhaust", required:["path"],
    optional:[{name:"count",default:""}],
    desc:"Partition inode exhaustion (many tiny files)" },
  { module:"storage", uid:"rDISK_io_delay", required:["device","delay_ms"], optional:[],
    desc:"Disk IO delay (device-mapper delay target)" },
  { module:"storage", uid:"rDISK_io_error", required:["device"], optional:[],
    desc:"Disk IO error (device-mapper error target)" },

  /* 网络 13 */
  { module:"network", uid:"rNET_delay", required:["iface","delay_ms"], optional:[],
    desc:"Network egress delay via tc netem" },
  { module:"network", uid:"rNET_loss", required:["iface","loss_pct"], optional:[],
    desc:"Network packet loss (tc netem)" },
  { module:"network", uid:"rNET_reorder", required:["iface","reorder_pct"], optional:[],
    desc:"Network packet reorder (tc netem)" },
  { module:"network", uid:"rNET_down", required:["iface"], optional:[],
    desc:"NIC down (ip link)" },
  { module:"network", uid:"rNET_degrade", required:["iface"],
    optional:[{name:"speed_mbps",default:"10"}],
    desc:"NIC speed degrade (tc tbf rate-limit)" },
  { module:"network", uid:"rNET_port_occupy", required:["port"],
    optional:[{name:"protocol",default:"tcp"}],
    desc:"Port occupation (socket holder)" },
  { module:"network", uid:"rNET_service_stop", required:["service"], optional:[],
    desc:"Service stop (systemctl)" },
  { module:"network", uid:"rNET_link_flap", required:["iface"],
    optional:[{name:"cycle_sec",default:"2"},{name:"count",default:"10"}],
    desc:"Link flap (ip link down/up loop)" },
  { module:"network", uid:"rNET_bw_limit", required:["iface","rate_kbps"], optional:[],
    desc:"Bandwidth limit (tc tbf)" },
  { module:"network", uid:"rNET_jitter", required:["iface","delay_ms","jitter_ms"], optional:[],
    desc:"Delay + jitter (tc netem)" },
  { module:"network", uid:"rNET_tcp_loss", required:["port"],
    optional:[{name:"direction",default:"both"}],
    desc:"TCP packet loss (iptables DROP)" },
  { module:"network", uid:"rNET_corrupt", required:["iface","corrupt_pct"], optional:[],
    desc:"Network packet corruption (tc netem corrupt)" },
  { module:"network", uid:"rNET_conn_exhaust", required:["target"],
    optional:[{name:"count",default:""}],
    desc:"Connection exhaustion (hold N outbound TCP connections)" },

  /* 进程 5 */
  { module:"process", uid:"rPROC_exit", required:["pid"], optional:[],
    desc:"Process exit (kill -9, irreversible)" },
  { module:"process", uid:"rPROC_hang", required:["pid"], optional:[],
    desc:"Process hang (SIGSTOP)" },
  { module:"process", uid:"rPROC_zstate", required:["pid"], optional:[],
    desc:"Zombie process (kill target → zombie, clean kills parent to reap)" },
  { module:"process", uid:"rPROC_fork_bomb", required:["count"], optional:[],
    desc:"Process count flood (controlled fork bomb)" },
  { module:"process", uid:"rPROC_fd_exhaust", required:[],
    optional:[{name:"count",default:""}],
    desc:"Per-process fd exhaustion (open to RLIMIT_NOFILE)" },

  /* 内存 4 */
  { module:"memory", uid:"rMEM_leak", required:["size_mb"], optional:[],
    desc:"Memory leak (hold size_mb)" },
  { module:"memory", uid:"rMEM_oom", required:[],
    optional:[{name:"rate_mb",default:""}],
    desc:"Memory OOM (unbounded allocation until OOM killer)" },
  { module:"memory", uid:"rMEM_fragment", required:[],
    optional:[{name:"blocks",default:""},{name:"block_kb",default:""}],
    desc:"Memory fragmentation (alloc N blocks, free every other)" },
  { module:"memory", uid:"rMEM_swap_overload", required:["size_mb"], optional:[],
    desc:"Swap overload (allocate > free RAM, force swap-out)" },

  /* 文件系统 2 */
  { module:"filesystem", uid:"rFS_file_lock", required:["path","mode"], optional:[],
    desc:"File lock (noread/nowrite/norw/nodelete via chmod/chattr/mount)" },
  { module:"filesystem", uid:"rFS_iowait_high", required:["path"],
    optional:[{name:"workers",default:"4"}],
    desc:"High iowait on a mount point (multi-worker small-block sync dd into path)" },

  /* Docker 2 */
  { module:"docker", uid:"rDOCKER_kill", required:["container"], optional:[],
    desc:"Kill (stop) a docker container; clean restarts it" },
  { module:"docker", uid:"rDOCKER_mem_overload", required:["container","size"], optional:[],
    desc:"Container memory overload (allocate size inside container; supports M/G)" },

  /* NPU 20 */
  { module:"npu", uid:"rNPU_link_down", required:["chip"], optional:[],
    desc:"RoCE link down (hccn_tool -cfg recovery)" },
  { module:"npu", uid:"rNPU_ip_change", required:["chip","address","netmask"], optional:[],
    desc:"RoCE IP change" },
  { module:"npu", uid:"rNPU_gw_change", required:["chip","gateway"], optional:[],
    desc:"RoCE gateway change" },
  { module:"npu", uid:"rNPU_netdetect_change", required:["chip","address"], optional:[],
    desc:"Netdetect IP change" },
  { module:"npu", uid:"rNPU_arp", required:["chip","dev","ip","mac"], optional:[],
    desc:"ARP entry poisoning (inject=add, clean=del)" },
  { module:"npu", uid:"rNPU_route", required:["chip","address","netmask","gateway"], optional:[],
    desc:"RoCE route poisoning (inject=add, clean=del)" },
  { module:"npu", uid:"rNPU_iprule", required:["chip","dir","ip","table"], optional:[],
    desc:"ip rule poisoning (inject=add, clean=del)" },
  { module:"npu", uid:"rNPU_iproute", required:["chip","ip","ip_mask","table","via","dev"], optional:[],
    desc:"ip route poisoning (inject=add, clean=del)" },
  { module:"npu", uid:"rNPU_bw_limit", required:["chip","bw_limit"], optional:[],
    desc:"RoCE bandwidth shaping limit" },
  { module:"npu", uid:"rNPU_mtu_mismatch", required:["chip","size"], optional:[],
    desc:"RoCE MTU mismatch" },
  { module:"npu", uid:"rNPU_dscp_tc_change", required:["chip","dscp","tc"], optional:[],
    desc:"DSCP-to-TC mapping change" },
  { module:"npu", uid:"rNPU_roce_port_change", required:["chip","port"], optional:[],
    desc:"RoCE UDP port change" },
  { module:"npu", uid:"rNPU_pcie_down", required:["npu_id"],
    optional:[{name:"gen",default:""}],
    desc:"NPU PCIe link speed downgrade (Gen4->Gen1, setpci)" },
  { module:"npu", uid:"rNPU_aic_load", required:["chip"],
    optional:[{name:"load_pct",default:"100"}],
    desc:"NPU AICore stress (aclnnMatmul FP16)" },
  { module:"npu", uid:"rNPU_aicpu_load", required:["chip"],
    optional:[{name:"load_pct",default:"100"}],
    desc:"NPU AICpu stress (aclnnTopk FP64)" },
  { module:"npu", uid:"rNPU_aiv_load", required:["chip"],
    optional:[{name:"load_pct",default:"100"}],
    desc:"NPU AIVector stress (aclnnExp FP16)" },
  { module:"npu", uid:"rNPU_hbm_load", required:["chip","size"], optional:[],
    desc:"NPU HBM memory stress" },
  { module:"npu", uid:"rNPU_chip_reset", required:["npu_id"],
    optional:[{name:"core",default:""}],
    desc:"NPU chip reset via npu-smi (service disruption)" },
  { module:"npu", uid:"rNPU_driver_unbind", required:["chip"], optional:[],
    desc:"NPU driver unbind (simulate driver abnormality)" },
  { module:"npu", uid:"rNPU_pcie_remove", required:["chip"], optional:[],
    desc:"NPU PCIe remove (simulate NPU card loss)" },

  /* UB 5 */
  { module:"ub", uid:"rUB_pcie_down", required:["pci"], optional:[{name:"gen",default:"1"}],
    desc:"UB PCIe link speed downgrade (setpci LnkCtl2 + retrain)" },
  { module:"ub", uid:"rUB_pcie_remove", required:["pci"], optional:[],
    desc:"UB PCIe remove (simulate UB device loss; inject-only)" },
  { module:"ub", uid:"rUB_driver_unbind", required:["pci"], optional:[{name:"driver",default:""}],
    desc:"UB device driver unbind (simulate driver abnormality; inject-only)" },
  { module:"ub", uid:"rUB_module_unload", required:["module"], optional:[],
    desc:"UB kernel module unload via rmmod (inject-only, whitelisted modules)" },
  { module:"ub", uid:"rUB_service_stop", required:["service"], optional:[],
    desc:"UB component service stop (systemctl; clean restarts it)" },
  { module:"ub", uid:"rUB_pcie_reset", required:["pci"], optional:[],
    desc:"UB PCIe function reset (inject-only)" },
  { module:"ub", uid:"rUB_sriov_numvfs", required:["pci"], optional:[{name:"numvfs",default:"0"}],
    desc:"UB SR-IOV VF count change (default 0 = disable VFs)" },
  { module:"ub", uid:"rUB_fault_event", required:[], optional:[],
    desc:"Inject UBFM test fault event via faultmgr sysfs (UBFM_DEBUG only, inject-only)" },
  { module:"ub", uid:"rUB_ras_local", required:["devid","regs"],
    optional:[{name:"chip",default:"0"},{name:"die",default:"0"},{name:"body",default:"0"},{name:"port",default:"0"},{name:"module",default:"0"},{name:"sub_module",default:"0"}],
    desc:"Inject LocalRAS error via UBFM debug sysfs (UBFM_DEBUG only, inject-only)" },
  { module:"ub", uid:"rUB_ras_protoc", required:["devid"],
    optional:[{name:"chip",default:"0"},{name:"die",default:"0"},{name:"eid",default:"0"},{name:"cna",default:"0"},{name:"port",default:"0"}],
    desc:"Inject protocol RAS error via UBFM debug sysfs (UBFM_DEBUG only, inject-only)" },
  { module:"ub", uid:"rUB_ras_notify", required:["devid"], optional:[{name:"die",default:"0"}],
    desc:"Trigger RAS interrupt via UBFM debug sysfs (UBFM_DEBUG only, inject-only)" },
  { module:"ub", uid:"rUB_obmm_pool_exhaust", required:["size"],
    optional:[{name:"node",default:"0"},{name:"count",default:"1"}],
    desc:"Exhaust OBMM memory export capacity via obmmctl" },
  { module:"ub", uid:"rUB_urma_eid_del", required:["dev","idx"], optional:[],
    desc:"Delete UB device EID via urma_admin (link/EID failure)" },
  { module:"ub", uid:"rUB_urma_agg_del", required:["eid","dev"], optional:[],
    desc:"Delete URMA aggregation device via urma_admin (link failure)" },
  { module:"ub", uid:"rUB_urma_jetty_exhaust", required:["dev"],
    optional:[{name:"jettys",default:"1024"},{name:"eid_idx",default:"0"},{name:"port",default:""},{name:"extra",default:""}],
    desc:"Exhaust URMA jetty resources via urma_diag holder" },
  { module:"ub", uid:"rUB_urma_jfr_exhaust", required:["dev"],
    optional:[{name:"jettys",default:"1024"},{name:"eid_idx",default:"0"},{name:"port",default:""},{name:"extra",default:""}],
    desc:"Exhaust URMA JFR resources via urma_diag holder" },
  { module:"ub", uid:"rUB_urma_api_fail", required:["api","cmd"],
    optional:[{name:"after",default:"0"}],
    desc:"Fail selected URMA API calls via LD_PRELOAD hook (dlsym-aware)" },
  { module:"ub", uid:"rUB_umq_api_fail", required:["api","cmd"],
    optional:[{name:"after",default:"0"}],
    desc:"Fail selected UMQ API calls via LD_PRELOAD hook (dlsym-aware)" },
  { module:"ub", uid:"rUB_ummu_api_fail", required:["api","cmd"],
    optional:[{name:"after",default:"0"}],
    desc:"Fail selected libummu API calls via LD_PRELOAD hook (dlsym-aware)" },
  { module:"ub", uid:"rUB_obmm_api_fail", required:["api","cmd"],
    optional:[{name:"after",default:"0"}],
    desc:"Fail selected libobmm API calls via LD_PRELOAD hook (dlsym-aware)" },
  { module:"ub", uid:"rUB_ubsocket_env", required:["envs","cmd"], optional:[],
    desc:"Launch command with UBSocket env overrides (protocol/flow/pool/concurrency)" },
  { module:"ub", uid:"rUB_obmm_mempool_limit", required:["limit"],
    optional:[{name:"node",default:"0"}],
    desc:"Limit OBMM memory pool via sysfs max_total" },
  { module:"ub", uid:"rUB_urma_system_sharing", required:["kind","mode"], optional:[],
    desc:"Toggle urma_admin system dev_sharing/eid_sharing" },
  { module:"ub", uid:"rUB_urma_eid_mode", required:["dev","idx","mode"], optional:[],
    desc:"Change EID mode (static/dynamic) via urma_admin (inject-only)" },
  { module:"ub", uid:"rUB_urma_dataplane_fail", required:["cmd"], optional:[{name:"api",default:""},{name:"after",default:"0"}],
    desc:"URMA data-plane send/recv/poll failure via LD_PRELOAD hook" },
  { module:"ub", uid:"rUB_umq_dataplane_fail", required:["cmd"], optional:[{name:"api",default:""},{name:"after",default:"0"}],
    desc:"UMQ data-plane post/poll/enqueue failure via LD_PRELOAD hook" },
  { module:"ub", uid:"rUB_urma_path_fail", required:["cmd"], optional:[{name:"api",default:""},{name:"after",default:"0"}],
    desc:"URMA/UVS communication path failure via LD_PRELOAD hook" },
  { module:"ub", uid:"rUB_urma_auth_fail", required:["cmd"], optional:[{name:"api",default:""},{name:"after",default:"0"}],
    desc:"URMA import/advise/token auth failure via LD_PRELOAD hook" },
  { module:"ub", uid:"rUB_urma_ctrlplane_fail", required:["cmd"], optional:[{name:"api",default:""},{name:"after",default:"0"}],
    desc:"URMA/UMQ/UVS control-plane path failure via LD_PRELOAD hook" },
  { module:"ub", uid:"rUB_urma_tpn_exchange_fail", required:["cmd"], optional:[{name:"api",default:""},{name:"after",default:"0"}],
    desc:"URMA TPN exchange/modify failure via LD_PRELOAD hook" },
  { module:"ub", uid:"rUB_urma_release_fail", required:["cmd"], optional:[{name:"api",default:""},{name:"after",default:"0"}],
    desc:"Resource release failure via LD_PRELOAD hook" },
  { module:"ub", uid:"rUB_urma_state_fail", required:["cmd"], optional:[{name:"api",default:""},{name:"after",default:"0"}],
    desc:"Link establishment / state transition failure via LD_PRELOAD hook" },
  { module:"ub", uid:"rUB_uvs_init_fail", required:["cmd"], optional:[{name:"api",default:""},{name:"after",default:"0"}],
    desc:"UVS topology/init EID-table failure via LD_PRELOAD hook" },
  { module:"ub", uid:"rUB_uvs_api_fail", required:["api","cmd"], optional:[{name:"after",default:"0"}],
    desc:"Fail selected UVS API calls via LD_PRELOAD hook" },
  { module:"ub", uid:"rUB_urma_link_create_fail", required:["cmd"], optional:[{name:"api",default:""},{name:"after",default:"0"}],
    desc:"Link creation failure (import/advise/bind/umq_bind) via LD_PRELOAD hook" },
  { module:"ub", uid:"rUB_urma_link_delete_fail", required:["cmd"], optional:[{name:"api",default:""},{name:"after",default:"0"}],
    desc:"Link deletion failure (unbind/unimport/unadvise/umq_destroy) via LD_PRELOAD hook" },
  { module:"ub", uid:"rUB_urma_device_fail", required:["cmd"], optional:[{name:"api",default:""},{name:"after",default:"0"}],
    desc:"URMA/UVS device lookup/context/agg-dev failure via LD_PRELOAD hook" },
  { module:"ub", uid:"rUB_urma_tp_exchange_channel_fail", required:["cmd"], optional:[{name:"api",default:""},{name:"after",default:"0"}],
    desc:"TP info exchange / well-known jetty channel creation failure via LD_PRELOAD hook" },
  { module:"ub", uid:"rUB_urma_driver_tp_write_fail", required:["cmd"], optional:[{name:"api",default:""},{name:"after",default:"0"}],
    desc:"Driver/control-plane TP write failure via LD_PRELOAD hook" },
  { module:"ub", uid:"rUB_urma_jetty_create_fail", required:["cmd"], optional:[{name:"api",default:""},{name:"after",default:"0"}],
    desc:"Jetty/JFS/JFR/JFC creation failure via LD_PRELOAD hook" },
  { module:"ub", uid:"rUB_urma_jetty_release_fail", required:["cmd"], optional:[{name:"api",default:""},{name:"after",default:"0"}],
    desc:"Jetty/JFS/JFR/JFC release failure via LD_PRELOAD hook" },
  { module:"ub", uid:"rUB_urma_register_mem_fail", required:["cmd"], optional:[{name:"api",default:""},{name:"after",default:"0"}],
    desc:"Memory/segment registration failure via LD_PRELOAD hook" },
  { module:"ub", uid:"rUB_urma_unregister_mem_fail", required:["cmd"], optional:[{name:"api",default:""},{name:"after",default:"0"}],
    desc:"Memory/segment unregistration failure via LD_PRELOAD hook" },
  { module:"ub", uid:"rUB_urma_cqe_error", required:["cmd"], optional:[{name:"api",default:""},{name:"after",default:"0"}],
    desc:"CQE/data-plane completion failure via LD_PRELOAD hook" },
  { module:"ub", uid:"rUB_urma_netlink_fail", required:["cmd"], optional:[{name:"api",default:""},{name:"after",default:"0"}],
    desc:"Control-plane/netlink path failure via LD_PRELOAD hook" },
  { module:"ub", uid:"rUB_urma_lib_init_fail", required:["cmd"], optional:[{name:"api",default:""},{name:"after",default:"0"}],
    desc:"UMDK userspace library init failure via LD_PRELOAD hook" },
  { module:"ub", uid:"rUB_urma_lib_uninit_fail", required:["cmd"], optional:[{name:"api",default:""},{name:"after",default:"0"}],
    desc:"UMDK userspace library uninit failure via LD_PRELOAD hook" },
  { module:"ub", uid:"rUB_module_load_fail", required:["cmd"], optional:[{name:"api",default:""},{name:"after",default:"0"}],
    desc:"Kernel module load failure (init_module/finit_module) via LD_PRELOAD hook" },
  { module:"ub", uid:"rUB_module_unload_fail", required:["cmd"], optional:[{name:"api",default:""},{name:"after",default:"0"}],
    desc:"Kernel module unload failure (delete_module) via LD_PRELOAD hook" },
  { module:"ub", uid:"rUB_urma_tpn_exhaust", required:["dev"],
    optional:[{name:"jettys",default:"1024"},{name:"eid_idx",default:"0"},{name:"port",default:""},{name:"extra",default:""}],
    desc:"TPN/TPGN/DA ID exhaustion via urma_diag resource holder" },
  { module:"ub", uid:"rUB_urma_async_event_fail", required:["cmd"], optional:[{name:"api",default:""},{name:"after",default:"0"}],
    desc:"URMA async event/interrupt/notify failure via LD_PRELOAD hook" },
  { module:"ub", uid:"rUB_urma_async_link_fail", required:["cmd"], optional:[{name:"api",default:""},{name:"after",default:"0"}],
    desc:"URMA async link establish/teardown failure via LD_PRELOAD hook" },
  { module:"ub", uid:"rUB_urma_alloc_fail", required:["cmd"], optional:[{name:"api",default:""},{name:"after",default:"0"}],
    desc:"URMA alloc-style resource/event-channel creation failure via LD_PRELOAD hook" },
  { module:"ub", uid:"rUB_urma_opt_fail", required:["cmd"], optional:[{name:"api",default:""},{name:"after",default:"0"}],
    desc:"URMA resource/context set/get option failure via LD_PRELOAD hook" },
  { module:"ub", uid:"rUB_urma_query_fail", required:["cmd"], optional:[{name:"api",default:""},{name:"after",default:"0"}],
    desc:"URMA query/get_rjetty/get_seg_ctx/ip-eid mapping failure via LD_PRELOAD hook" },
  { module:"ub", uid:"rUB_umq_interrupt_fail", required:["cmd"], optional:[{name:"api",default:""},{name:"after",default:"0"}],
    desc:"UMQ interrupt/event/notify failure via LD_PRELOAD hook" },
  { module:"ub", uid:"rUB_umq_dev_route_fail", required:["cmd"], optional:[{name:"api",default:""},{name:"after",default:"0"}],
    desc:"UMQ device/route/create-state failure via LD_PRELOAD hook" },
  { module:"ub", uid:"rUB_umq_dfx_fail", required:["cmd"], optional:[{name:"api",default:""},{name:"after",default:"0"}],
    desc:"UMQ cfg/log/perf/trace DFX failure via LD_PRELOAD hook" },
  { module:"ub", uid:"rUB_umq_pool_resource_fail", required:["cmd"], optional:[{name:"api",default:""},{name:"after",default:"0"}],
    desc:"UMQ transport-pool/mempool resource failure via LD_PRELOAD hook" },
  { module:"ub", uid:"rUB_umq_state_fail", required:["cmd"], optional:[{name:"api",default:""},{name:"after",default:"0"}],
    desc:"UMQ create/state/bind/unbind/destroy failure via LD_PRELOAD hook" },
  { module:"ub", uid:"rUB_ubsocket_api_fail", required:["cmd"], optional:[{name:"api",default:""},{name:"after",default:"0"}],
    desc:"UBSocket init/uninit/logger/iobuf API failure via LD_PRELOAD hook" },
  { module:"ub", uid:"rUB_ubsocket_protocol_degrade", required:["cmd"], optional:[{name:"extra",default:""}],
    desc:"UBSocket protocol degrade (force tcp) via env preset" },
  { module:"ub", uid:"rUB_ubsocket_flowctl_off", required:["cmd"], optional:[{name:"extra",default:""}],
    desc:"UBSocket flow-control off via env preset" },
  { module:"ub", uid:"rUB_ubsocket_buf_pool_small", required:["cmd"], optional:[{name:"extra",default:""}],
    desc:"UBSocket small buffer pool via env preset" },
  { module:"ub", uid:"rUB_ubsocket_jetty_pool_small", required:["cmd"], optional:[{name:"extra",default:""}],
    desc:"UBSocket small/dedicated jetty pool via env preset" },
  { module:"ub", uid:"rUB_ubsocket_connect_sync", required:["cmd"], optional:[{name:"extra",default:""}],
    desc:"UBSocket connect mode sync / single poll thread via env preset" },
  { module:"ub", uid:"rUB_ubsocket_poller_low", required:["cmd"], optional:[{name:"extra",default:""}],
    desc:"UBSocket low poller depth/batch/in-flight via env preset" },
  { module:"ub", uid:"rUB_ubsocket_fd_prealloc_off", required:["cmd"], optional:[{name:"extra",default:""}],
    desc:"UBSocket disable fd table pre-allocation via env preset" },
  { module:"ub", uid:"rUB_ubsocket_timeouts", required:["cmd"], optional:[{name:"extra",default:""}],
    desc:"UBSocket tight timeouts/cooldown via env preset" },
  { module:"ub", uid:"rUB_urma_dev_ns", required:["dev","netns"], optional:[],
    desc:"Move URMA device to a netns via urma_admin (inject-only)" },
  { module:"ub", uid:"rUB_urma_eid_ns", required:["dev","idx","netns"], optional:[],
    desc:"Move URMA EID to a netns via urma_admin (inject-only)" },
  { module:"ub", uid:"rUB_urma_dev_sl", required:["dev","sl","priority"], optional:[],
    desc:"Change URMA device SL/priority mapping via urma_admin (inject-only)" },
  { module:"ub", uid:"rUB_urma_main_ue_eid_flush", required:[], optional:[],
    desc:"Flush URMA main UE EID table via urma_admin (inject-only)" },
  { module:"ub", uid:"rUB_urma_main_ue_eid_delete", required:["eid"], optional:[],
    desc:"Delete URMA main UE EID entry via urma_admin (inject-only)" },
  { module:"ub", uid:"rUB_urpc_init_fail", required:["cmd"], optional:[{name:"api",default:""},{name:"after",default:"0"}],
    desc:"URPC init/config/async-event/allocator failure via LD_PRELOAD hook" },
  { module:"ub", uid:"rUB_urpc_channel_fail", required:["cmd"], optional:[{name:"api",default:""},{name:"after",default:"0"}],
    desc:"URPC channel/server attach/detach failure via LD_PRELOAD hook" },
  { module:"ub", uid:"rUB_urpc_queue_fail", required:["cmd"], optional:[{name:"api",default:""},{name:"after",default:"0"}],
    desc:"URPC queue create/destroy/modify/rx_post failure via LD_PRELOAD hook" },
  { module:"ub", uid:"rUB_urpc_func_fail", required:["cmd"], optional:[{name:"api",default:""},{name:"after",default:"0"}],
    desc:"URPC function register/call/poll/perf failure via LD_PRELOAD hook" },
  { module:"ub", uid:"rUB_urpc_mem_fail", required:["cmd"], optional:[{name:"api",default:""},{name:"after",default:"0"}],
    desc:"URPC memory segment register/remote-access failure via LD_PRELOAD hook" },
  { module:"ub", uid:"rUB_dlock_init_fail", required:["cmd"], optional:[{name:"api",default:""},{name:"after",default:"0"}],
    desc:"DLock client/server library init/deinit/start/stop failure via LD_PRELOAD hook" },
  { module:"ub", uid:"rUB_dlock_client_fail", required:["cmd"], optional:[{name:"api",default:""},{name:"after",default:"0"}],
    desc:"DLock client init/reinit/deinit/heartbeat failure via LD_PRELOAD hook" },
  { module:"ub", uid:"rUB_dlock_lock_fail", required:["cmd"], optional:[{name:"api",default:""},{name:"after",default:"0"}],
    desc:"DLock get/release/lock/unlock/batch lock failure via LD_PRELOAD hook" },
  { module:"ub", uid:"rUB_urma_diag_bitflip", required:["dev","server_ip","inject"],
    optional:[{name:"op",default:"write"},{name:"eid_idx",default:"0"},{name:"size",default:"16M"},{name:"iters",default:"1"},{name:"port",default:""},{name:"extra",default:""}],
    desc:"Inject data-plane bit errors via urma_diag --inject (requires DIAG_ENABLE_INJECT build; inject-only)" },
  { module:"ub", uid:"rUB_pcie_aer", required:["pci"], optional:[{name:"error_type",default:"1"}],
    desc:"Inject PCIe AER error via aer_inject debugfs (inject-only)" },
  { module:"ub", uid:"rUB_kernel_einj", required:["error_type"], optional:[{name:"param1",default:""},{name:"param2",default:""},{name:"param3",default:""},{name:"param4",default:""}],
    desc:"Inject hardware error via ACPI EINJ debugfs (inject-only)" },
  { module:"ub", uid:"rUB_ums_agent_stop", required:[], optional:[],
    desc:"Stop UMS (USOCK) agent service (clean restarts it)" },
  { module:"ub", uid:"rUB_ums_agent_auth_fail", required:[], optional:[{name:"uid",default:"0"},{name:"gid",default:"0"}],
    desc:"Make UMS agent auth uid/gid invalid via sysfs module params" },

  /* 系统 2 */
  { module:"system", uid:"rSYS_panic", required:[], optional:[],
    desc:"Kernel panic via sysrq 'c' (inject-only, irreversible)" },
  { module:"system", uid:"rSYS_poweroff", required:["mode"], optional:[],
    desc:"Machine power off / reboot (inject-only, irreversible; mode=0 reboot, 1 poweroff)" },
];

/* ============================================================
 * 渲染:故障目录
 * ============================================================ */
let currentModule = "all";
let currentQuery = "";

function renderCatalogTabs() {
  const tabs = document.getElementById("catalogTabs");
  const counts = { all: FAULT_CATALOG.length };
  for (const m of MODULES) {
    counts[m.key] = FAULT_CATALOG.filter(f => f.module === m.key).length;
  }
  const allTabs = [
    { key:"all", name:"全部", color:"#6b7280" },
    ...MODULES.map(m => ({ key:m.key, name:m.name, color:m.color }))
  ];
  tabs.innerHTML = allTabs.map(t => `
    <button class="tab ${t.key === currentModule ? "active" : ""}" data-module="${t.key}">
      <span class="tab-dot" style="background:${t.color}"></span>
      ${t.name}
      <span class="tab-count">${counts[t.key]}</span>
    </button>
  `).join("");
  tabs.querySelectorAll(".tab").forEach(btn => {
    btn.addEventListener("click", () => {
      currentModule = btn.dataset.module;
      renderCatalogTabs();
      renderCatalog();
    });
  });
}

function renderCatalog() {
  const table = document.getElementById("catalogTable");
  const empty = document.getElementById("catalogEmpty");
  const countEl = document.getElementById("catalogCount");

  let filtered = FAULT_CATALOG.slice();
  if (currentModule !== "all") {
    filtered = filtered.filter(f => f.module === currentModule);
  }
  if (currentQuery) {
    const q = currentQuery.toLowerCase();
    filtered = filtered.filter(f =>
      f.uid.toLowerCase().includes(q) ||
      f.desc.toLowerCase().includes(q) ||
      f.module.toLowerCase().includes(q) ||
      f.required.some(p => p.toLowerCase().includes(q)) ||
      (f.optional || []).some(p => p.name.toLowerCase().includes(q))
    );
  }

  countEl.textContent = `显示 ${filtered.length} / ${FAULT_CATALOG.length} 条`;

  if (filtered.length === 0) {
    table.innerHTML = "";
    empty.hidden = false;
    return;
  }
  empty.hidden = true;

  table.innerHTML = `
    <thead>
      <tr>
        <th>UID</th>
        <th>必填</th>
        <th>可选</th>
        <th>说明</th>
        <th></th>
      </tr>
    </thead>
    <tbody>
      ${filtered.map(f => {
        const m = MODULE_MAP[f.module];
        const reqHtml = f.required.length ? f.required.map(p => `<span class="param-required">${p}</span>`).join(" ") : "—";
        const optHtml = (f.optional && f.optional.length)
          ? f.optional.map(p => `<span class="param-optional">${p.name}=${p.default}</span>`).join(" ")
          : "—";
        return `
          <tr data-uid="${f.uid}">
            <td class="uid-cell"><span class="mod-dot" style="background:${m.color}"></span>${f.uid}</td>
            <td class="param-cell">${reqHtml}</td>
            <td class="param-cell">${optHtml}</td>
            <td class="desc-cell">${f.desc}${f.cleanup ? ` <span class="cleanup-tag">[${f.cleanup}]</span>` : ""}</td>
            <td class="row-action"><button data-uid="${f.uid}" class="cmd-trigger">构造命令</button></td>
          </tr>
        `;
      }).join("")}
    </tbody>
  `;

  // 行点击打开命令构造器
  table.querySelectorAll("tr[data-uid]").forEach(tr => {
    tr.addEventListener("click", (e) => {
      if (e.target.classList.contains("copy-btn")) return;
      openCmdBuilder(tr.dataset.uid);
    });
  });
}

/* 参数中文提示(命令构造器用;未列出的参数只显示参数名) */
const PARAM_HINTS = {
  cores: "CPU 核心编号,如 0,1 或 0-3",
  device: "磁盘设备,如 /dev/sda 或 sda",
  workers: "并发 worker 数(默认 4)",
  size_mb: "单次写入大小 MB(默认 200)",
  iface: "网卡名,如 eth0 / enp3s0",
  delay_ms: "延迟毫秒数,如 100",
  loss_pct: "丢包率 %,如 5",
  reorder_pct: "乱序率 %,如 10",
  speed_mbps: "限速 Mbps,如 10",
  protocol: "协议:tcp / udp",
  port: "端口号,如 8080",
  service: "服务名,如 nginx",
  cycle_sec: "闪断周期秒,如 2",
  count: "闪断次数,如 10",
  rate_kbps: "限速 kbps,如 1000",
  jitter_ms: "抖动毫秒,如 20",
  direction: "方向:in / out / both",
  pid: "进程 PID,如 1234",
  chip: "NPU 芯片编号,如 0 / 1",
  address: "IP 地址,如 192.168.1.10",
  netmask: "子网掩码,如 255.255.255.0",
  gateway: "网关 IP,如 192.168.1.1",
  dev: "网卡设备名,如 eth0",
  ip: "IP 地址",
  mac: "MAC 地址,如 aa:bb:cc:dd:ee:ff",
  dir: "方向:in / out",
  table: "路由表编号,如 100",
  ip_mask: "IP/掩码,如 192.168.1.0/24",
  via: "下一跳 IP,如 192.168.1.1",
  bw_limit: "带宽上限,如 100",
  size: "大小(依故障而定,如 MTU 1500 / 内存 1G)",
  dscp: "DSCP 值,如 46",
  tc: "TC 值,如 3",
  quota_pct: "CPU 配额百分比 1-99,如 80",
  freq_mhz: "CPU 最高频率 MHz,如 2000",
  path: "路径,如 /data 或 /mnt/data",
  corrupt_pct: "损坏率 %,如 5",
  target: "目标地址 host:port 或 IP,如 10.0.0.1:80",
  rate_mb: "分配速率 MB/s,如 100",
  blocks: "内存块数,如 4096",
  block_kb: "每块大小 KB,如 64",
  mode: "锁定模式 noread/nowrite/norw/nodelete;sys_poweroff:0=重启 1=关机",
  container: "容器名或 ID,如 webapp",
  npu_id: "NPU PCIe 序号,如 0",
  gen: "PCIe 代数,如 1",
  core: "NPU core 序号,如 0",
  pci: "PCI BDF,如 0000:01:00.0",
  driver: "驱动名(可留空自动从 sysfs 识别)",
  module: "内核模块名,如 uburma",
  devid: "UB 设备 ID,如 0",
  regs: "寄存器值列表(逗号分隔),如 0x1,0x2",
  eid: "EID,如 1",
  cna: "CNA,如 0x101",
  numvfs: "VF 数量,默认 0(禁用 VF)",
  node: "NUMA 节点号,默认 0",
  jettys: "Jetty/JFR 数量,如 1024",
  eid_idx: "EID 索引,默认 0",
  idx: "EID 索引,如 0",
  eid: "EID,如 0000:0000:0000:0000",
  extra: "追加参数(可选)",
  api: "拦截的 URMA API 列表(逗号分隔),如 create_jetty,bind_jetty",
  cmd: "被 LD_PRELOAD 启动的命令",
  after: "前 N 次调用放行,默认 0",
  envs: "环境变量覆盖(逗号分隔 K=V),如 UBS_FLOW_CONTROL=none",
  limit: "新的内存池上限,如 1G 或 0",
  kind: "共享类型:dev / eid",
  netns: "网络命名空间路径,如 /proc/1/ns/net",
  sl: "SL 值,如 3",
  priority: "优先级 0-15,如 2",
  server_ip: "urma_diag 服务端 IP",
  inject: "bit 注入列表(轮次:bit,逗号分隔),如 0:3,0:100",
  error_type: "AER/EINJ 错误类型,如 1 或 0x8",
  param1: "EINJ param1(可选)",
  param2: "EINJ param2(可选)",
  param3: "EINJ param3(可选)",
  param4: "EINJ param4(可选)",
  uid: "UID,如 0",
  gid: "GID,如 0",
};

/* ============================================================
 * 命令构造器 modal
 * ============================================================ */
function openCmdBuilder(uid) {
  const f = FAULT_CATALOG.find(x => x.uid === uid);
  if (!f) return;
  const modal = document.getElementById("cmdModal");
  document.getElementById("cmdUid").textContent = f.uid;
  document.getElementById("cmdDesc").textContent = f.desc;

  const params = [
    ...f.required.map(p => ({ name:p, required:true, default:"" })),
    ...(f.optional || []).map(p => ({ name:p.name, required:false, default:p.default }))
  ];

  const body = document.getElementById("cmdBody");
  body.innerHTML = `
    <div class="modal-error" id="modalError" hidden></div>
    ${params.length ? `
      <h4>参数 ${f.required.length ? `<span style="color:var(--crit)">* 必填</span>` : ""}</h4>
      <div class="modal-params">
        ${params.map(p => {
          const hint = PARAM_HINTS[p.name] || "";
          return `
          <div class="modal-param">
            <div class="modal-param-name">${p.name}<span class="${p.required ? "req" : "opt"}">${p.required ? "*必填" : "可选"}</span></div>
            ${hint ? `<div class="modal-param-hint">${hint}</div>` : ""}
            <input data-param="${p.name}" value="${p.default}" placeholder="${hint || (p.required ? "必填" : "默认 "+p.default)}" />
          </div>`;
        }).join("")}
      </div>
    ` : `<p class="muted" style="font-size:13px">该故障无需参数。</p>`}
    <h4>命令预览</h4>
    <div class="modal-cmd-bar">
      <label class="modal-force"><input type="checkbox" id="modalForce" /> 强制替换(覆盖同资源)</label>
      <span class="modal-cmd-actions">
        <button class="modal-copy" id="modalCopy">复制</button>
        <button class="modal-exec" id="modalExec" type="button">执行注入</button>
      </span>
    </div>
    <div class="modal-cmd" id="modalCmd"><div id="cmdText"></div></div>
    ${f.cleanup ? `<p class="muted" style="font-size:12px;margin-top:10px">清理策略: <code>${f.cleanup}</code></p>` : ""}
  `;

  const forceChk = document.getElementById("modalForce");
  const updateCmd = () => {
    const inputs = body.querySelectorAll("input[data-param]");
    const args = [];
    inputs.forEach(inp => {
      const val = inp.value.trim();
      if (val) args.push(`--${inp.dataset.param}=${val}`);
    });
    const force = forceChk && forceChk.checked;
    const cmd = `dcat inject ${f.uid}${force ? " --force" : ""}${args.length ? " " + args.join(" ") : ""}`;
    document.getElementById("cmdText").innerHTML = renderCmdPreview(cmd);
    document.getElementById("modalCopy").onclick = () => copyText(cmd, "已复制命令");
  };

  body.querySelectorAll("input[data-param]").forEach(inp => {
    inp.addEventListener("input", updateCmd);
  });
  if (forceChk) forceChk.addEventListener("change", updateCmd);
  updateCmd();

  /* 执行注入按钮:收集参数 → POST /api/inject(仅连 dcat serve 时可用) */
  const execBtn = document.getElementById("modalExec");
  if (execBtn) {
    execBtn.onclick = () => {
      if (!remoteConnected) { showToast("未连接 dcat serve(需经 SSH 隧道访问本页)"); return; }
      const requiredSet = new Set(f.required);
      const inputs = body.querySelectorAll("input[data-param]");
      const paramsObj = {};
      let missing = false;
      inputs.forEach(inp => {
        const val = inp.value.trim();
        if (val) paramsObj[inp.dataset.param] = val;
        else if (requiredSet.has(inp.dataset.param)) missing = true;
      });
      if (missing) { showToast("必填参数不能为空"); return; }
      const force = !!(forceChk && forceChk.checked);
      hideModalError();
      doInject(f.uid, paramsObj, force).then(ok => { if (ok) modal.hidden = true; });
    };
  }

  modal.hidden = false;
}

function escapeHtml(s) {
  return String(s)
    .replace(/&/g, "&amp;").replace(/</g, "&lt;").replace(/>/g, "&gt;")
    .replace(/"/g, "&quot;");
}

// 单行命令预览(可整行复制到终端执行)
function renderCmdPreview(cmd) {
  return `<code class="cmd-line">${escapeHtml(cmd)}</code>`;
}

document.addEventListener("click", (e) => {
  const modal = document.getElementById("cmdModal");
  if (modal.hidden) return;
  if (e.target.dataset.close !== undefined || e.target === modal) {
    modal.hidden = true;
  }
});
document.addEventListener("keydown", (e) => {
  if (e.key === "Escape") {
    document.getElementById("cmdModal").hidden = true;
  }
});

/* ============================================================
 * 复制 / toast
 * ============================================================ */
function copyText(text, toastMsg) {
  const fallback = () => {
    const ta = document.createElement("textarea");
    ta.value = text; ta.style.position = "fixed"; ta.style.opacity = "0";
    document.body.appendChild(ta); ta.select();
    try { document.execCommand("copy"); } catch (e) {}
    document.body.removeChild(ta);
    showToast(toastMsg || "已复制");
  };
  if (navigator.clipboard && window.isSecureContext) {
    navigator.clipboard.writeText(text)
      .then(() => showToast(toastMsg || "已复制"))
      .catch(fallback);
  } else {
    fallback();
  }
}

let toastTimer = null;
function showToast(msg) {
  const t = document.getElementById("toast");
  t.textContent = msg;
  t.hidden = false;
  if (toastTimer) clearTimeout(toastTimer);
  toastTimer = setTimeout(() => { t.hidden = true; }, 1800);
}

/* 静态复制按钮(快速开始 code block) */
document.addEventListener("click", (e) => {
  const btn = e.target.closest(".copy-btn");
  if (!btn) return;
  e.stopPropagation();
  e.preventDefault();
  copyText(btn.dataset.copy, "已复制命令");
  const original = btn.textContent;
  btn.textContent = "✓";
  btn.classList.add("copied");
  setTimeout(() => { btn.textContent = original; btn.classList.remove("copied"); }, 1500);
});

/* 搜索框 */
document.getElementById("catalogSearch").addEventListener("input", (e) => {
  currentQuery = e.target.value.trim();
  renderCatalog();
});

/* ============================================================
 * 初始化
 * ============================================================ */
renderCatalogTabs();
renderCatalog();

/* ============================================================
 * 远程控制(API 客户端 + 活跃/历史面板 + 执行/清理)
 * 仅当页面由 dcat serve 同源提供(/api/health 可达)时激活;
 * 静态打开(file:// 或无后端)时降级为原展示页,不报错。
 * ============================================================ */
const DCAT_API = {
  async get(path) {
    const r = await fetch(path);
    if (!r.ok) throw new Error("HTTP " + r.status);
    return r.json();
  },
  async post(path, body) {
    const r = await fetch(path, {
      method: "POST",
      headers: { "Content-Type": "application/json" },
      body: JSON.stringify(body),
    });
    return r.json();   /* dcat error 也返 200 + status:error */
  },
  health:  () => DCAT_API.get("/api/health"),
  state:   () => DCAT_API.get("/api/state"),
  history: () => DCAT_API.get("/api/history"),
  inject:  (uid, params, force) => DCAT_API.post("/api/inject", { uid, params, force: !!force }),
  clean:   (uid, params) => DCAT_API.post("/api/clean", uid ? { uid, params } : {}),
};

let remoteConnected = false;
let remoteWritable = false;
let pollTimer = null;

/* ---- 连接状态 pill(顶栏)---- */
function setConn(state, text) {
  const pill = document.getElementById("connPill");
  const txt = document.getElementById("connText");
  if (!pill || !txt) return;
  const dot = pill.querySelector(".dot");
  if (dot) dot.className = "dot " + (state === "off" ? "dot-off" : "dot-ok");
  pill.className = "conn-pill " + (state === "off" ? "conn-off" : (remoteWritable ? "conn-rw" : "conn-ro"));
  txt.textContent = text + (state === "off" ? "" : (remoteWritable ? " · 可写" : " · 只读"));
}

async function initRemote() {
  const cleanAllBtn = document.getElementById("cleanAllBtn");
  try {
    const h = await DCAT_API.health();
    remoteConnected = true;
    remoteWritable = !!h.writable;
    setConn("on", "已连接");
    document.querySelectorAll(".modal-exec").forEach(b => b.style.display = remoteWritable ? "" : "none");
    if (cleanAllBtn) { cleanAllBtn.hidden = !remoteWritable; cleanAllBtn.onclick = doCleanAll; }
    await refreshDash();
    if (pollTimer) clearInterval(pollTimer);
    pollTimer = setInterval(refreshDash, 3000);
  } catch (e) {
    remoteConnected = false;
    setConn("off", "未连接");
    document.querySelectorAll(".modal-exec").forEach(b => b.style.display = "none");
    if (cleanAllBtn) cleanAllBtn.hidden = true;
    renderSummary(0, 0);
    renderActive([]);
    renderHistoryTable([]);
  }
}

async function refreshDash() {
  if (!remoteConnected) return;
  try {
    const [st, hi] = await Promise.all([DCAT_API.state(), DCAT_API.history()]);
    const active = st.data || [];
    const hist = hi.data || [];
    renderSummary(active.length, hist.length);
    renderActive(active);
    renderHistoryTable(hist);
  } catch (e) {
    setConn("off", "刷新失败:" + e.message);
  }
}

function renderSummary(activeN, histN) {
  const cleaned = histN - activeN;
  const el = document.getElementById("statCards");
  if (el) {
    el.innerHTML = `
      <div class="stat-card"><div class="stat-num" style="color:var(--ok)">${activeN}</div><div class="stat-label">活跃注入</div></div>
      <div class="stat-card"><div class="stat-num">${histN}</div><div class="stat-label">总历史</div></div>
      <div class="stat-card"><div class="stat-num" style="color:var(--text-muted)">${cleaned}</div><div class="stat-label">已清理</div></div>
      <div class="stat-card"><div class="stat-num" style="color:var(--accent)">${FAULT_CATALOG.length}</div><div class="stat-label">故障总数</div></div>
    `;
  }
  const ac = document.getElementById("activeCount");
  const hc = document.getElementById("historyCount");
  if (ac) ac.textContent = activeN;
  if (hc) hc.textContent = histN;
}

function recParamsToText(rec) {
  const p = rec.params || {};
  return Object.keys(p).map(k => `${k}=${p[k]}`).join(" ");
}
function recParamsToObj(rec) {
  return rec.params ? { ...rec.params } : {};
}
function recToInjectCmd(r) {
  const p = r.params || {};
  const a = Object.keys(p).map(k => `--${k}=${p[k]}`).join(" ");
  return `dcat inject ${r.uid}${a ? " " + a : ""}`;
}
function recToCleanCmd(r) {
  const p = r.params || {};
  const a = Object.keys(p).map(k => `--${k}=${p[k]}`).join(" ");
  return `dcat clean ${r.uid}${a ? " " + a : ""}`;
}

function renderActive(records) {
  const el = document.getElementById("activeList");
  if (!el) return;
  if (!records.length) {
    el.innerHTML = '<div class="empty-hint">无活跃注入 — 点下方「故障目录」选故障注入。</div>';
    return;
  }
  el.innerHTML = records.map(r => `
    <div class="active-row" data-uid="${escapeHtml(r.uid)}">
      <div class="active-row-main">
        <code class="active-uid">${escapeHtml(r.uid)}</code>
        <span class="active-rid">#${r.record_id}</span>
      </div>
      <div class="active-row-params">${escapeHtml(recParamsToText(r)) || '—'}</div>
      <div class="active-row-time">${escapeHtml(r.started_at || '')}</div>
      <div class="active-row-action">
        ${remoteWritable
          ? `<button class="btn btn-sm btn-warn remote-clean" data-uid="${escapeHtml(r.uid)}" type="button">清理</button>`
          : `<span class="muted" style="font-size:11px">只读</span>`}
      </div>
    </div>
  `).join("");
  el.querySelectorAll(".remote-clean").forEach(btn => {
    btn.onclick = () => {
      const rec = records.find(x => x.uid === btn.dataset.uid);
      doClean(btn.dataset.uid, recParamsToObj(rec));
    };
  });
}

function renderHistoryTable(records) {
  const table = document.getElementById("historyTable");
  const empty = document.getElementById("historyEmpty");
  if (!table) return;
  if (!records.length) {
    table.innerHTML = "";
    if (empty) { empty.hidden = false; empty.textContent = "暂无历史记录。"; }
    return;
  }
  if (empty) empty.hidden = true;
  const shown = records.slice(0, 5);   /* 仅最近 5 条,防页面过长 */
  table.innerHTML = `
    <thead><tr><th>#</th><th>UID</th><th>注入命令</th><th>清理命令</th><th>时间</th><th>状态</th></tr></thead>
    <tbody>
      ${shown.map(r => `
        <tr>
          <td>${r.record_id}</td>
          <td class="uid-cell"><code>${escapeHtml(r.uid)}</code></td>
          <td class="param-cell"><code style="font-size:11px">${escapeHtml(recToInjectCmd(r))}</code>
            <button class="copy-btn" data-copy="${escapeHtml(recToInjectCmd(r))}">复制</button></td>
          <td class="param-cell"><code style="font-size:11px">${escapeHtml(recToCleanCmd(r))}</code>
            <button class="copy-btn" data-copy="${escapeHtml(recToCleanCmd(r))}">复制</button></td>
          <td class="active-row-time">${escapeHtml(r.started_at || "")}</td>
          <td>${r.active ? '<span class="pill pill-on">活跃</span>' : '<span class="pill pill-off">已清理</span>'}</td>
        </tr>`).join("")}
    </tbody>`;
  const note = document.getElementById("historyNote");
  if (note) note.textContent = records.length > 5 ? `仅显示最近 5 条(共 ${records.length} 条)` : "";
}

async function doInject(uid, paramsObj, force) {
  if (!remoteConnected) { showToast("未连接 dcat serve"); return false; }
  if (!remoteWritable) { showToast("只读模式 — 用「复制」按钮拷命令到终端执行"); return false; }
  const paramStr = Object.keys(paramsObj).map(k => `${k}=${paramsObj[k]}`).join(" ");
  if (!confirm(`确认在服务器注入故障:\n  ${uid}${force ? " (--force)" : ""}\n参数: ${paramStr}\n\n点击「确定」执行,「取消」放弃。`)) return false;
  try {
    const r = await DCAT_API.inject(uid, paramsObj, force);
    if (r.status === "ok") {
      const rid = (r.data && r.data.record_id) ? r.data.record_id : "-";
      showToast(`注入成功:${uid} (rid=${rid})`);
      hideModalError();
      await refreshDash();
      return true;
    }
    const code = r.error && r.error.code;
    const msg = (r.error && r.error.message) ? r.error.message : "unknown";
    if (code === 5) {
      showModalError(uid, paramsObj, msg);
    } else {
      showToast(`注入失败:${msg}`);
    }
    return false;
  } catch (e) {
    showToast("注入请求失败:" + e.message);
    return false;
  }
}

/* 冲突错误横幅(modal 内,code 5 时显示;带「强制替换」一键重试) */
function showModalError(uid, paramsObj, msg) {
  const el = document.getElementById("modalError");
  if (!el) { showToast("注入失败:" + msg); return; }
  el.hidden = false;
  el.innerHTML = `
    <div class="modal-error-msg">⚠ 该资源已注入,需 --force 替换。<span class="modal-error-detail">${escapeHtml(msg)}</span></div>
    <button class="modal-error-btn" type="button">强制替换</button>
  `;
  el.querySelector(".modal-error-btn").onclick = () => {
    doInject(uid, paramsObj, true).then(ok => { if (ok) document.getElementById("cmdModal").hidden = true; });
  };
}
function hideModalError() {
  const el = document.getElementById("modalError");
  if (el) { el.hidden = true; el.innerHTML = ""; }
}

async function doClean(uid, paramsObj) {
  if (!remoteConnected) { showToast("未连接 dcat serve"); return; }
  try {
    const r = await DCAT_API.clean(uid, paramsObj);
    if (r.status === "ok") {
      showToast(`清理成功:${uid}`);
      await refreshDash();
    } else {
      const msg = (r.error && r.error.message) ? r.error.message : "unknown";
      showToast(`清理失败:${msg}`);
    }
  } catch (e) {
    showToast("清理请求失败:" + e.message);
  }
}

/* 清理全部活跃注入(clean --all,无 uid → 后端 dispatch_clean_all) */
async function doCleanAll() {
  if (!remoteConnected || !remoteWritable) return;
  if (!confirm("确定清理全部活跃注入?")) return;
  try {
    const r = await DCAT_API.clean("", {});
    if (r.status === "ok") {
      showToast("已清理全部活跃注入");
      await refreshDash();
    } else {
      const msg = (r.error && r.error.message) ? r.error.message : "unknown";
      showToast(`清理失败:${msg}`);
    }
  } catch (e) {
    showToast("清理请求失败:" + e.message);
  }
}

/* 特性 strip(上下文简介,不抢主视觉) */
const FEATURES = [
  { icon: "⚙", name: "10 模块覆盖", desc: "CPU/存储/网络/进程/内存/文件系统/Docker/NPU/系统/UB 共 145 条故障" },
  { icon: "🔌", name: "插件化故障", desc: "加一个故障 = 加脚本 + 配置一行" },
  { icon: "🛡", name: "预检护栏", desc: "参数校验 + 同资源重注入拒绝" },
  { icon: "📊", name: "状态跟踪", desc: "state.json 持久化,断电不丢" },
  { icon: "🌐", name: "远程控制", desc: "dcat serve + SSH 隧道远程注入/查看" },
  { icon: "⚡", name: "极简依赖", desc: "纯 C11 + CMake + bash" },
];
function renderFeatureStrip() {
  const el = document.getElementById("featureStrip");
  if (!el) return;
  el.innerHTML = FEATURES.map(f =>
    `<div class="feature-chip"><span class="feature-chip-icon">${f.icon}</span><div class="feature-chip-text"><div class="feature-chip-name">${f.name}</div><div class="feature-chip-desc">${f.desc}</div></div></div>`
  ).join("");
}

/* 手动刷新按钮(dash-header) */
const _dashRefresh = document.getElementById("dashRefresh");
if (_dashRefresh) _dashRefresh.addEventListener("click", refreshDash);

renderFeatureStrip();
initRemote();
