/* tests/ut/test_faults_ub.c — Tier 1: mock table-driven tests for UB (5) */
#include "test_faults_common.h"

int main(void) {
    faults_setup();

    /* rUB_pcie_down */
    SUBTEST("rUB_pcie_down inject") {
        params_t p = mkparams("pci", "0000:01:00.0", "gen", "2", NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL);
        result_t *r = dispatch_route("rUB_pcie_down", "inject", &p);
        CK(r && r->code == 0);
        CMD_CONTAINS("pcie_down.sh");
        ENV_EQ("DCAT_UID", "rUB_pcie_down");
        CK(check_param_env("pci", "0000:01:00.0") == 0);
        CK(check_param_env("gen", "2") == 0);
        result_free(r);
    }
    SUBTEST("rUB_pcie_down clean") {
        params_t p = mkparams("pci", "0000:01:00.0", NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL);
        result_t *r = dispatch_route("rUB_pcie_down", "clean", &p);
        CK(r && r->code == 0);
        result_free(r);
    }
    SUBTEST("rUB_pcie_down query") {
        params_t p = mkparams("pci", "0000:01:00.0", NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL);
        result_t *r = dispatch_route("rUB_pcie_down", "query", &p);
        CK(r && r->code == 0);
        result_free(r);
    }

    /* rUB_pcie_remove (inject-only) */
    SUBTEST("rUB_pcie_remove inject") {
        params_t p = mkparams("pci", "0000:01:00.0", NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL);
        result_t *r = dispatch_route("rUB_pcie_remove", "inject", &p);
        CK(r && r->code == 0);
        CMD_CONTAINS("pcie_remove.sh");
        ENV_EQ("DCAT_UID", "rUB_pcie_remove");
        CK(check_param_env("pci", "0000:01:00.0") == 0);
        result_free(r);
    }
    SUBTEST("rUB_pcie_remove query") {
        params_t p = mkparams("pci", "0000:01:00.0", NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL);
        result_t *r = dispatch_route("rUB_pcie_remove", "query", &p);
        CK(r && r->code == 0);
        result_free(r);
    }

    /* rUB_driver_unbind (inject-only) */
    SUBTEST("rUB_driver_unbind inject") {
        params_t p = mkparams("pci", "0000:01:00.0", "driver", "ubcore", NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL);
        result_t *r = dispatch_route("rUB_driver_unbind", "inject", &p);
        CK(r && r->code == 0);
        CMD_CONTAINS("driver_unbind.sh");
        ENV_EQ("DCAT_UID", "rUB_driver_unbind");
        CK(check_param_env("pci", "0000:01:00.0") == 0);
        CK(check_param_env("driver", "ubcore") == 0);
        result_free(r);
    }
    SUBTEST("rUB_driver_unbind query") {
        params_t p = mkparams("pci", "0000:01:00.0", NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL);
        result_t *r = dispatch_route("rUB_driver_unbind", "query", &p);
        CK(r && r->code == 0);
        result_free(r);
    }

    /* rUB_module_unload (inject-only) */
    SUBTEST("rUB_module_unload inject") {
        params_t p = mkparams("module", "uburma", NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL);
        result_t *r = dispatch_route("rUB_module_unload", "inject", &p);
        CK(r && r->code == 0);
        CMD_CONTAINS("module_unload.sh");
        ENV_EQ("DCAT_UID", "rUB_module_unload");
        CK(check_param_env("module", "uburma") == 0);
        result_free(r);
    }
    SUBTEST("rUB_module_unload query") {
        params_t p = mkparams("module", "uburma", NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL);
        result_t *r = dispatch_route("rUB_module_unload", "query", &p);
        CK(r && r->code == 0);
        result_free(r);
    }

    /* rUB_service_stop */
    SUBTEST("rUB_service_stop inject") {
        params_t p = mkparams("service", "ubs-engine", NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL);
        result_t *r = dispatch_route("rUB_service_stop", "inject", &p);
        CK(r && r->code == 0);
        CMD_CONTAINS("service_stop.sh");
        ENV_EQ("DCAT_UID", "rUB_service_stop");
        CK(check_param_env("service", "ubs-engine") == 0);
        result_free(r);
    }
    SUBTEST("rUB_service_stop clean") {
        params_t p = mkparams("service", "ubs-engine", NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL);
        result_t *r = dispatch_route("rUB_service_stop", "clean", &p);
        CK(r && r->code == 0);
        result_free(r);
    }
    SUBTEST("rUB_service_stop query") {
        params_t p = mkparams("service", "ubs-engine", NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL);
        result_t *r = dispatch_route("rUB_service_stop", "query", &p);
        CK(r && r->code == 0);
        result_free(r);
    }

    /* rUB_pcie_reset (inject-only) */
    SUBTEST("rUB_pcie_reset inject") {
        params_t p = mkparams("pci", "0000:01:00.0", NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL);
        result_t *r = dispatch_route("rUB_pcie_reset", "inject", &p);
        CK(r && r->code == 0);
        CMD_CONTAINS("pcie_reset.sh");
        ENV_EQ("DCAT_UID", "rUB_pcie_reset");
        CK(check_param_env("pci", "0000:01:00.0") == 0);
        result_free(r);
    }

    /* rUB_sriov_numvfs */
    SUBTEST("rUB_sriov_numvfs inject") {
        params_t p = mkparams("pci", "0000:01:00.0", "numvfs", "0", NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL);
        result_t *r = dispatch_route("rUB_sriov_numvfs", "inject", &p);
        CK(r && r->code == 0);
        CMD_CONTAINS("sriov_numvfs.sh");
        ENV_EQ("DCAT_UID", "rUB_sriov_numvfs");
        CK(check_param_env("pci", "0000:01:00.0") == 0);
        CK(check_param_env("numvfs", "0") == 0);
        result_free(r);
    }
    SUBTEST("rUB_sriov_numvfs clean") {
        params_t p = mkparams("pci", "0000:01:00.0", NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL);
        result_t *r = dispatch_route("rUB_sriov_numvfs", "clean", &p);
        CK(r && r->code == 0);
        result_free(r);
    }
    SUBTEST("rUB_sriov_numvfs query") {
        params_t p = mkparams("pci", "0000:01:00.0", NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL);
        result_t *r = dispatch_route("rUB_sriov_numvfs", "query", &p);
        CK(r && r->code == 0);
        result_free(r);
    }

    /* rUB_fault_event (inject-only, no params) */
    SUBTEST("rUB_fault_event inject") {
        params_t p = mkparams(NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL);
        result_t *r = dispatch_route("rUB_fault_event", "inject", &p);
        CK(r && r->code == 0);
        CMD_CONTAINS("ubfm_fault_event.sh");
        ENV_EQ("DCAT_UID", "rUB_fault_event");
        result_free(r);
    }

    /* rUB_ras_local (inject-only) */
    SUBTEST("rUB_ras_local inject") {
        params_t p = mkparams("devid", "0", "regs", "0x1,0x2", NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL);
        params_set(&p, "chip", "0");
        params_set(&p, "port", "1");
        result_t *r = dispatch_route("rUB_ras_local", "inject", &p);
        CK(r && r->code == 0);
        CMD_CONTAINS("ras_local.sh");
        ENV_EQ("DCAT_UID", "rUB_ras_local");
        CK(check_param_env("devid", "0") == 0);
        CK(check_param_env("regs", "0x1,0x2") == 0);
        result_free(r);
    }

    /* rUB_ras_protoc (inject-only) */
    SUBTEST("rUB_ras_protoc inject") {
        params_t p = mkparams("devid", "0", "eid", "1", "cna", "0x101", "port", "0", NULL, NULL, NULL, NULL);
        result_t *r = dispatch_route("rUB_ras_protoc", "inject", &p);
        CK(r && r->code == 0);
        CMD_CONTAINS("ras_protoc.sh");
        ENV_EQ("DCAT_UID", "rUB_ras_protoc");
        CK(check_param_env("devid", "0") == 0);
        CK(check_param_env("eid", "1") == 0);
        result_free(r);
    }

    /* rUB_ras_notify (inject-only) */
    SUBTEST("rUB_ras_notify inject") {
        params_t p = mkparams("devid", "0", "die", "1", NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL);
        result_t *r = dispatch_route("rUB_ras_notify", "inject", &p);
        CK(r && r->code == 0);
        CMD_CONTAINS("ras_notify.sh");
        ENV_EQ("DCAT_UID", "rUB_ras_notify");
        CK(check_param_env("devid", "0") == 0);
        CK(check_param_env("die", "1") == 0);
        result_free(r);
    }

    /* rUB_obmm_pool_exhaust */
    SUBTEST("rUB_obmm_pool_exhaust inject") {
        params_t p = mkparams("size", "1G", "node", "0", "count", "2", NULL, NULL, NULL, NULL, NULL, NULL);
        result_t *r = dispatch_route("rUB_obmm_pool_exhaust", "inject", &p);
        CK(r && r->code == 0);
        CMD_CONTAINS("obmm_pool_exhaust.sh");
        ENV_EQ("DCAT_UID", "rUB_obmm_pool_exhaust");
        CK(check_param_env("size", "1G") == 0);
        CK(check_param_env("node", "0") == 0);
        CK(check_param_env("count", "2") == 0);
        result_free(r);
    }
    SUBTEST("rUB_obmm_pool_exhaust clean") {
        params_t p = mkparams("node", "0", NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL);
        result_t *r = dispatch_route("rUB_obmm_pool_exhaust", "clean", &p);
        CK(r && r->code == 0);
        result_free(r);
    }
    SUBTEST("rUB_obmm_pool_exhaust query") {
        params_t p = mkparams("node", "0", NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL);
        result_t *r = dispatch_route("rUB_obmm_pool_exhaust", "query", &p);
        CK(r && r->code == 0);
        result_free(r);
    }

    /* rUB_urma_eid_del */
    SUBTEST("rUB_urma_eid_del inject") {
        params_t p = mkparams("dev", "udma1", "idx", "0", NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL);
        result_t *r = dispatch_route("rUB_urma_eid_del", "inject", &p);
        CK(r && r->code == 0);
        CMD_CONTAINS("urma_eid_del.sh");
        ENV_EQ("DCAT_UID", "rUB_urma_eid_del");
        CK(check_param_env("dev", "udma1") == 0);
        CK(check_param_env("idx", "0") == 0);
        result_free(r);
    }
    SUBTEST("rUB_urma_eid_del clean") {
        params_t p = mkparams("dev", "udma1", "idx", "0", NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL);
        result_t *r = dispatch_route("rUB_urma_eid_del", "clean", &p);
        CK(r && r->code == 0);
        result_free(r);
    }
    SUBTEST("rUB_urma_eid_del query") {
        params_t p = mkparams("dev", "udma1", "idx", "0", NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL);
        result_t *r = dispatch_route("rUB_urma_eid_del", "query", &p);
        CK(r && r->code == 0);
        result_free(r);
    }

    /* rUB_urma_agg_del */
    SUBTEST("rUB_urma_agg_del inject") {
        params_t p = mkparams("eid", "0000:0000:0000:0000", "dev", "bonding_dev_1", NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL);
        result_t *r = dispatch_route("rUB_urma_agg_del", "inject", &p);
        CK(r && r->code == 0);
        CMD_CONTAINS("urma_agg_del.sh");
        ENV_EQ("DCAT_UID", "rUB_urma_agg_del");
        CK(check_param_env("eid", "0000:0000:0000:0000") == 0);
        CK(check_param_env("dev", "bonding_dev_1") == 0);
        result_free(r);
    }
    SUBTEST("rUB_urma_agg_del clean") {
        params_t p = mkparams("eid", "0000:0000:0000:0000", "dev", "bonding_dev_1", NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL);
        result_t *r = dispatch_route("rUB_urma_agg_del", "clean", &p);
        CK(r && r->code == 0);
        result_free(r);
    }
    SUBTEST("rUB_urma_agg_del query") {
        params_t p = mkparams("eid", "0000:0000:0000:0000", "dev", "bonding_dev_1", NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL);
        result_t *r = dispatch_route("rUB_urma_agg_del", "query", &p);
        CK(r && r->code == 0);
        result_free(r);
    }

    /* rUB_urma_jetty_exhaust */
    SUBTEST("rUB_urma_jetty_exhaust inject") {
        params_t p = mkparams("dev", "udma1", "jettys", "2048", "eid_idx", "0", "port", "21115", NULL, NULL, NULL, NULL);
        result_t *r = dispatch_route("rUB_urma_jetty_exhaust", "inject", &p);
        CK(r && r->code == 0);
        CMD_CONTAINS("urma_jetty_exhaust.sh");
        ENV_EQ("DCAT_UID", "rUB_urma_jetty_exhaust");
        CK(check_param_env("dev", "udma1") == 0);
        CK(check_param_env("jettys", "2048") == 0);
        result_free(r);
    }
    SUBTEST("rUB_urma_jetty_exhaust clean") {
        params_t p = mkparams("dev", "udma1", NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL);
        result_t *r = dispatch_route("rUB_urma_jetty_exhaust", "clean", &p);
        CK(r && r->code == 0);
        result_free(r);
    }
    SUBTEST("rUB_urma_jetty_exhaust query") {
        params_t p = mkparams("dev", "udma1", NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL);
        result_t *r = dispatch_route("rUB_urma_jetty_exhaust", "query", &p);
        CK(r && r->code == 0);
        result_free(r);
    }

    /* rUB_urma_jfr_exhaust */
    SUBTEST("rUB_urma_jfr_exhaust inject") {
        params_t p = mkparams("dev", "udma1", "jettys", "512", "eid_idx", "0", NULL, NULL, NULL, NULL, NULL, NULL);
        result_t *r = dispatch_route("rUB_urma_jfr_exhaust", "inject", &p);
        CK(r && r->code == 0);
        CMD_CONTAINS("urma_jfr_exhaust.sh");
        ENV_EQ("DCAT_UID", "rUB_urma_jfr_exhaust");
        CK(check_param_env("dev", "udma1") == 0);
        CK(check_param_env("jettys", "512") == 0);
        result_free(r);
    }
    SUBTEST("rUB_urma_jfr_exhaust clean") {
        params_t p = mkparams("dev", "udma1", NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL);
        result_t *r = dispatch_route("rUB_urma_jfr_exhaust", "clean", &p);
        CK(r && r->code == 0);
        result_free(r);
    }
    SUBTEST("rUB_urma_jfr_exhaust query") {
        params_t p = mkparams("dev", "udma1", NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL);
        result_t *r = dispatch_route("rUB_urma_jfr_exhaust", "query", &p);
        CK(r && r->code == 0);
        result_free(r);
    }

    /* rUB_urma_api_fail */
    SUBTEST("rUB_urma_api_fail inject") {
        params_t p = mkparams("api", "create_jetty,bind_jetty", "cmd", "urma_perftest write_bw -d udma1",
                              "after", "0", NULL, NULL, NULL, NULL, NULL, NULL);
        result_t *r = dispatch_route("rUB_urma_api_fail", "inject", &p);
        CK(r && r->code == 0);
        CMD_CONTAINS("urma_api_fail.sh");
        ENV_EQ("DCAT_UID", "rUB_urma_api_fail");
        CK(check_param_env("api", "create_jetty,bind_jetty") == 0);
        CK(check_param_env("cmd", "urma_perftest write_bw -d udma1") == 0);
        CK(check_param_env("after", "0") == 0);
        result_free(r);
    }
    SUBTEST("rUB_urma_api_fail clean") {
        params_t p = mkparams("api", "create_jetty,bind_jetty", NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL);
        result_t *r = dispatch_route("rUB_urma_api_fail", "clean", &p);
        CK(r && r->code == 0);
        result_free(r);
    }
    SUBTEST("rUB_urma_api_fail query") {
        params_t p = mkparams("api", "create_jetty,bind_jetty", NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL);
        result_t *r = dispatch_route("rUB_urma_api_fail", "query", &p);
        CK(r && r->code == 0);
        result_free(r);
    }

    /* rUB_umq_api_fail */
    SUBTEST("rUB_umq_api_fail inject") {
        params_t p = mkparams("api", "umq_create,umq_bind", "cmd", "umq_demo", "after", "1", NULL, NULL, NULL, NULL, NULL, NULL);
        result_t *r = dispatch_route("rUB_umq_api_fail", "inject", &p);
        CK(r && r->code == 0);
        CMD_CONTAINS("umq_api_fail.sh");
        ENV_EQ("DCAT_UID", "rUB_umq_api_fail");
        CK(check_param_env("api", "umq_create,umq_bind") == 0);
        CK(check_param_env("cmd", "umq_demo") == 0);
        CK(check_param_env("after", "1") == 0);
        result_free(r);
    }
    SUBTEST("rUB_umq_api_fail clean") {
        params_t p = mkparams("api", "umq_create,umq_bind", NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL);
        result_t *r = dispatch_route("rUB_umq_api_fail", "clean", &p);
        CK(r && r->code == 0);
        result_free(r);
    }
    SUBTEST("rUB_umq_api_fail query") {
        params_t p = mkparams("api", "umq_create,umq_bind", NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL);
        result_t *r = dispatch_route("rUB_umq_api_fail", "query", &p);
        CK(r && r->code == 0);
        result_free(r);
    }

    /* rUB_ummu_api_fail */
    SUBTEST("rUB_ummu_api_fail inject") {
        params_t p = mkparams("api", "ummu_grant,ummu_ungrant", "cmd", "ummu_app", "after", "0", NULL, NULL, NULL, NULL, NULL, NULL);
        result_t *r = dispatch_route("rUB_ummu_api_fail", "inject", &p);
        CK(r && r->code == 0);
        CMD_CONTAINS("ummu_api_fail.sh");
        ENV_EQ("DCAT_UID", "rUB_ummu_api_fail");
        CK(check_param_env("api", "ummu_grant,ummu_ungrant") == 0);
        result_free(r);
    }
    SUBTEST("rUB_ummu_api_fail clean") {
        params_t p = mkparams("api", "ummu_grant,ummu_ungrant", NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL);
        result_t *r = dispatch_route("rUB_ummu_api_fail", "clean", &p);
        CK(r && r->code == 0);
        result_free(r);
    }
    SUBTEST("rUB_ummu_api_fail query") {
        params_t p = mkparams("api", "ummu_grant,ummu_ungrant", NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL);
        result_t *r = dispatch_route("rUB_ummu_api_fail", "query", &p);
        CK(r && r->code == 0);
        result_free(r);
    }

    /* rUB_obmm_api_fail */
    SUBTEST("rUB_obmm_api_fail inject") {
        params_t p = mkparams("api", "obmm_export,obmm_import", "cmd", "obmmctl export --size 1G", "after", "0", NULL, NULL, NULL, NULL, NULL, NULL);
        result_t *r = dispatch_route("rUB_obmm_api_fail", "inject", &p);
        CK(r && r->code == 0);
        CMD_CONTAINS("obmm_api_fail.sh");
        ENV_EQ("DCAT_UID", "rUB_obmm_api_fail");
        CK(check_param_env("api", "obmm_export,obmm_import") == 0);
        CK(check_param_env("cmd", "obmmctl export --size 1G") == 0);
        result_free(r);
    }
    SUBTEST("rUB_obmm_api_fail clean") {
        params_t p = mkparams("api", "obmm_export,obmm_import", NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL);
        result_t *r = dispatch_route("rUB_obmm_api_fail", "clean", &p);
        CK(r && r->code == 0);
        result_free(r);
    }
    SUBTEST("rUB_obmm_api_fail query") {
        params_t p = mkparams("api", "obmm_export,obmm_import", NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL);
        result_t *r = dispatch_route("rUB_obmm_api_fail", "query", &p);
        CK(r && r->code == 0);
        result_free(r);
    }

    /* rUB_ubsocket_env */
    SUBTEST("rUB_ubsocket_env inject") {
        params_t p = mkparams("envs", "UBS_FLOW_CONTROL=none,UBS_JETTY_POOL_MODE=dedicated",
                              "cmd", "ubs_app --serve", NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL);
        result_t *r = dispatch_route("rUB_ubsocket_env", "inject", &p);
        CK(r && r->code == 0);
        CMD_CONTAINS("ubsocket_env.sh");
        ENV_EQ("DCAT_UID", "rUB_ubsocket_env");
        CK(check_param_env("envs", "UBS_FLOW_CONTROL=none,UBS_JETTY_POOL_MODE=dedicated") == 0);
        CK(check_param_env("cmd", "ubs_app --serve") == 0);
        result_free(r);
    }
    SUBTEST("rUB_ubsocket_env clean") {
        params_t p = mkparams("envs", "UBS_FLOW_CONTROL=none,UBS_JETTY_POOL_MODE=dedicated", NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL);
        result_t *r = dispatch_route("rUB_ubsocket_env", "clean", &p);
        CK(r && r->code == 0);
        result_free(r);
    }
    SUBTEST("rUB_ubsocket_env query") {
        params_t p = mkparams("envs", "UBS_FLOW_CONTROL=none,UBS_JETTY_POOL_MODE=dedicated", NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL);
        result_t *r = dispatch_route("rUB_ubsocket_env", "query", &p);
        CK(r && r->code == 0);
        result_free(r);
    }

    /* rUB_obmm_mempool_limit */
    SUBTEST("rUB_obmm_mempool_limit inject") {
        params_t p = mkparams("limit", "1G", "node", "0", NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL);
        result_t *r = dispatch_route("rUB_obmm_mempool_limit", "inject", &p);
        CK(r && r->code == 0);
        CMD_CONTAINS("obmm_mempool_limit.sh");
        ENV_EQ("DCAT_UID", "rUB_obmm_mempool_limit");
        CK(check_param_env("limit", "1G") == 0);
        CK(check_param_env("node", "0") == 0);
        result_free(r);
    }
    SUBTEST("rUB_obmm_mempool_limit clean") {
        params_t p = mkparams("node", "0", NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL);
        result_t *r = dispatch_route("rUB_obmm_mempool_limit", "clean", &p);
        CK(r && r->code == 0);
        result_free(r);
    }
    SUBTEST("rUB_obmm_mempool_limit query") {
        params_t p = mkparams("node", "0", NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL);
        result_t *r = dispatch_route("rUB_obmm_mempool_limit", "query", &p);
        CK(r && r->code == 0);
        result_free(r);
    }

    /* rUB_urma_system_sharing */
    SUBTEST("rUB_urma_system_sharing inject") {
        params_t p = mkparams("kind", "dev", "mode", "off", NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL);
        result_t *r = dispatch_route("rUB_urma_system_sharing", "inject", &p);
        CK(r && r->code == 0);
        CMD_CONTAINS("urma_system_sharing.sh");
        ENV_EQ("DCAT_UID", "rUB_urma_system_sharing");
        CK(check_param_env("kind", "dev") == 0);
        CK(check_param_env("mode", "off") == 0);
        result_free(r);
    }
    SUBTEST("rUB_urma_system_sharing clean") {
        params_t p = mkparams("kind", "dev", NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL);
        result_t *r = dispatch_route("rUB_urma_system_sharing", "clean", &p);
        CK(r && r->code == 0);
        result_free(r);
    }
    SUBTEST("rUB_urma_system_sharing query") {
        params_t p = mkparams("kind", "dev", NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL);
        result_t *r = dispatch_route("rUB_urma_system_sharing", "query", &p);
        CK(r && r->code == 0);
        result_free(r);
    }

    /* rUB_urma_eid_mode (inject-only) */
    SUBTEST("rUB_urma_eid_mode inject") {
        params_t p = mkparams("dev", "udma1", "idx", "0", "mode", "dynamic", NULL, NULL, NULL, NULL, NULL, NULL);
        result_t *r = dispatch_route("rUB_urma_eid_mode", "inject", &p);
        CK(r && r->code == 0);
        CMD_CONTAINS("urma_eid_mode.sh");
        ENV_EQ("DCAT_UID", "rUB_urma_eid_mode");
        CK(check_param_env("dev", "udma1") == 0);
        CK(check_param_env("idx", "0") == 0);
        CK(check_param_env("mode", "dynamic") == 0);
        result_free(r);
    }

    /* scenario_api_fail presets (inject/clean/query) */
    SUBTEST("rUB_urma_dataplane_fail inject") {
        params_t p = mkparams("cmd", "urma_perftest write_bw -d udma1", NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL);
        result_t *r = dispatch_route("rUB_urma_dataplane_fail", "inject", &p);
        CK(r && r->code == 0);
        CMD_CONTAINS("scenario_api_fail.sh");
        ENV_EQ("DCAT_UID", "rUB_urma_dataplane_fail");
        CK(check_param_env("cmd", "urma_perftest write_bw -d udma1") == 0);
        result_free(r);
    }
    SUBTEST("rUB_urma_dataplane_fail clean") {
        params_t p = mkparams(NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL);
        result_t *r = dispatch_route("rUB_urma_dataplane_fail", "clean", &p);
        CK(r && r->code == 0);
        result_free(r);
    }
    SUBTEST("rUB_urma_dataplane_fail query") {
        params_t p = mkparams(NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL);
        result_t *r = dispatch_route("rUB_urma_dataplane_fail", "query", &p);
        CK(r && r->code == 0);
        result_free(r);
    }
    SUBTEST("rUB_umq_dataplane_fail inject") {
        params_t p = mkparams("cmd", "umq_demo", "after", "0", NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL);
        result_t *r = dispatch_route("rUB_umq_dataplane_fail", "inject", &p);
        CK(r && r->code == 0);
        CMD_CONTAINS("scenario_api_fail.sh");
        ENV_EQ("DCAT_UID", "rUB_umq_dataplane_fail");
        CK(check_param_env("cmd", "umq_demo") == 0);
        result_free(r);
    }
    SUBTEST("rUB_umq_dataplane_fail clean") {
        params_t p = mkparams(NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL);
        result_t *r = dispatch_route("rUB_umq_dataplane_fail", "clean", &p);
        CK(r && r->code == 0);
        result_free(r);
    }
    SUBTEST("rUB_urma_path_fail inject") {
        params_t p = mkparams("cmd", "urma_demo", NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL);
        result_t *r = dispatch_route("rUB_urma_path_fail", "inject", &p);
        CK(r && r->code == 0);
        CMD_CONTAINS("scenario_api_fail.sh");
        ENV_EQ("DCAT_UID", "rUB_urma_path_fail");
        result_free(r);
    }
    SUBTEST("rUB_urma_path_fail query") {
        params_t p = mkparams(NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL);
        result_t *r = dispatch_route("rUB_urma_path_fail", "query", &p);
        CK(r && r->code == 0);
        result_free(r);
    }
    SUBTEST("rUB_urma_auth_fail inject") {
        params_t p = mkparams("cmd", "urma_demo", NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL);
        result_t *r = dispatch_route("rUB_urma_auth_fail", "inject", &p);
        CK(r && r->code == 0);
        CMD_CONTAINS("scenario_api_fail.sh");
        ENV_EQ("DCAT_UID", "rUB_urma_auth_fail");
        result_free(r);
    }
    SUBTEST("rUB_urma_ctrlplane_fail inject") {
        params_t p = mkparams("cmd", "urma_demo", NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL);
        result_t *r = dispatch_route("rUB_urma_ctrlplane_fail", "inject", &p);
        CK(r && r->code == 0);
        CMD_CONTAINS("scenario_api_fail.sh");
        ENV_EQ("DCAT_UID", "rUB_urma_ctrlplane_fail");
        result_free(r);
    }
    SUBTEST("rUB_urma_ctrlplane_fail clean") {
        params_t p = mkparams(NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL);
        result_t *r = dispatch_route("rUB_urma_ctrlplane_fail", "clean", &p);
        CK(r && r->code == 0);
        result_free(r);
    }
    SUBTEST("rUB_urma_tpn_exchange_fail inject") {
        params_t p = mkparams("cmd", "urma_demo", NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL);
        result_t *r = dispatch_route("rUB_urma_tpn_exchange_fail", "inject", &p);
        CK(r && r->code == 0);
        CMD_CONTAINS("scenario_api_fail.sh");
        ENV_EQ("DCAT_UID", "rUB_urma_tpn_exchange_fail");
        result_free(r);
    }
    SUBTEST("rUB_urma_release_fail inject") {
        params_t p = mkparams("cmd", "urma_app", NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL);
        result_t *r = dispatch_route("rUB_urma_release_fail", "inject", &p);
        CK(r && r->code == 0);
        CMD_CONTAINS("scenario_api_fail.sh");
        ENV_EQ("DCAT_UID", "rUB_urma_release_fail");
        result_free(r);
    }
    SUBTEST("rUB_urma_release_fail query") {
        params_t p = mkparams(NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL);
        result_t *r = dispatch_route("rUB_urma_release_fail", "query", &p);
        CK(r && r->code == 0);
        result_free(r);
    }
    SUBTEST("rUB_urma_state_fail inject") {
        params_t p = mkparams("cmd", "urma_app", NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL);
        result_t *r = dispatch_route("rUB_urma_state_fail", "inject", &p);
        CK(r && r->code == 0);
        CMD_CONTAINS("scenario_api_fail.sh");
        ENV_EQ("DCAT_UID", "rUB_urma_state_fail");
        result_free(r);
    }
    SUBTEST("rUB_uvs_init_fail inject") {
        params_t p = mkparams("cmd", "urma_app", NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL);
        result_t *r = dispatch_route("rUB_uvs_init_fail", "inject", &p);
        CK(r && r->code == 0);
        CMD_CONTAINS("scenario_api_fail.sh");
        ENV_EQ("DCAT_UID", "rUB_uvs_init_fail");
        result_free(r);
    }

    /* rUB_uvs_api_fail */
    SUBTEST("rUB_uvs_api_fail inject") {
        params_t p = mkparams("api", "uvs_get_path_set,uvs_get_topo_info", "cmd", "urma_app", "after", "0", NULL, NULL, NULL, NULL, NULL, NULL);
        result_t *r = dispatch_route("rUB_uvs_api_fail", "inject", &p);
        CK(r && r->code == 0);
        CMD_CONTAINS("uvs_api_fail.sh");
        ENV_EQ("DCAT_UID", "rUB_uvs_api_fail");
        CK(check_param_env("api", "uvs_get_path_set,uvs_get_topo_info") == 0);
        CK(check_param_env("cmd", "urma_app") == 0);
        CK(check_param_env("after", "0") == 0);
        result_free(r);
    }
    SUBTEST("rUB_uvs_api_fail clean") {
        params_t p = mkparams("api", "uvs_get_path_set,uvs_get_topo_info", NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL);
        result_t *r = dispatch_route("rUB_uvs_api_fail", "clean", &p);
        CK(r && r->code == 0);
        result_free(r);
    }
    SUBTEST("rUB_uvs_api_fail query") {
        params_t p = mkparams("api", "uvs_get_path_set,uvs_get_topo_info", NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL);
        result_t *r = dispatch_route("rUB_uvs_api_fail", "query", &p);
        CK(r && r->code == 0);
        result_free(r);
    }

    /* new scenario_api_fail presets (inject) + tpn_exhaust */
    SUBTEST("rUB new scenario presets inject") {
        static const char *uids[] = {
            "rUB_urma_link_create_fail", "rUB_urma_link_delete_fail", "rUB_urma_device_fail",
            "rUB_urma_tp_exchange_channel_fail", "rUB_urma_driver_tp_write_fail",
            "rUB_urma_jetty_create_fail", "rUB_urma_jetty_release_fail",
            "rUB_urma_register_mem_fail", "rUB_urma_unregister_mem_fail",
            "rUB_urma_cqe_error", "rUB_urma_netlink_fail", "rUB_urma_lib_init_fail",
            "rUB_urma_lib_uninit_fail", "rUB_module_load_fail", "rUB_module_unload_fail"
        };
        for (size_t i = 0; i < sizeof(uids) / sizeof(uids[0]); i++) {
            params_t p = mkparams("cmd", "demo_app", NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL);
            result_t *r = dispatch_route(uids[i], "inject", &p);
            CK(r && r->code == 0);
            CMD_CONTAINS("scenario_api_fail.sh");
            result_free(r);
        }
    }
    SUBTEST("rUB_urma_netlink_fail query") {
        params_t p = mkparams(NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL);
        result_t *r = dispatch_route("rUB_urma_netlink_fail", "query", &p);
        CK(r && r->code == 0);
        result_free(r);
    }
    SUBTEST("rUB_module_unload_fail clean") {
        params_t p = mkparams(NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL);
        result_t *r = dispatch_route("rUB_module_unload_fail", "clean", &p);
        CK(r && r->code == 0);
        result_free(r);
    }
    SUBTEST("rUB_urma_tpn_exhaust inject") {
        params_t p = mkparams("dev", "udma1", "jettys", "4096", NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL);
        result_t *r = dispatch_route("rUB_urma_tpn_exhaust", "inject", &p);
        CK(r && r->code == 0);
        CMD_CONTAINS("urma_jetty_exhaust.sh");
        ENV_EQ("DCAT_UID", "rUB_urma_tpn_exhaust");
        CK(check_param_env("dev", "udma1") == 0);
        CK(check_param_env("jettys", "4096") == 0);
        result_free(r);
    }
    SUBTEST("rUB_urma_tpn_exhaust clean") {
        params_t p = mkparams("dev", "udma1", NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL);
        result_t *r = dispatch_route("rUB_urma_tpn_exhaust", "clean", &p);
        CK(r && r->code == 0);
        result_free(r);
    }
    SUBTEST("rUB_urma_tpn_exhaust query") {
        params_t p = mkparams("dev", "udma1", NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL);
        result_t *r = dispatch_route("rUB_urma_tpn_exhaust", "query", &p);
        CK(r && r->code == 0);
        result_free(r);
    }

    /* batch 7: more scenario presets + ubsocket env presets + urma_admin extras */
    SUBTEST("rUB batch7 scenario presets inject") {
        static const char *uids[] = {
            "rUB_urma_async_event_fail", "rUB_urma_async_link_fail", "rUB_urma_alloc_fail",
            "rUB_urma_opt_fail", "rUB_urma_query_fail", "rUB_umq_interrupt_fail",
            "rUB_umq_dev_route_fail", "rUB_umq_dfx_fail", "rUB_umq_pool_resource_fail",
            "rUB_umq_state_fail", "rUB_ubsocket_api_fail"
        };
        for (size_t i = 0; i < sizeof(uids) / sizeof(uids[0]); i++) {
            params_t p = mkparams("cmd", "demo_app", NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL);
            result_t *r = dispatch_route(uids[i], "inject", &p);
            CK(r && r->code == 0);
            CMD_CONTAINS("scenario_api_fail.sh");
            result_free(r);
        }
    }
    SUBTEST("rUB ubsocket env presets inject") {
        static const char *uids[] = {
            "rUB_ubsocket_protocol_degrade", "rUB_ubsocket_flowctl_off",
            "rUB_ubsocket_buf_pool_small", "rUB_ubsocket_jetty_pool_small",
            "rUB_ubsocket_connect_sync", "rUB_ubsocket_poller_low",
            "rUB_ubsocket_fd_prealloc_off", "rUB_ubsocket_timeouts"
        };
        for (size_t i = 0; i < sizeof(uids) / sizeof(uids[0]); i++) {
            params_t p = mkparams("cmd", "ubs_app --serve", NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL);
            result_t *r = dispatch_route(uids[i], "inject", &p);
            CK(r && r->code == 0);
            CMD_CONTAINS("scenario_ubsocket_env.sh");
            result_free(r);
        }
    }
    SUBTEST("rUB_ubsocket_flowctl_off clean/query") {
        params_t p = mkparams(NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL);
        result_t *r = dispatch_route("rUB_ubsocket_flowctl_off", "clean", &p);
        CK(r && r->code == 0);
        result_free(r);
        r = dispatch_route("rUB_ubsocket_flowctl_off", "query", &p);
        CK(r && r->code == 0);
        result_free(r);
    }
    SUBTEST("rUB_urma_dev_ns inject") {
        params_t p = mkparams("dev", "udma1", "netns", "/proc/1/ns/net", NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL);
        result_t *r = dispatch_route("rUB_urma_dev_ns", "inject", &p);
        CK(r && r->code == 0);
        CMD_CONTAINS("urma_dev_ns.sh");
        CK(check_param_env("netns", "/proc/1/ns/net") == 0);
        result_free(r);
    }
    SUBTEST("rUB_urma_eid_ns inject") {
        params_t p = mkparams("dev", "udma1", "idx", "0", "netns", "/proc/1/ns/net", NULL, NULL, NULL, NULL, NULL, NULL);
        result_t *r = dispatch_route("rUB_urma_eid_ns", "inject", &p);
        CK(r && r->code == 0);
        CMD_CONTAINS("urma_eid_ns.sh");
        result_free(r);
    }
    SUBTEST("rUB_urma_dev_sl inject") {
        params_t p = mkparams("dev", "udma1", "sl", "3", "priority", "2", NULL, NULL, NULL, NULL, NULL, NULL);
        result_t *r = dispatch_route("rUB_urma_dev_sl", "inject", &p);
        CK(r && r->code == 0);
        CMD_CONTAINS("urma_dev_sl.sh");
        CK(check_param_env("sl", "3") == 0);
        CK(check_param_env("priority", "2") == 0);
        result_free(r);
    }
    SUBTEST("rUB_urma_main_ue_eid_flush inject") {
        params_t p = mkparams(NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL);
        result_t *r = dispatch_route("rUB_urma_main_ue_eid_flush", "inject", &p);
        CK(r && r->code == 0);
        CMD_CONTAINS("urma_main_ue_eid_flush.sh");
        result_free(r);
    }
    SUBTEST("rUB_urma_main_ue_eid_delete inject") {
        params_t p = mkparams("eid", "0000:0000:0000:0000", NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL);
        result_t *r = dispatch_route("rUB_urma_main_ue_eid_delete", "inject", &p);
        CK(r && r->code == 0);
        CMD_CONTAINS("urma_main_ue_eid_delete.sh");
        CK(check_param_env("eid", "0000:0000:0000:0000") == 0);
        result_free(r);
    }

    /* batch 8: URPC/DLock scenario presets + diag bitflip + AER/EINJ */
    SUBTEST("rUB URPC/DLock presets inject") {
        static const char *uids[] = {
            "rUB_urpc_init_fail", "rUB_urpc_channel_fail", "rUB_urpc_queue_fail",
            "rUB_urpc_func_fail", "rUB_urpc_mem_fail", "rUB_dlock_init_fail",
            "rUB_dlock_client_fail", "rUB_dlock_lock_fail"
        };
        for (size_t i = 0; i < sizeof(uids) / sizeof(uids[0]); i++) {
            params_t p = mkparams("cmd", "demo_app", NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL);
            result_t *r = dispatch_route(uids[i], "inject", &p);
            CK(r && r->code == 0);
            CMD_CONTAINS("scenario_api_fail.sh");
            result_free(r);
        }
    }
    SUBTEST("rUB_urpc_channel_fail clean") {
        params_t p = mkparams(NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL);
        result_t *r = dispatch_route("rUB_urpc_channel_fail", "clean", &p);
        CK(r && r->code == 0);
        result_free(r);
    }
    SUBTEST("rUB_urma_diag_bitflip inject") {
        params_t p = mkparams("dev", "udma1", "server_ip", "127.0.0.1", "inject", "0:3,0:100",
                              "op", "write", "size", "16M", "iters", "1");
        params_set(&p, "eid_idx", "0");
        result_t *r = dispatch_route("rUB_urma_diag_bitflip", "inject", &p);
        CK(r && r->code == 0);
        CMD_CONTAINS("urma_diag_bitflip.sh");
        CK(check_param_env("dev", "udma1") == 0);
        CK(check_param_env("server_ip", "127.0.0.1") == 0);
        CK(check_param_env("inject", "0:3,0:100") == 0);
        result_free(r);
    }
    SUBTEST("rUB_pcie_aer inject") {
        params_t p = mkparams("pci", "0000:01:00.0", "error_type", "1", NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL);
        result_t *r = dispatch_route("rUB_pcie_aer", "inject", &p);
        CK(r && r->code == 0);
        CMD_CONTAINS("pcie_aer.sh");
        CK(check_param_env("pci", "0000:01:00.0") == 0);
        CK(check_param_env("error_type", "1") == 0);
        result_free(r);
    }
    SUBTEST("rUB_kernel_einj inject") {
        params_t p = mkparams("error_type", "0x8", "param1", "0x0", "param2", "0x1000", NULL, NULL, NULL, NULL, NULL, NULL);
        result_t *r = dispatch_route("rUB_kernel_einj", "inject", &p);
        CK(r && r->code == 0);
        CMD_CONTAINS("kernel_einj.sh");
        CK(check_param_env("error_type", "0x8") == 0);
        CK(check_param_env("param1", "0x0") == 0);
        result_free(r);
    }

    SUBTEST("rUB_ums_agent_stop inject/clean/query") {
        params_t p = mkparams(NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL);
        result_t *r = dispatch_route("rUB_ums_agent_stop", "inject", &p);
        CK(r && r->code == 0);
        CMD_CONTAINS("ums_agent_stop.sh");
        result_free(r);
        r = dispatch_route("rUB_ums_agent_stop", "clean", &p);
        CK(r && r->code == 0);
        result_free(r);
        r = dispatch_route("rUB_ums_agent_stop", "query", &p);
        CK(r && r->code == 0);
        result_free(r);
    }
    SUBTEST("rUB_ums_agent_auth_fail inject/clean/query") {
        params_t p = mkparams("uid", "0", "gid", "0", NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL);
        result_t *r = dispatch_route("rUB_ums_agent_auth_fail", "inject", &p);
        CK(r && r->code == 0);
        CMD_CONTAINS("ums_agent_auth_fail.sh");
        CK(check_param_env("uid", "0") == 0);
        CK(check_param_env("gid", "0") == 0);
        result_free(r);
        params_t e = mkparams(NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL);
        r = dispatch_route("rUB_ums_agent_auth_fail", "clean", &e);
        CK(r && r->code == 0);
        result_free(r);
        r = dispatch_route("rUB_ums_agent_auth_fail", "query", &e);
        CK(r && r->code == 0);
        result_free(r);
    }

    faults_teardown();
    return FAULTS_MAIN_RETURN();
}
