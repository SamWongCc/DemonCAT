#define _GNU_SOURCE
/*
 * urma_hook.c — LD_PRELOAD hook library for URMA API failure injection.
 *
 * Build: cmake target dcat_urma_hook -> libdcat_urma_hook.so
 * Usage: LD_PRELOAD=/path/libdcat_urma_hook.so \
 *        DCAT_URMA_HOOK_API=create_jetty,delete_jetty \
 *        DCAT_URMA_HOOK_AFTER=0 \
 *        <program>
 *
 * DCAT_URMA_HOOK_API: comma-separated API names to fail.
 * DCAT_URMA_HOOK_AFTER: number of calls let through before failing (default 0).
 * Both direct PLT calls and dlsym()-resolved URMA symbols are intercepted.
 */
#include <dlfcn.h>
#include <errno.h>
#include <fcntl.h>
#include <link.h>
#include <stdatomic.h>
#include <stddef.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

typedef void *(*real_dlsym_fn)(void *, const char *);

static _Atomic(real_dlsym_fn) g_real_dlsym;
static atomic_flag g_dlsym_lock = ATOMIC_FLAG_INIT;
static _Thread_local int g_in_dlsym;

static real_dlsym_fn get_real_dlsym(void) {
    real_dlsym_fn fn = atomic_load(&g_real_dlsym);
    if (fn) return fn;
    while (atomic_flag_test_and_set(&g_dlsym_lock)) { /* spin */ }
    fn = atomic_load(&g_real_dlsym);
    if (!fn) {
        fn = (real_dlsym_fn)dlvsym(RTLD_NEXT, "dlsym", "GLIBC_2.2.5");
        if (!fn) fn = (real_dlsym_fn)dlvsym(RTLD_NEXT, "dlsym", "GLIBC_2.34");
        atomic_store(&g_real_dlsym, fn);
    }
    atomic_flag_clear(&g_dlsym_lock);
    return fn;
}

static void *real_sym_raw(void *handle, const char *name) {
    real_dlsym_fn fn = get_real_dlsym();
    return fn ? fn(handle, name) : NULL;
}

/* Fallback for target libraries loaded with RTLD_LOCAL: use RTLD_NOLOAD handle. */
static void *real_sym_target(const char *name) {
    const char *sonames[8] = {NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL};
    static const char *urma_libs[] = {"liburma.so.0", "liburma.so", "libuvs.so.0", "libuvs.so"};
    static const char *umq_libs[] = {"libumq.so.0", "libumq.so"};
    static const char *ubs_libs[] = {"libubsocket.so.0", "libubsocket.so"};
    static const char *urpc_libs[] = {"liburpc.so.0", "liburpc.so"};
    static const char *ummu_libs[] = {"libummu.so.0", "libummu.so"};
    static const char *obmm_libs[] = {"libobmm.so.0", "libobmm.so"};
    static const char *dlock_libs[] = {"libdlock_client.so", "libdlock_server.so", "libdlock.so",
                                       "libulock.so.0", "libulock.so"};
    size_t n = 0;
    if (strncmp(name, "urma_", 5) == 0 || strncmp(name, "uvs_", 4) == 0) {
        for (n = 0; n < 4; n++) sonames[n] = urma_libs[n];
    } else if (strncmp(name, "umq_", 4) == 0) {
        for (n = 0; n < 2; n++) sonames[n] = umq_libs[n];
    } else if (strncmp(name, "ubsocket_", 9) == 0) {
        for (n = 0; n < 2; n++) sonames[n] = ubs_libs[n];
    } else if (strncmp(name, "urpc_", 5) == 0) {
        for (n = 0; n < 2; n++) sonames[n] = urpc_libs[n];
    } else if (strncmp(name, "ummu_", 5) == 0) {
        for (n = 0; n < 2; n++) sonames[n] = ummu_libs[n];
    } else if (strncmp(name, "obmm_", 5) == 0) {
        for (n = 0; n < 2; n++) sonames[n] = obmm_libs[n];
    } else if (strncmp(name, "dclient_", 8) == 0 || strncmp(name, "dserver_", 8) == 0 ||
               strncmp(name, "get_client_debug", 8) == 0 || strncmp(name, "clear_client_debug", 8) == 0 ||
               strncmp(name, "get_server_debug", 8) == 0 || strncmp(name, "clear_server_debug", 8) == 0) {
        for (n = 0; n < sizeof(dlock_libs) / sizeof(dlock_libs[0]); n++) sonames[n] = dlock_libs[n];
    } else {
        return NULL;
    }
    for (size_t i = 0; i < n; i++) {
        void *h = dlopen(sonames[i], RTLD_LAZY | RTLD_NOLOAD);
        if (!h) continue;
        void *sym = real_sym_raw(h, name);
        dlclose(h);
        if (sym) return sym;
    }
    return NULL;
}

static void *real_sym(void *handle, const char *name) {
    void *sym = real_sym_raw(handle, name);
    if (!sym && (handle == RTLD_NEXT || handle == RTLD_DEFAULT)) sym = real_sym_target(name);
    return sym;
}

static int handle_is_target(void *handle) {
    if (handle == RTLD_DEFAULT || handle == RTLD_NEXT) return 1;
    struct link_map *lm = NULL;
    if (dlinfo(handle, RTLD_DI_LINKMAP, &lm) != 0 || !lm || !lm->l_name) return 0;
    const char *base = strrchr(lm->l_name, '/');
    base = base ? base + 1 : lm->l_name;
    static const char *targets[] = {"liburma", "libumq", "libuvs", "libubsocket", "liburpc",
                                    "libummu", "libobmm", "libdlock", "libulock"};
    for (size_t i = 0; i < sizeof(targets) / sizeof(targets[0]); i++) {
        if (strncmp(base, targets[i], strlen(targets[i])) == 0) return 1;
    }
    return 0;
}

static void *fail_null_errno(void) {
    errno = EINVAL;
    return NULL;
}

static void record_hit(const char *name) {
    const char *path = getenv("DCAT_HOOK_EVENT_FILE");
    if (!path || !path[0]) return;
    int fd = open(path, O_WRONLY | O_CREAT | O_APPEND, 0644);
    if (fd < 0) return;
    size_t len = strlen(name);
    char buf[128];
    if (len > sizeof(buf) - 2) len = sizeof(buf) - 2;
    memcpy(buf, name, len);
    buf[len] = '\n';
    ssize_t wr = write(fd, buf, len + 1);
    (void)wr;
    close(fd);
}

static int api_enabled(const char *name) {
    const char *list = getenv("DCAT_URMA_HOOK_API");
    if (!list || !list[0]) return 0;
    size_t nlen = strlen(name);
    const char *p = list;
    while (*p) {
        const char *c = strchr(p, ',');
        size_t len = c ? (size_t)(c - p) : strlen(p);
        while (len && (*p == ' ' || *p == '\t')) { p++; len--; }
        while (len && (p[len - 1] == ' ' || p[len - 1] == '\t')) len--;
        if (len == nlen && strncmp(p, name, nlen) == 0) return 1;
        if (!c) break;
        p = c + 1;
    }
    return 0;
}

static int should_fail(const char *name, atomic_long *counter) {
    if (!api_enabled(name)) return 0;
    const char *a = getenv("DCAT_URMA_HOOK_AFTER");
    long after = (a && a[0]) ? atol(a) : 0;
    long n = atomic_fetch_add(counter, 1) + 1;
    if (n > after) {
        record_hit(name);
        return 1;
    }
    return 0;
}

/* ---- create / import APIs return pointers (NULL on failure) ---- */
typedef void *(*create_jetty_fn)(void *, void *);
typedef void *(*create_jfr_fn)(void *, void *);
typedef void *(*create_jfs_fn)(void *, void *);
typedef void *(*create_jfc_fn)(void *, void *);
typedef void *(*import_jetty_fn)(void *, void *, void *);
/* ---- delete / unimport / bind APIs return urma_status_t (int) ---- */
typedef int (*status1_fn)(void *);
typedef int (*status2_fn)(void *, void *);

static atomic_long c_create_jetty, c_delete_jetty, c_import_jetty, c_unimport_jetty;
static atomic_long c_bind_jetty, c_unbind_jetty;
static atomic_long c_create_jfr, c_delete_jfr, c_create_jfs, c_delete_jfs;
static atomic_long c_create_jfc, c_delete_jfc;

void *urma_create_jetty(void *ctx, void *cfg) {
    static create_jetty_fn real;
    if (!real) real = (create_jetty_fn)real_sym(RTLD_NEXT, "urma_create_jetty");
    if (should_fail("create_jetty", &c_create_jetty)) return fail_null_errno();
    return real ? real(ctx, cfg) : fail_null_errno();
}

int urma_delete_jetty(void *jetty) {
    static status1_fn real;
    if (!real) real = (status1_fn)real_sym(RTLD_NEXT, "urma_delete_jetty");
    if (should_fail("delete_jetty", &c_delete_jetty)) return EINVAL;
    return real ? real(jetty) : EINVAL;
}

void *urma_import_jetty(void *ctx, void *rjetty, void *token) {
    static import_jetty_fn real;
    if (!real) real = (import_jetty_fn)real_sym(RTLD_NEXT, "urma_import_jetty");
    if (should_fail("import_jetty", &c_import_jetty)) return fail_null_errno();
    return real ? real(ctx, rjetty, token) : fail_null_errno();
}

int urma_unimport_jetty(void *tjetty) {
    static status1_fn real;
    if (!real) real = (status1_fn)real_sym(RTLD_NEXT, "urma_unimport_jetty");
    if (should_fail("unimport_jetty", &c_unimport_jetty)) return EINVAL;
    return real ? real(tjetty) : EINVAL;
}

int urma_bind_jetty(void *jetty, void *tjetty) {
    static status2_fn real;
    if (!real) real = (status2_fn)real_sym(RTLD_NEXT, "urma_bind_jetty");
    if (should_fail("bind_jetty", &c_bind_jetty)) return EINVAL;
    return real ? real(jetty, tjetty) : EINVAL;
}

int urma_unbind_jetty(void *jetty) {
    static status1_fn real;
    if (!real) real = (status1_fn)real_sym(RTLD_NEXT, "urma_unbind_jetty");
    if (should_fail("unbind_jetty", &c_unbind_jetty)) return EINVAL;
    return real ? real(jetty) : EINVAL;
}

void *urma_create_jfr(void *ctx, void *cfg) {
    static create_jfr_fn real;
    if (!real) real = (create_jfr_fn)real_sym(RTLD_NEXT, "urma_create_jfr");
    if (should_fail("create_jfr", &c_create_jfr)) return fail_null_errno();
    return real ? real(ctx, cfg) : fail_null_errno();
}

int urma_delete_jfr(void *jfr) {
    static status1_fn real;
    if (!real) real = (status1_fn)real_sym(RTLD_NEXT, "urma_delete_jfr");
    if (should_fail("delete_jfr", &c_delete_jfr)) return EINVAL;
    return real ? real(jfr) : EINVAL;
}

void *urma_create_jfs(void *ctx, void *cfg) {
    static create_jfs_fn real;
    if (!real) real = (create_jfs_fn)real_sym(RTLD_NEXT, "urma_create_jfs");
    if (should_fail("create_jfs", &c_create_jfs)) return fail_null_errno();
    return real ? real(ctx, cfg) : fail_null_errno();
}

int urma_delete_jfs(void *jfs) {
    static status1_fn real;
    if (!real) real = (status1_fn)real_sym(RTLD_NEXT, "urma_delete_jfs");
    if (should_fail("delete_jfs", &c_delete_jfs)) return EINVAL;
    return real ? real(jfs) : EINVAL;
}

void *urma_create_jfc(void *ctx, void *cfg) {
    static create_jfc_fn real;
    if (!real) real = (create_jfc_fn)real_sym(RTLD_NEXT, "urma_create_jfc");
    if (should_fail("create_jfc", &c_create_jfc)) return fail_null_errno();
    return real ? real(ctx, cfg) : fail_null_errno();
}

int urma_delete_jfc(void *jfc) {
    static status1_fn real;
    if (!real) real = (status1_fn)real_sym(RTLD_NEXT, "urma_delete_jfc");
    if (should_fail("delete_jfc", &c_delete_jfc)) return EINVAL;
    return real ? real(jfc) : EINVAL;
}

static int fail_errno(void) {
    errno = EINVAL;
    return -1;
}

static atomic_long c_modify_jfc, c_active_jfc, c_deactive_jfc, c_free_jfc;
static atomic_long c_modify_jfs, c_active_jfs, c_deactive_jfs, c_free_jfs;
static atomic_long c_modify_jfr, c_active_jfr, c_deactive_jfr, c_free_jfr;
static atomic_long c_active_jetty, c_deactive_jetty, c_free_jetty;
static atomic_long c_del_jfc_b, c_del_jfs_b, c_del_jfr_b, c_del_jetty_b;
static atomic_long c_import_jfr, c_import_jfr_ex, c_unimport_jfr;
static atomic_long c_import_jetty_ex, c_bind_jetty_ex;
static atomic_long c_advise_jetty, c_unadvise_jetty, c_advise_jfr, c_advise_jfr_async, c_unadvise_jfr;
static atomic_long c_get_tpn, c_modify_tp, c_get_tp_list, c_set_tp_attr, c_get_tp_attr, c_get_net_addr;
static atomic_long c_alloc_token, c_alloc_token_ex, c_free_token;
static atomic_long c_create_jgrp, c_delete_jgrp, c_create_notifier, c_delete_notifier;
static atomic_long c_umq_bind_info, c_umq_get_async, c_umq_cfg_get, c_umq_user_ctl;
static atomic_long c_uvs_create_agg, c_uvs_delete_agg, c_uvs_dev_name, c_uvs_set_topo, c_uvs_set_share_topo;
static atomic_long c_uvs_ins_main, c_uvs_ins_main_b, c_uvs_del_main, c_uvs_lookup_main, c_uvs_flush_main;
static atomic_long c_uvs_get_topo, c_uvs_get_topo_v2, c_uvs_get_path_set;

#define DEF_INT1(sym, tok, ctr) \
    int sym(void *a) { \
        static int (*real)(void *); \
        if (!real) real = (int (*)(void *))real_sym(RTLD_NEXT, #sym); \
        if (should_fail(tok, &ctr)) return fail_errno(); \
        return real ? real(a) : fail_errno(); \
    }
#define DEF_INT2(sym, tok, ctr) \
    int sym(void *a, void *b) { \
        static int (*real)(void *, void *); \
        if (!real) real = (int (*)(void *, void *))real_sym(RTLD_NEXT, #sym); \
        if (should_fail(tok, &ctr)) return fail_errno(); \
        return real ? real(a, b) : fail_errno(); \
    }
#define DEF_INT3(sym, tok, ctr) \
    int sym(void *a, void *b, void *c) { \
        static int (*real)(void *, void *, void *); \
        if (!real) real = (int (*)(void *, void *, void *))real_sym(RTLD_NEXT, #sym); \
        if (should_fail(tok, &ctr)) return fail_errno(); \
        return real ? real(a, b, c) : fail_errno(); \
    }
/* URMA urma_status_t APIs: failure must be a valid URMA status code (URMA_EINVAL = EINVAL). */
#define DEF_URMA_ST1(sym, tok, ctr) \
    int sym(void *a) { \
        static int (*real)(void *); \
        if (!real) real = (int (*)(void *))real_sym(RTLD_NEXT, #sym); \
        if (should_fail(tok, &ctr)) return EINVAL; \
        return real ? real(a) : EINVAL; \
    }
#define DEF_URMA_ST2(sym, tok, ctr) \
    int sym(void *a, void *b) { \
        static int (*real)(void *, void *); \
        if (!real) real = (int (*)(void *, void *))real_sym(RTLD_NEXT, #sym); \
        if (should_fail(tok, &ctr)) return EINVAL; \
        return real ? real(a, b) : EINVAL; \
    }
#define DEF_URMA_ST3(sym, tok, ctr) \
    int sym(void *a, void *b, void *c) { \
        static int (*real)(void *, void *, void *); \
        if (!real) real = (int (*)(void *, void *, void *))real_sym(RTLD_NEXT, #sym); \
        if (should_fail(tok, &ctr)) return EINVAL; \
        return real ? real(a, b, c) : EINVAL; \
    }
#define DEF_URMA_OPT(sym, tok, ctr) \
    int sym(void *obj, uint64_t opt, void *buf, uint32_t len) { \
        static int (*real)(void *, uint64_t, void *, uint32_t); \
        if (!real) real = (int (*)(void *, uint64_t, void *, uint32_t))real_sym(RTLD_NEXT, #sym); \
        if (should_fail(tok, &ctr)) return EINVAL; \
        return real ? real(obj, opt, buf, len) : EINVAL; \
    }

DEF_URMA_ST2(urma_modify_jfc, "modify_jfc", c_modify_jfc)
DEF_URMA_ST1(urma_active_jfc, "active_jfc", c_active_jfc)
DEF_URMA_ST1(urma_deactive_jfc, "deactive_jfc", c_deactive_jfc)
DEF_URMA_ST1(urma_free_jfc, "free_jfc", c_free_jfc)
DEF_URMA_ST2(urma_modify_jfs, "modify_jfs", c_modify_jfs)
DEF_URMA_ST1(urma_active_jfs, "active_jfs", c_active_jfs)
DEF_URMA_ST1(urma_deactive_jfs, "deactive_jfs", c_deactive_jfs)
DEF_URMA_ST1(urma_free_jfs, "free_jfs", c_free_jfs)
DEF_URMA_ST2(urma_modify_jfr, "modify_jfr", c_modify_jfr)
DEF_URMA_ST1(urma_active_jfr, "active_jfr", c_active_jfr)
DEF_URMA_ST1(urma_deactive_jfr, "deactive_jfr", c_deactive_jfr)
DEF_URMA_ST1(urma_free_jfr, "free_jfr", c_free_jfr)
DEF_URMA_ST1(urma_active_jetty, "active_jetty", c_active_jetty)
DEF_URMA_ST1(urma_deactive_jetty, "deactive_jetty", c_deactive_jetty)
DEF_URMA_ST1(urma_free_jetty, "free_jetty", c_free_jetty)

int urma_delete_jfc_batch(void *arr, int num, void **bad) {
    static int (*real)(void *, int, void **);
    if (!real) real = (int (*)(void *, int, void **))real_sym(RTLD_NEXT, "urma_delete_jfc_batch");
    if (should_fail("delete_jfc_batch", &c_del_jfc_b)) return EINVAL;
    return real ? real(arr, num, bad) : EINVAL;
}
int urma_delete_jfs_batch(void *arr, int num, void **bad) {
    static int (*real)(void *, int, void **);
    if (!real) real = (int (*)(void *, int, void **))real_sym(RTLD_NEXT, "urma_delete_jfs_batch");
    if (should_fail("delete_jfs_batch", &c_del_jfs_b)) return EINVAL;
    return real ? real(arr, num, bad) : EINVAL;
}
int urma_delete_jfr_batch(void *arr, int num, void **bad) {
    static int (*real)(void *, int, void **);
    if (!real) real = (int (*)(void *, int, void **))real_sym(RTLD_NEXT, "urma_delete_jfr_batch");
    if (should_fail("delete_jfr_batch", &c_del_jfr_b)) return EINVAL;
    return real ? real(arr, num, bad) : EINVAL;
}
int urma_delete_jetty_batch(void *arr, int num, void **bad) {
    static int (*real)(void *, int, void **);
    if (!real) real = (int (*)(void *, int, void **))real_sym(RTLD_NEXT, "urma_delete_jetty_batch");
    if (should_fail("delete_jetty_batch", &c_del_jetty_b)) return EINVAL;
    return real ? real(arr, num, bad) : EINVAL;
}

void *urma_import_jfr(void *ctx, void *rjfr, void *token) {
    static void *(*real)(void *, void *, void *);
    if (!real) real = (void *(*)(void *, void *, void *))real_sym(RTLD_NEXT, "urma_import_jfr");
    if (should_fail("import_jfr", &c_import_jfr)) return fail_null_errno();
    return real ? real(ctx, rjfr, token) : fail_null_errno();
}
void *urma_import_jfr_ex(void *ctx, void *rjfr, void *token, void *cfg) {
    static void *(*real)(void *, void *, void *, void *);
    if (!real) real = (void *(*)(void *, void *, void *, void *))real_sym(RTLD_NEXT, "urma_import_jfr_ex");
    if (should_fail("import_jfr_ex", &c_import_jfr_ex)) return fail_null_errno();
    return real ? real(ctx, rjfr, token, cfg) : fail_null_errno();
}
DEF_URMA_ST1(urma_unimport_jfr, "unimport_jfr", c_unimport_jfr)
void *urma_import_jetty_ex(void *ctx, void *rjetty, void *token, void *cfg) {
    static void *(*real)(void *, void *, void *, void *);
    if (!real) real = (void *(*)(void *, void *, void *, void *))real_sym(RTLD_NEXT, "urma_import_jetty_ex");
    if (should_fail("import_jetty_ex", &c_import_jetty_ex)) return fail_null_errno();
    return real ? real(ctx, rjetty, token, cfg) : fail_null_errno();
}
DEF_URMA_ST3(urma_bind_jetty_ex, "bind_jetty_ex", c_bind_jetty_ex)
DEF_URMA_ST2(urma_advise_jetty, "advise_jetty", c_advise_jetty)
DEF_URMA_ST2(urma_unadvise_jetty, "unadvise_jetty", c_unadvise_jetty)
DEF_URMA_ST2(urma_advise_jfr, "advise_jfr", c_advise_jfr)
int urma_advise_jfr_async(void *jfs, void *tjfr, void *cb, void *arg) {
    static int (*real)(void *, void *, void *, void *);
    if (!real) real = (int (*)(void *, void *, void *, void *))real_sym(RTLD_NEXT, "urma_advise_jfr_async");
    if (should_fail("advise_jfr_async", &c_advise_jfr_async)) return EINVAL;
    return real ? real(jfs, tjfr, cb, arg) : EINVAL;
}
DEF_URMA_ST2(urma_unadvise_jfr, "unadvise_jfr", c_unadvise_jfr)

int urma_get_tpn(void *jetty) {
    static int (*real)(void *);
    if (!real) real = (int (*)(void *))real_sym(RTLD_NEXT, "urma_get_tpn");
    if (should_fail("get_tpn", &c_get_tpn)) { errno = EINVAL; return -1; }
    if (!real) { errno = EINVAL; return -1; }
    return real(jetty);
}
int urma_modify_tp(void *ctx, uint32_t tpn, void *cfg, void *attr, uint32_t mask) {
    static int (*real)(void *, uint32_t, void *, void *, uint32_t);
    if (!real) real = (int (*)(void *, uint32_t, void *, void *, uint32_t))real_sym(RTLD_NEXT, "urma_modify_tp");
    if (should_fail("modify_tp", &c_modify_tp)) return EINVAL;
    return real ? real(ctx, tpn, cfg, attr, mask) : EINVAL;
}
int urma_get_tp_list(void *ctx, void *cfg, void *tp_cnt, void *tp_list) {
    static int (*real)(void *, void *, void *, void *);
    if (!real) real = (int (*)(void *, void *, void *, void *))real_sym(RTLD_NEXT, "urma_get_tp_list");
    if (should_fail("get_tp_list", &c_get_tp_list)) return EINVAL;
    return real ? real(ctx, cfg, tp_cnt, tp_list) : EINVAL;
}
int urma_set_tp_attr(const void *ctx, uint64_t handle, uint8_t cnt, uint32_t bitmap, const void *attr) {
    static int (*real)(const void *, uint64_t, uint8_t, uint32_t, const void *);
    if (!real) real = (int (*)(const void *, uint64_t, uint8_t, uint32_t, const void *))real_sym(RTLD_NEXT, "urma_set_tp_attr");
    if (should_fail("set_tp_attr", &c_set_tp_attr)) return EINVAL;
    return real ? real(ctx, handle, cnt, bitmap, attr) : EINVAL;
}
int urma_get_tp_attr(const void *ctx, uint64_t handle, uint8_t *cnt, uint32_t *bitmap, void *attr) {
    static int (*real)(const void *, uint64_t, uint8_t *, uint32_t *, void *);
    if (!real) real = (int (*)(const void *, uint64_t, uint8_t *, uint32_t *, void *))real_sym(RTLD_NEXT, "urma_get_tp_attr");
    if (should_fail("get_tp_attr", &c_get_tp_attr)) return EINVAL;
    return real ? real(ctx, handle, cnt, bitmap, attr) : EINVAL;
}
void *urma_get_net_addr_list(void *ctx, uint32_t *cnt) {
    static void *(*real)(void *, uint32_t *);
    if (!real) real = (void *(*)(void *, uint32_t *))real_sym(RTLD_NEXT, "urma_get_net_addr_list");
    if (should_fail("get_net_addr_list", &c_get_net_addr)) return fail_null_errno();
    return real ? real(ctx, cnt) : fail_null_errno();
}
void *urma_alloc_token_id(void *ctx) {
    static void *(*real)(void *);
    if (!real) real = (void *(*)(void *))real_sym(RTLD_NEXT, "urma_alloc_token_id");
    if (should_fail("alloc_token_id", &c_alloc_token)) return fail_null_errno();
    return real ? real(ctx) : fail_null_errno();
}
void *urma_alloc_token_id_ex(void *ctx, int flag) {
    static void *(*real)(void *, int);
    if (!real) real = (void *(*)(void *, int))real_sym(RTLD_NEXT, "urma_alloc_token_id_ex");
    if (should_fail("alloc_token_id_ex", &c_alloc_token_ex)) return fail_null_errno();
    return real ? real(ctx, flag) : fail_null_errno();
}
DEF_URMA_ST1(urma_free_token_id, "free_token_id", c_free_token)
void *urma_create_jetty_grp(void *ctx, void *cfg) {
    static void *(*real)(void *, void *);
    if (!real) real = (void *(*)(void *, void *))real_sym(RTLD_NEXT, "urma_create_jetty_grp");
    if (should_fail("create_jetty_grp", &c_create_jgrp)) return fail_null_errno();
    return real ? real(ctx, cfg) : fail_null_errno();
}
DEF_URMA_ST1(urma_delete_jetty_grp, "delete_jetty_grp", c_delete_jgrp)
void *urma_create_notifier(void *ctx) {
    static void *(*real)(void *);
    if (!real) real = (void *(*)(void *))real_sym(RTLD_NEXT, "urma_create_notifier");
    if (should_fail("create_notifier", &c_create_notifier)) return fail_null_errno();
    return real ? real(ctx) : fail_null_errno();
}
DEF_URMA_ST1(urma_delete_notifier, "delete_notifier", c_delete_notifier)

uint32_t umq_bind_info_get(uint64_t umqh, void *bind_info, uint32_t size) {
    static uint32_t (*real)(uint64_t, void *, uint32_t);
    if (!real) real = (uint32_t (*)(uint64_t, void *, uint32_t))real_sym(RTLD_NEXT, "umq_bind_info_get");
    if (should_fail("umq_bind_info_get", &c_umq_bind_info)) { errno = EINVAL; return 0; }
    if (!real) { errno = EINVAL; return 0; }
    return real(umqh, bind_info, size);
}
DEF_INT2(umq_get_async_event, "umq_get_async_event", c_umq_get_async)
int umq_cfg_get(uint64_t umqh, void *cfg) {
    static int (*real)(uint64_t, void *);
    if (!real) real = (int (*)(uint64_t, void *))real_sym(RTLD_NEXT, "umq_cfg_get");
    if (should_fail("umq_cfg_get", &c_umq_cfg_get)) return -1;
    return real ? real(umqh, cfg) : -1;
}
int umq_user_ctl(uint64_t umqh, void *in, void *out) {
    static int (*real)(uint64_t, void *, void *);
    if (!real) real = (int (*)(uint64_t, void *, void *))real_sym(RTLD_NEXT, "umq_user_ctl");
    if (should_fail("umq_user_ctl", &c_umq_user_ctl)) return -1;
    return real ? real(umqh, in, out) : -1;
}

int uvs_create_agg_dev(void *agg_eid, const char *dev_name) {
    static int (*real)(void *, const char *);
    if (!real) real = (int (*)(void *, const char *))real_sym(RTLD_NEXT, "uvs_create_agg_dev");
    if (should_fail("uvs_create_agg_dev", &c_uvs_create_agg)) return fail_errno();
    return real ? real(agg_eid, dev_name) : fail_errno();
}
DEF_INT1(uvs_delete_agg_dev, "uvs_delete_agg_dev", c_uvs_delete_agg)
int uvs_get_device_name_by_eid(void *eid, char *buf, size_t len) {
    static int (*real)(void *, char *, size_t);
    if (!real) real = (int (*)(void *, char *, size_t))real_sym(RTLD_NEXT, "uvs_get_device_name_by_eid");
    if (should_fail("uvs_get_device_name_by_eid", &c_uvs_dev_name)) return fail_errno();
    return real ? real(eid, buf, len) : fail_errno();
}
int uvs_set_topo_info(void *buf, uint32_t node_size, uint32_t node_num) {
    static int (*real)(void *, uint32_t, uint32_t);
    if (!real) real = (int (*)(void *, uint32_t, uint32_t))real_sym(RTLD_NEXT, "uvs_set_topo_info");
    if (should_fail("uvs_set_topo_info", &c_uvs_set_topo)) return fail_errno();
    return real ? real(buf, node_size, node_num) : fail_errno();
}
int uvs_set_share_topo_info(void *buf, uint32_t node_size, uint32_t node_num) {
    static int (*real)(void *, uint32_t, uint32_t);
    if (!real) real = (int (*)(void *, uint32_t, uint32_t))real_sym(RTLD_NEXT, "uvs_set_share_topo_info");
    if (should_fail("uvs_set_share_topo_info", &c_uvs_set_share_topo)) return fail_errno();
    return real ? real(buf, node_size, node_num) : fail_errno();
}
DEF_INT1(uvs_insert_main_ue_eid, "uvs_insert_main_ue_eid", c_uvs_ins_main)
DEF_INT1(uvs_insert_main_ue_eid_batch, "uvs_insert_main_ue_eid_batch", c_uvs_ins_main_b)
DEF_INT1(uvs_delete_main_ue_eid, "uvs_delete_main_ue_eid", c_uvs_del_main)
DEF_INT2(uvs_lookup_main_ue_eid, "uvs_lookup_main_ue_eid", c_uvs_lookup_main)
int uvs_flush_main_ue_eid(void) {
    static int (*real)(void);
    if (!real) real = (int (*)(void))real_sym(RTLD_NEXT, "uvs_flush_main_ue_eid");
    if (should_fail("uvs_flush_main_ue_eid", &c_uvs_flush_main)) return fail_errno();
    return real ? real() : fail_errno();
}
DEF_INT1(uvs_get_topo_info, "uvs_get_topo_info", c_uvs_get_topo)
DEF_INT2(uvs_get_topo_info_v2, "uvs_get_topo_info_v2", c_uvs_get_topo_v2)
int uvs_get_path_set(const void *src, const void *dst, int tp_type, int iodie_level, void *path_set) {
    static int (*real)(const void *, const void *, int, int, void *);
    if (!real) real = (int (*)(const void *, const void *, int, int, void *))real_sym(RTLD_NEXT, "uvs_get_path_set");
    if (should_fail("uvs_get_path_set", &c_uvs_get_path_set)) return fail_errno();
    return real ? real(src, dst, tp_type, iodie_level, path_set) : fail_errno();
}

static atomic_long c_get_device_list, c_get_eid_list, c_get_dev_by_name, c_query_dev;
static atomic_long c_umq_uninit, c_umq_tp_modify;
static atomic_long c_delete_module, c_init_module, c_finit_module;

void *urma_get_device_list(int *num_devices) {
    static void *(*real)(int *);
    if (!real) real = (void *(*)(int *))real_sym(RTLD_NEXT, "urma_get_device_list");
    if (should_fail("get_device_list", &c_get_device_list)) return fail_null_errno();
    return real ? real(num_devices) : fail_null_errno();
}
void *urma_get_eid_list(void *dev, uint32_t *cnt) {
    static void *(*real)(void *, uint32_t *);
    if (!real) real = (void *(*)(void *, uint32_t *))real_sym(RTLD_NEXT, "urma_get_eid_list");
    if (should_fail("get_eid_list", &c_get_eid_list)) return fail_null_errno();
    return real ? real(dev, cnt) : fail_null_errno();
}
void *urma_get_device_by_name(char *dev_name) {
    static void *(*real)(char *);
    if (!real) real = (void *(*)(char *))real_sym(RTLD_NEXT, "urma_get_device_by_name");
    if (should_fail("get_device_by_name", &c_get_dev_by_name)) return fail_null_errno();
    return real ? real(dev_name) : fail_null_errno();
}
DEF_URMA_ST2(urma_query_device, "query_device", c_query_dev)

void umq_uninit(void) {
    static void (*real)(void);
    if (!real) real = (void (*)(void))real_sym(RTLD_NEXT, "umq_uninit");
    if (should_fail("umq_uninit", &c_umq_uninit)) return;
    if (real) real();
}
int umq_transport_pool_resource_modify(uint64_t umqh, uint32_t tp_handle_idx) {
    static int (*real)(uint64_t, uint32_t);
    if (!real) real = (int (*)(uint64_t, uint32_t))real_sym(RTLD_NEXT, "umq_transport_pool_resource_modify");
    if (should_fail("umq_transport_pool_resource_modify", &c_umq_tp_modify)) return -1;
    return real ? real(umqh, tp_handle_idx) : -1;
}

int delete_module(const char *name, int flags) {
    static int (*real)(const char *, int);
    if (!real) real = (int (*)(const char *, int))real_sym(RTLD_NEXT, "delete_module");
    if (should_fail("delete_module", &c_delete_module)) return fail_errno();
    return real ? real(name, flags) : fail_errno();
}
int init_module(void *image, unsigned long len, const char *params) {
    static int (*real)(void *, unsigned long, const char *);
    if (!real) real = (int (*)(void *, unsigned long, const char *))real_sym(RTLD_NEXT, "init_module");
    if (should_fail("init_module", &c_init_module)) return fail_errno();
    return real ? real(image, len, params) : fail_errno();
}
int finit_module(int fd, const char *params, int flags) {
    static int (*real)(int, const char *, int);
    if (!real) real = (int (*)(int, const char *, int))real_sym(RTLD_NEXT, "finit_module");
    if (should_fail("finit_module", &c_finit_module)) return fail_errno();
    if (!real) { errno = ENOSYS; return -1; }
    return real(fd, params, flags);
}

static atomic_long c_create_jfce, c_delete_jfce;
static atomic_long c_alloc_jfc, c_alloc_jfs, c_alloc_jfr, c_alloc_jetty;
static atomic_long c_set_jfc_opt, c_get_jfc_opt, c_set_jfs_opt, c_get_jfs_opt;
static atomic_long c_set_jfr_opt, c_get_jfr_opt, c_set_jetty_opt, c_get_jetty_opt;
static atomic_long c_query_jfs, c_query_jfr, c_query_jetty, c_set_ctx_opt, c_get_rjetty, c_get_seg_ctx;
static atomic_long c_import_jetty_async, c_unimport_jetty_async, c_bind_jetty_async, c_unbind_jetty_async;
static atomic_long c_wait_jfc, c_ack_jfc, c_get_async_ev, c_ack_async_ev, c_wait_notify, c_ack_notify;
static atomic_long c_post_jfr_wr, c_flush_jfs, c_get_eid_by_ip, c_get_ip_by_eid;
static atomic_long c_umq_notify, c_umq_ack_int, c_umq_ack_async, c_umq_get_cq_ev, c_umq_int_fd, c_umq_rearm;
static atomic_long c_umq_tp_evfd, c_umq_dev_info, c_umq_mempool_refresh, c_umq_log_cfg;
static atomic_long c_umq_perf_start, c_umq_perf_stop, c_umq_trace_start, c_umq_trace_stop;
static atomic_long c_ubs_init, c_ubs_init_opt, c_ubs_uninit, c_ubs_set_logger, c_ubs_set_loglevel;
static atomic_long c_ubs_iobuf_alloc, c_ubs_iobuf_dealloc;

void *urma_create_jfce(void *ctx) {
    static void *(*real)(void *);
    if (!real) real = (void *(*)(void *))real_sym(RTLD_NEXT, "urma_create_jfce");
    if (should_fail("create_jfce", &c_create_jfce)) return fail_null_errno();
    return real ? real(ctx) : fail_null_errno();
}
DEF_URMA_ST1(urma_delete_jfce, "delete_jfce", c_delete_jfce)
DEF_URMA_ST3(urma_alloc_jfc, "alloc_jfc", c_alloc_jfc)
DEF_URMA_ST3(urma_alloc_jfs, "alloc_jfs", c_alloc_jfs)
DEF_URMA_ST3(urma_alloc_jfr, "alloc_jfr", c_alloc_jfr)
DEF_URMA_ST3(urma_alloc_jetty, "alloc_jetty", c_alloc_jetty)

#define DEF_OPT(sym, tok, ctr) \
    int sym(void *obj, uint64_t opt, void *buf, uint32_t len) { \
        static int (*real)(void *, uint64_t, void *, uint32_t); \
        if (!real) real = (int (*)(void *, uint64_t, void *, uint32_t))real_sym(RTLD_NEXT, #sym); \
        if (should_fail(tok, &ctr)) return fail_errno(); \
        return real ? real(obj, opt, buf, len) : fail_errno(); \
    }
DEF_URMA_OPT(urma_set_jfc_opt, "set_jfc_opt", c_set_jfc_opt)
DEF_URMA_OPT(urma_get_jfc_opt, "get_jfc_opt", c_get_jfc_opt)
DEF_URMA_OPT(urma_set_jfs_opt, "set_jfs_opt", c_set_jfs_opt)
DEF_URMA_OPT(urma_get_jfs_opt, "get_jfs_opt", c_get_jfs_opt)
DEF_URMA_OPT(urma_set_jfr_opt, "set_jfr_opt", c_set_jfr_opt)
DEF_URMA_OPT(urma_get_jfr_opt, "get_jfr_opt", c_get_jfr_opt)
DEF_URMA_OPT(urma_set_jetty_opt, "set_jetty_opt", c_set_jetty_opt)
DEF_URMA_OPT(urma_get_jetty_opt, "get_jetty_opt", c_get_jetty_opt)
DEF_URMA_ST3(urma_query_jfs, "query_jfs", c_query_jfs)
DEF_URMA_ST3(urma_query_jfr, "query_jfr", c_query_jfr)
DEF_URMA_ST3(urma_query_jetty, "query_jetty", c_query_jetty)
DEF_URMA_ST3(urma_get_rjetty, "get_rjetty", c_get_rjetty)
DEF_URMA_ST3(urma_get_seg_ctx, "get_seg_ctx", c_get_seg_ctx)
int urma_set_context_opt(void *ctx, int opt_name, const void *val, size_t len) {
    static int (*real)(void *, int, const void *, size_t);
    if (!real) real = (int (*)(void *, int, const void *, size_t))real_sym(RTLD_NEXT, "urma_set_context_opt");
    if (should_fail("set_context_opt", &c_set_ctx_opt)) return EINVAL;
    return real ? real(ctx, opt_name, val, len) : EINVAL;
}
void *urma_import_jetty_async(void *notifier, const void *rjetty, const void *token, uint64_t user_ctx, int timeout) {
    static void *(*real)(void *, const void *, const void *, uint64_t, int);
    if (!real) real = (void *(*)(void *, const void *, const void *, uint64_t, int))real_sym(RTLD_NEXT, "urma_import_jetty_async");
    if (should_fail("import_jetty_async", &c_import_jetty_async)) return fail_null_errno();
    return real ? real(notifier, rjetty, token, user_ctx, timeout) : fail_null_errno();
}
DEF_URMA_ST1(urma_unimport_jetty_async, "unimport_jetty_async", c_unimport_jetty_async)
int urma_bind_jetty_async(void *notifier, void *jetty, void *tjetty, uint64_t user_ctx, int timeout) {
    static int (*real)(void *, void *, void *, uint64_t, int);
    if (!real) real = (int (*)(void *, void *, void *, uint64_t, int))real_sym(RTLD_NEXT, "urma_bind_jetty_async");
    if (should_fail("bind_jetty_async", &c_bind_jetty_async)) return EINVAL;
    return real ? real(notifier, jetty, tjetty, user_ctx, timeout) : EINVAL;
}
DEF_URMA_ST1(urma_unbind_jetty_async, "unbind_jetty_async", c_unbind_jetty_async)
int urma_wait_jfc(void *jfce, uint32_t jfc_cnt, int timeout, void *jfc[]) {
    static int (*real)(void *, uint32_t, int, void *[]);
    if (!real) real = (int (*)(void *, uint32_t, int, void *[]))real_sym(RTLD_NEXT, "urma_wait_jfc");
    if (should_fail("wait_jfc", &c_wait_jfc)) { errno = EINVAL; return -1; }
    if (!real) { errno = EINVAL; return -1; }
    return real(jfce, jfc_cnt, timeout, jfc);
}
void urma_ack_jfc(void *jfc[], uint32_t nevents[], uint32_t jfc_cnt) {
    static void (*real)(void *[], uint32_t[], uint32_t);
    if (!real) real = (void (*)(void *[], uint32_t[], uint32_t))real_sym(RTLD_NEXT, "urma_ack_jfc");
    if (should_fail("ack_jfc", &c_ack_jfc)) return;
    if (real) real(jfc, nevents, jfc_cnt);
}
DEF_URMA_ST2(urma_get_async_event, "get_async_event", c_get_async_ev)
void urma_ack_async_event(void *event) {
    static void (*real)(void *);
    if (!real) real = (void (*)(void *))real_sym(RTLD_NEXT, "urma_ack_async_event");
    if (should_fail("ack_async_event", &c_ack_async_ev)) return;
    if (real) real(event);
}
int urma_wait_notify(void *notifier, uint32_t cnt, void *notify, int timeout) {
    static int (*real)(void *, uint32_t, void *, int);
    if (!real) real = (int (*)(void *, uint32_t, void *, int))real_sym(RTLD_NEXT, "urma_wait_notify");
    if (should_fail("wait_notify", &c_wait_notify)) { errno = EINVAL; return -1; }
    if (!real) { errno = EINVAL; return -1; }
    return real(notifier, cnt, notify, timeout);
}
int urma_ack_notify(void *ctx, uint32_t cnt, void *notify) {
    static int (*real)(void *, uint32_t, void *);
    if (!real) real = (int (*)(void *, uint32_t, void *))real_sym(RTLD_NEXT, "urma_ack_notify");
    if (should_fail("ack_notify", &c_ack_notify)) return EINVAL;
    return real ? real(ctx, cnt, notify) : EINVAL;
}
DEF_URMA_ST3(urma_post_jfr_wr, "post_jfr_wr", c_post_jfr_wr)
int urma_flush_jfs(void *jfs, int cr_cnt, void *cr) {
    static int (*real)(void *, int, void *);
    if (!real) real = (int (*)(void *, int, void *))real_sym(RTLD_NEXT, "urma_flush_jfs");
    if (should_fail("flush_jfs", &c_flush_jfs)) { errno = EINVAL; return -1; }
    if (!real) { errno = EINVAL; return -1; }
    return real(jfs, cr_cnt, cr);
}
DEF_URMA_ST3(urma_get_eid_by_ip, "get_eid_by_ip", c_get_eid_by_ip)
DEF_URMA_ST3(urma_get_ip_by_eid, "get_ip_by_eid", c_get_ip_by_eid)

void umq_notify(uint64_t umqh) {
    static void (*real)(uint64_t);
    if (!real) real = (void (*)(uint64_t))real_sym(RTLD_NEXT, "umq_notify");
    if (should_fail("umq_notify", &c_umq_notify)) return;
    if (real) real(umqh);
}
void umq_ack_interrupt(uint64_t umqh, uint32_t nevents, void *option) {
    static void (*real)(uint64_t, uint32_t, void *);
    if (!real) real = (void (*)(uint64_t, uint32_t, void *))real_sym(RTLD_NEXT, "umq_ack_interrupt");
    if (should_fail("umq_ack_interrupt", &c_umq_ack_int)) return;
    if (real) real(umqh, nevents, option);
}
void umq_ack_async_event(void *event) {
    static void (*real)(void *);
    if (!real) real = (void (*)(void *))real_sym(RTLD_NEXT, "umq_ack_async_event");
    if (should_fail("umq_ack_async_event", &c_umq_ack_async)) return;
    if (real) real(event);
}
int umq_get_cq_event(uint64_t umqh, void *option) {
    static int (*real)(uint64_t, void *);
    if (!real) real = (int (*)(uint64_t, void *))real_sym(RTLD_NEXT, "umq_get_cq_event");
    if (should_fail("umq_get_cq_event", &c_umq_get_cq_ev)) return -1;
    return real ? real(umqh, option) : -1;
}
int umq_rearm_interrupt(uint64_t umqh, int solicited, void *option) {
    static int (*real)(uint64_t, int, void *);
    if (!real) real = (int (*)(uint64_t, int, void *))real_sym(RTLD_NEXT, "umq_rearm_interrupt");
    if (should_fail("umq_rearm_interrupt", &c_umq_rearm)) return -1;
    return real ? real(umqh, solicited, option) : -1;
}
int umq_interrupt_fd_get(uint64_t umqh, void *option) {
    static int (*real)(uint64_t, void *);
    if (!real) real = (int (*)(uint64_t, void *))real_sym(RTLD_NEXT, "umq_interrupt_fd_get");
    if (should_fail("umq_interrupt_fd_get", &c_umq_int_fd)) return -1;
    return real ? real(umqh, option) : -1;
}
int umq_transport_pool_eventfd_get(uint64_t umqh) {
    static int (*real)(uint64_t);
    if (!real) real = (int (*)(uint64_t))real_sym(RTLD_NEXT, "umq_transport_pool_eventfd_get");
    if (should_fail("umq_transport_pool_eventfd_get", &c_umq_tp_evfd)) return -1;
    return real ? real(umqh) : -1;
}
int umq_dev_info_get(char *dev_name, int trans_mode, void *info) {
    static int (*real)(char *, int, void *);
    if (!real) real = (int (*)(char *, int, void *))real_sym(RTLD_NEXT, "umq_dev_info_get");
    if (should_fail("umq_dev_info_get", &c_umq_dev_info)) return -1;
    return real ? real(dev_name, trans_mode, info) : -1;
}
int umq_mempool_state_refresh(uint64_t umqh, uint32_t mempool_id) {
    static int (*real)(uint64_t, uint32_t);
    if (!real) real = (int (*)(uint64_t, uint32_t))real_sym(RTLD_NEXT, "umq_mempool_state_refresh");
    if (should_fail("umq_mempool_state_refresh", &c_umq_mempool_refresh)) return -1;
    return real ? real(umqh, mempool_id) : -1;
}
int umq_log_config_set(void *config) {
    static int (*real)(void *);
    if (!real) real = (int (*)(void *))real_sym(RTLD_NEXT, "umq_log_config_set");
    if (should_fail("umq_log_config_set", &c_umq_log_cfg)) return -1;
    return real ? real(config) : -1;
}
int umq_stats_perf_start(void) {
    static int (*real)(void);
    if (!real) real = (int (*)(void))real_sym(RTLD_NEXT, "umq_stats_perf_start");
    if (should_fail("umq_stats_perf_start", &c_umq_perf_start)) return -1;
    return real ? real() : -1;
}
int umq_stats_perf_stop(void) {
    static int (*real)(void);
    if (!real) real = (int (*)(void))real_sym(RTLD_NEXT, "umq_stats_perf_stop");
    if (should_fail("umq_stats_perf_stop", &c_umq_perf_stop)) return -1;
    return real ? real() : -1;
}
DEF_INT1(umq_stats_trace_start, "umq_stats_trace_start", c_umq_trace_start)
int umq_stats_trace_stop(void) {
    static int (*real)(void);
    if (!real) real = (int (*)(void))real_sym(RTLD_NEXT, "umq_stats_trace_stop");
    if (should_fail("umq_stats_trace_stop", &c_umq_trace_stop)) return -1;
    return real ? real() : -1;
}

int ubsocket_init(void *options) {
    static int (*real)(void *);
    if (!real) real = (int (*)(void *))real_sym(RTLD_NEXT, "ubsocket_init");
    if (should_fail("ubsocket_init", &c_ubs_init)) return -1;
    return real ? real(options) : -1;
}
int ubsocket_init_options(void *options) {
    static int (*real)(void *);
    if (!real) real = (int (*)(void *))real_sym(RTLD_NEXT, "ubsocket_init_options");
    if (should_fail("ubsocket_init_options", &c_ubs_init_opt)) return -1;
    return real ? real(options) : -1;
}
void ubsocket_uninit(void) {
    static void (*real)(void);
    if (!real) real = (void (*)(void))real_sym(RTLD_NEXT, "ubsocket_uninit");
    if (should_fail("ubsocket_uninit", &c_ubs_uninit)) return;
    if (real) real();
}
int ubsocket_set_logger(void *func) {
    static int (*real)(void *);
    if (!real) real = (int (*)(void *))real_sym(RTLD_NEXT, "ubsocket_set_logger");
    if (should_fail("ubsocket_set_logger", &c_ubs_set_logger)) return -1;
    return real ? real(func) : -1;
}
int ubsocket_set_log_level(int level) {
    static int (*real)(int);
    if (!real) real = (int (*)(int))real_sym(RTLD_NEXT, "ubsocket_set_log_level");
    if (should_fail("ubsocket_set_log_level", &c_ubs_set_loglevel)) return -1;
    return real ? real(level) : -1;
}
void *ubsocket_iobuf_allocate(size_t size, uint32_t flags) {
    static void *(*real)(size_t, uint32_t);
    if (!real) real = (void *(*)(size_t, uint32_t))real_sym(RTLD_NEXT, "ubsocket_iobuf_allocate");
    if (should_fail("ubsocket_iobuf_allocate", &c_ubs_iobuf_alloc)) return fail_null_errno();
    return real ? real(size, flags) : fail_null_errno();
}
void ubsocket_iobuf_deallocate(void *addr) {
    static void (*real)(void *);
    if (!real) real = (void (*)(void *))real_sym(RTLD_NEXT, "ubsocket_iobuf_deallocate");
    if (should_fail("ubsocket_iobuf_deallocate", &c_ubs_iobuf_dealloc)) return;
    if (real) real(addr);
}

static atomic_long c_urpc_init, c_urpc_uninit, c_urpc_alloc_reg, c_urpc_alloc_unreg;
static atomic_long c_urpc_ch_create, c_urpc_ch_destroy, c_urpc_ch_cfg_get, c_urpc_ch_cfg_set;
static atomic_long c_urpc_srv_attach, c_urpc_srv_refresh, c_urpc_srv_detach, c_urpc_srv_start;
static atomic_long c_urpc_q_create, c_urpc_q_destroy, c_urpc_q_modify, c_urpc_q_rx_post;
static atomic_long c_urpc_f_reg, c_urpc_f_unreg, c_urpc_f_call, c_urpc_f_poll, c_urpc_f_id_get;
static atomic_long c_urpc_mem_reg, c_urpc_mem_unreg, c_urpc_mem_ena, c_urpc_mem_dis;
static atomic_long c_urpc_log_set, c_urpc_log_get, c_urpc_async_get, c_urpc_async_fd, c_urpc_ctrl_cb;
static atomic_long c_urpc_perf_reg, c_urpc_perf_unreg;
static atomic_long c_dl_lib_init, c_dl_lib_deinit, c_dl_srv_lib_init, c_dl_srv_lib_deinit;
static atomic_long c_dl_dbg_get, c_dl_dbg_clr, c_dl_srv_dbg_get, c_dl_srv_dbg_clr;

int urpc_init(void *cfg) {
    static int (*real)(void *);
    if (!real) real = (int (*)(void *))real_sym(RTLD_NEXT, "urpc_init");
    if (should_fail("urpc_init", &c_urpc_init)) return -1;
    return real ? real(cfg) : -1;
}
void urpc_uninit(void) {
    static void (*real)(void);
    if (!real) real = (void (*)(void))real_sym(RTLD_NEXT, "urpc_uninit");
    if (should_fail("urpc_uninit", &c_urpc_uninit)) return;
    if (real) real();
}
DEF_INT1(urpc_allocator_register, "urpc_allocator_register", c_urpc_alloc_reg)
int urpc_allocator_unregister(void) {
    static int (*real)(void);
    if (!real) real = (int (*)(void))real_sym(RTLD_NEXT, "urpc_allocator_unregister");
    if (should_fail("urpc_allocator_unregister", &c_urpc_alloc_unreg)) return -1;
    return real ? real() : -1;
}
uint32_t urpc_channel_create(void) {
    static uint32_t (*real)(void);
    if (!real) real = (uint32_t (*)(void))real_sym(RTLD_NEXT, "urpc_channel_create");
    if (should_fail("urpc_channel_create", &c_urpc_ch_create)) { errno = EINVAL; return UINT32_MAX; }
    if (!real) { errno = EINVAL; return UINT32_MAX; }
    return real();
}
int urpc_channel_destroy(uint32_t chid) {
    static int (*real)(uint32_t);
    if (!real) real = (int (*)(uint32_t))real_sym(RTLD_NEXT, "urpc_channel_destroy");
    if (should_fail("urpc_channel_destroy", &c_urpc_ch_destroy)) return -1;
    return real ? real(chid) : -1;
}
int urpc_channel_cfg_get(uint32_t chid, void *cfg) {
    static int (*real)(uint32_t, void *);
    if (!real) real = (int (*)(uint32_t, void *))real_sym(RTLD_NEXT, "urpc_channel_cfg_get");
    if (should_fail("urpc_channel_cfg_get", &c_urpc_ch_cfg_get)) return -1;
    return real ? real(chid, cfg) : -1;
}
int urpc_channel_cfg_set(uint32_t chid, void *cfg) {
    static int (*real)(uint32_t, void *);
    if (!real) real = (int (*)(uint32_t, void *))real_sym(RTLD_NEXT, "urpc_channel_cfg_set");
    if (should_fail("urpc_channel_cfg_set", &c_urpc_ch_cfg_set)) return -1;
    return real ? real(chid, cfg) : -1;
}
int urpc_channel_server_attach(uint32_t chid, void *srv, void *opt) {
    static int (*real)(uint32_t, void *, void *);
    if (!real) real = (int (*)(uint32_t, void *, void *))real_sym(RTLD_NEXT, "urpc_channel_server_attach");
    if (should_fail("urpc_channel_server_attach", &c_urpc_srv_attach)) return -1;
    return real ? real(chid, srv, opt) : -1;
}
int urpc_channel_server_refresh(uint32_t chid, void *opt) {
    static int (*real)(uint32_t, void *);
    if (!real) real = (int (*)(uint32_t, void *))real_sym(RTLD_NEXT, "urpc_channel_server_refresh");
    if (should_fail("urpc_channel_server_refresh", &c_urpc_srv_refresh)) return -1;
    return real ? real(chid, opt) : -1;
}
int urpc_channel_server_detach(uint32_t chid, void *srv, void *opt) {
    static int (*real)(uint32_t, void *, void *);
    if (!real) real = (int (*)(uint32_t, void *, void *))real_sym(RTLD_NEXT, "urpc_channel_server_detach");
    if (should_fail("urpc_channel_server_detach", &c_urpc_srv_detach)) return -1;
    return real ? real(chid, srv, opt) : -1;
}
DEF_INT1(urpc_server_start, "urpc_server_start", c_urpc_srv_start)
uint64_t urpc_queue_create(int trans_mode, void *cfg) {
    static uint64_t (*real)(int, void *);
    if (!real) real = (uint64_t (*)(int, void *))real_sym(RTLD_NEXT, "urpc_queue_create");
    if (should_fail("urpc_queue_create", &c_urpc_q_create)) { errno = EINVAL; return 0; }
    if (!real) { errno = EINVAL; return 0; }
    return real(trans_mode, cfg);
}
int urpc_queue_destroy(uint64_t qh) {
    static int (*real)(uint64_t);
    if (!real) real = (int (*)(uint64_t))real_sym(RTLD_NEXT, "urpc_queue_destroy");
    if (should_fail("urpc_queue_destroy", &c_urpc_q_destroy)) return -1;
    return real ? real(qh) : -1;
}
int urpc_queue_modify(uint64_t qh, int status) {
    static int (*real)(uint64_t, int);
    if (!real) real = (int (*)(uint64_t, int))real_sym(RTLD_NEXT, "urpc_queue_modify");
    if (should_fail("urpc_queue_modify", &c_urpc_q_modify)) return -1;
    return real ? real(qh, status) : -1;
}
int urpc_queue_rx_post(uint64_t qh, void *args, uint32_t num) {
    static int (*real)(uint64_t, void *, uint32_t);
    if (!real) real = (int (*)(uint64_t, void *, uint32_t))real_sym(RTLD_NEXT, "urpc_queue_rx_post");
    if (should_fail("urpc_queue_rx_post", &c_urpc_q_rx_post)) return -1;
    return real ? real(qh, args, num) : -1;
}
DEF_INT2(urpc_func_register, "urpc_func_register", c_urpc_f_reg)
int urpc_func_unregister(uint64_t func_id) {
    static int (*real)(uint64_t);
    if (!real) real = (int (*)(uint64_t))real_sym(RTLD_NEXT, "urpc_func_unregister");
    if (should_fail("urpc_func_unregister", &c_urpc_f_unreg)) return -1;
    return real ? real(func_id) : -1;
}
uint64_t urpc_func_call(uint32_t chid, void *wr, void *opt) {
    static uint64_t (*real)(uint32_t, void *, void *);
    if (!real) real = (uint64_t (*)(uint32_t, void *, void *))real_sym(RTLD_NEXT, "urpc_func_call");
    if (should_fail("urpc_func_call", &c_urpc_f_call)) { errno = EINVAL; return UINT64_MAX; }
    if (!real) { errno = EINVAL; return UINT64_MAX; }
    return real(chid, wr, opt);
}
int urpc_func_poll(uint32_t chid, void *opt, void *msg, uint32_t num) {
    static int (*real)(uint32_t, void *, void *, uint32_t);
    if (!real) real = (int (*)(uint32_t, void *, void *, uint32_t))real_sym(RTLD_NEXT, "urpc_func_poll");
    if (should_fail("urpc_func_poll", &c_urpc_f_poll)) return -1;
    return real ? real(chid, opt, msg, num) : -1;
}
uint64_t urpc_func_id_get(uint32_t chid, const char *name) {
    static uint64_t (*real)(uint32_t, const char *);
    if (!real) real = (uint64_t (*)(uint32_t, const char *))real_sym(RTLD_NEXT, "urpc_func_id_get");
    if (should_fail("urpc_func_id_get", &c_urpc_f_id_get)) { errno = EINVAL; return UINT64_MAX; }
    if (!real) { errno = EINVAL; return UINT64_MAX; }
    return real(chid, name);
}
uint64_t urpc_mem_seg_register(uint64_t va, uint64_t len) {
    static uint64_t (*real)(uint64_t, uint64_t);
    if (!real) real = (uint64_t (*)(uint64_t, uint64_t))real_sym(RTLD_NEXT, "urpc_mem_seg_register");
    if (should_fail("urpc_mem_seg_register", &c_urpc_mem_reg)) { errno = EINVAL; return 0; }
    if (!real) { errno = EINVAL; return 0; }
    return real(va, len);
}
int urpc_mem_seg_unregister(uint64_t mem_h) {
    static int (*real)(uint64_t);
    if (!real) real = (int (*)(uint64_t))real_sym(RTLD_NEXT, "urpc_mem_seg_unregister");
    if (should_fail("urpc_mem_seg_unregister", &c_urpc_mem_unreg)) return -1;
    return real ? real(mem_h) : -1;
}
int urpc_mem_seg_remote_access_enable(uint32_t chid, uint64_t mem_h) {
    static int (*real)(uint32_t, uint64_t);
    if (!real) real = (int (*)(uint32_t, uint64_t))real_sym(RTLD_NEXT, "urpc_mem_seg_remote_access_enable");
    if (should_fail("urpc_mem_seg_remote_access_enable", &c_urpc_mem_ena)) return -1;
    return real ? real(chid, mem_h) : -1;
}
int urpc_mem_seg_remote_access_disable(uint32_t chid, uint64_t mem_h) {
    static int (*real)(uint32_t, uint64_t);
    if (!real) real = (int (*)(uint32_t, uint64_t))real_sym(RTLD_NEXT, "urpc_mem_seg_remote_access_disable");
    if (should_fail("urpc_mem_seg_remote_access_disable", &c_urpc_mem_dis)) return -1;
    return real ? real(chid, mem_h) : -1;
}
DEF_INT1(urpc_log_config_set, "urpc_log_config_set", c_urpc_log_set)
DEF_INT1(urpc_log_config_get, "urpc_log_config_get", c_urpc_log_get)
int urpc_async_event_get(void *events, int num) {
    static int (*real)(void *, int);
    if (!real) real = (int (*)(void *, int))real_sym(RTLD_NEXT, "urpc_async_event_get");
    if (should_fail("urpc_async_event_get", &c_urpc_async_get)) return -1;
    return real ? real(events, num) : -1;
}
int urpc_async_event_fd_get(void) {
    static int (*real)(void);
    if (!real) real = (int (*)(void))real_sym(RTLD_NEXT, "urpc_async_event_fd_get");
    if (should_fail("urpc_async_event_fd_get", &c_urpc_async_fd)) return -1;
    return real ? real() : -1;
}
DEF_INT1(urpc_ctrl_msg_cb_register, "urpc_ctrl_msg_cb_register", c_urpc_ctrl_cb)
DEF_INT1(urpc_perf_recorder_register, "urpc_perf_recorder_register", c_urpc_perf_reg)
int urpc_perf_recorder_unregister(void) {
    static int (*real)(void);
    if (!real) real = (int (*)(void))real_sym(RTLD_NEXT, "urpc_perf_recorder_unregister");
    if (should_fail("urpc_perf_recorder_unregister", &c_urpc_perf_unreg)) return -1;
    return real ? real() : -1;
}

/* ---- DLock (only library-unique symbols; generic lock/client/server names are NOT hooked) ---- */
int dclient_lib_init(const void *p_client_cfg) {
    static int (*real)(const void *);
    if (!real) real = (int (*)(const void *))real_sym(RTLD_NEXT, "dclient_lib_init");
    if (should_fail("dclient_lib_init", &c_dl_lib_init)) return fail_errno();
    return real ? real(p_client_cfg) : fail_errno();
}
void dclient_lib_deinit(void) {
    static void (*real)(void);
    if (!real) real = (void (*)(void))real_sym(RTLD_NEXT, "dclient_lib_deinit");
    if (should_fail("dclient_lib_deinit", &c_dl_lib_deinit)) return;
    if (real) real();
}
int dserver_lib_init(unsigned int max_server_num) {
    static int (*real)(unsigned int);
    if (!real) real = (int (*)(unsigned int))real_sym(RTLD_NEXT, "dserver_lib_init");
    if (should_fail("dserver_lib_init", &c_dl_srv_lib_init)) return fail_errno();
    return real ? real(max_server_num) : fail_errno();
}
void dserver_lib_deinit(void) {
    static void (*real)(void);
    if (!real) real = (void (*)(void))real_sym(RTLD_NEXT, "dserver_lib_deinit");
    if (should_fail("dserver_lib_deinit", &c_dl_srv_lib_deinit)) return;
    if (real) real();
}
int get_client_debug_stats(int client_id, void *stats) {
    static int (*real)(int, void *);
    if (!real) real = (int (*)(int, void *))real_sym(RTLD_NEXT, "get_client_debug_stats");
    if (should_fail("get_client_debug_stats", &c_dl_dbg_get)) return fail_errno();
    return real ? real(client_id, stats) : fail_errno();
}
int clear_client_debug_stats(int client_id) {
    static int (*real)(int);
    if (!real) real = (int (*)(int))real_sym(RTLD_NEXT, "clear_client_debug_stats");
    if (should_fail("clear_client_debug_stats", &c_dl_dbg_clr)) return fail_errno();
    return real ? real(client_id) : fail_errno();
}
int get_server_debug_stats(int server_id, void *stats) {
    static int (*real)(int, void *);
    if (!real) real = (int (*)(int, void *))real_sym(RTLD_NEXT, "get_server_debug_stats");
    if (should_fail("get_server_debug_stats", &c_dl_srv_dbg_get)) return fail_errno();
    return real ? real(server_id, stats) : fail_errno();
}
int clear_server_debug_stats(int server_id) {
    static int (*real)(int);
    if (!real) real = (int (*)(int))real_sym(RTLD_NEXT, "clear_server_debug_stats");
    if (should_fail("clear_server_debug_stats", &c_dl_srv_dbg_clr)) return fail_errno();
    return real ? real(server_id) : fail_errno();
}

static atomic_long c_urma_init, c_urma_uninit, c_create_context, c_delete_context;
static atomic_long c_modify_jetty, c_register_seg, c_unregister_seg, c_import_seg, c_unimport_seg;
static atomic_long c_post_send, c_post_recv, c_post_jfs, c_poll_jfc, c_rearm_jfc, c_flush_jetty;
static atomic_long c_umq_init, c_umq_create, c_umq_destroy, c_umq_bind, c_umq_unbind;
static atomic_long c_umq_post, c_umq_poll, c_umq_enqueue, c_umq_dev_add, c_umq_route_list;
static atomic_long c_umq_state_set, c_umq_tp_create, c_umq_tp_destroy, c_umq_mempool_get;
static atomic_long c_ummu_alloc_tid, c_ummu_free_tid, c_ummu_grant, c_ummu_ungrant, c_ummu_ungrant_tok;
static atomic_long c_obmm_export, c_obmm_unexport, c_obmm_export_uaddr, c_obmm_import, c_obmm_unimport;
static atomic_long c_obmm_preimport, c_obmm_unpreimport, c_obmm_set_owner, c_obmm_q_memid, c_obmm_q_pa;
static atomic_long c_obmm_sw_beg_imp, c_obmm_sw_beg_exp, c_obmm_sw_end;

/* ---- extra URMA APIs ---- */
int urma_init(void *conf) {
    static int (*real)(void *);
    if (!real) real = (int (*)(void *))real_sym(RTLD_NEXT, "urma_init");
    if (should_fail("urma_init", &c_urma_init)) return EINVAL;
    return real ? real(conf) : EINVAL;
}

int urma_uninit(void) {
    static int (*real)(void);
    if (!real) real = (int (*)(void))real_sym(RTLD_NEXT, "urma_uninit");
    if (should_fail("urma_uninit", &c_urma_uninit)) return EINVAL;
    return real ? real() : EINVAL;
}

void *urma_create_context(void *dev, uint32_t eid_index) {
    static void *(*real)(void *, uint32_t);
    if (!real) real = (void *(*)(void *, uint32_t))real_sym(RTLD_NEXT, "urma_create_context");
    if (should_fail("create_context", &c_create_context)) return fail_null_errno();
    return real ? real(dev, eid_index) : fail_null_errno();
}

int urma_delete_context(void *ctx) {
    static int (*real)(void *);
    if (!real) real = (int (*)(void *))real_sym(RTLD_NEXT, "urma_delete_context");
    if (should_fail("delete_context", &c_delete_context)) return EINVAL;
    return real ? real(ctx) : EINVAL;
}

int urma_modify_jetty(void *jetty, void *attr) {
    static int (*real)(void *, void *);
    if (!real) real = (int (*)(void *, void *))real_sym(RTLD_NEXT, "urma_modify_jetty");
    if (should_fail("modify_jetty", &c_modify_jetty)) return EINVAL;
    return real ? real(jetty, attr) : EINVAL;
}

void *urma_register_seg(void *ctx, void *seg_cfg) {
    static void *(*real)(void *, void *);
    if (!real) real = (void *(*)(void *, void *))real_sym(RTLD_NEXT, "urma_register_seg");
    if (should_fail("register_seg", &c_register_seg)) return fail_null_errno();
    return real ? real(ctx, seg_cfg) : fail_null_errno();
}

int urma_unregister_seg(void *target_seg) {
    static int (*real)(void *);
    if (!real) real = (int (*)(void *))real_sym(RTLD_NEXT, "urma_unregister_seg");
    if (should_fail("unregister_seg", &c_unregister_seg)) return EINVAL;
    return real ? real(target_seg) : EINVAL;
}

void *urma_import_seg(void *ctx, void *seg, void *token_value, uint64_t addr, int flag) {
    static void *(*real)(void *, void *, void *, uint64_t, int);
    if (!real) real = (void *(*)(void *, void *, void *, uint64_t, int))real_sym(RTLD_NEXT, "urma_import_seg");
    if (should_fail("import_seg", &c_import_seg)) return fail_null_errno();
    return real ? real(ctx, seg, token_value, addr, flag) : fail_null_errno();
}

int urma_unimport_seg(void *tseg) {
    static int (*real)(void *);
    if (!real) real = (int (*)(void *))real_sym(RTLD_NEXT, "urma_unimport_seg");
    if (should_fail("unimport_seg", &c_unimport_seg)) return EINVAL;
    return real ? real(tseg) : EINVAL;
}

int urma_post_jetty_send_wr(void *jetty, void *wr, void **bad_wr) {
    static int (*real)(void *, void *, void **);
    if (!real) real = (int (*)(void *, void *, void **))real_sym(RTLD_NEXT, "urma_post_jetty_send_wr");
    if (should_fail("post_jetty_send_wr", &c_post_send)) return EINVAL;
    return real ? real(jetty, wr, bad_wr) : EINVAL;
}

int urma_post_jetty_recv_wr(void *jetty, void *wr, void **bad_wr) {
    static int (*real)(void *, void *, void **);
    if (!real) real = (int (*)(void *, void *, void **))real_sym(RTLD_NEXT, "urma_post_jetty_recv_wr");
    if (should_fail("post_jetty_recv_wr", &c_post_recv)) return EINVAL;
    return real ? real(jetty, wr, bad_wr) : EINVAL;
}

int urma_post_jfs_wr(void *jfs, void *wr, void **bad_wr) {
    static int (*real)(void *, void *, void **);
    if (!real) real = (int (*)(void *, void *, void **))real_sym(RTLD_NEXT, "urma_post_jfs_wr");
    if (should_fail("post_jfs_wr", &c_post_jfs)) return EINVAL;
    return real ? real(jfs, wr, bad_wr) : EINVAL;
}

int urma_poll_jfc(void *jfc, int cr_cnt, void *cr) {
    static int (*real)(void *, int, void *);
    if (!real) real = (int (*)(void *, int, void *))real_sym(RTLD_NEXT, "urma_poll_jfc");
    if (should_fail("poll_jfc", &c_poll_jfc)) { errno = EINVAL; return -1; }
    if (!real) { errno = EINVAL; return -1; }
    return real(jfc, cr_cnt, cr);
}

int urma_rearm_jfc(void *jfc, int solicited_only) {
    static int (*real)(void *, int);
    if (!real) real = (int (*)(void *, int))real_sym(RTLD_NEXT, "urma_rearm_jfc");
    if (should_fail("rearm_jfc", &c_rearm_jfc)) return EINVAL;
    return real ? real(jfc, solicited_only) : EINVAL;
}

int urma_flush_jetty(void *jetty, int cr_cnt, void *cr) {
    static int (*real)(void *, int, void *);
    if (!real) real = (int (*)(void *, int, void *))real_sym(RTLD_NEXT, "urma_flush_jetty");
    if (should_fail("flush_jetty", &c_flush_jetty)) { errno = EINVAL; return -1; }
    if (!real) { errno = EINVAL; return -1; }
    return real(jetty, cr_cnt, cr);
}

/* ---- UMQ APIs ---- */
int umq_init(void *cfg) {
    static int (*real)(void *);
    if (!real) real = (int (*)(void *))real_sym(RTLD_NEXT, "umq_init");
    if (should_fail("umq_init", &c_umq_init)) return -1;
    return real ? real(cfg) : -1;
}

uint64_t umq_create(void *option) {
    static uint64_t (*real)(void *);
    if (!real) real = (uint64_t (*)(void *))real_sym(RTLD_NEXT, "umq_create");
    if (should_fail("umq_create", &c_umq_create)) { errno = EINVAL; return 0; }
    if (!real) { errno = EINVAL; return 0; }
    return real(option);
}

int umq_destroy(uint64_t umqh) {
    static int (*real)(uint64_t);
    if (!real) real = (int (*)(uint64_t))real_sym(RTLD_NEXT, "umq_destroy");
    if (should_fail("umq_destroy", &c_umq_destroy)) return -1;
    return real ? real(umqh) : -1;
}

int umq_bind(uint64_t umqh, void *bind_info, uint32_t size) {
    static int (*real)(uint64_t, void *, uint32_t);
    if (!real) real = (int (*)(uint64_t, void *, uint32_t))real_sym(RTLD_NEXT, "umq_bind");
    if (should_fail("umq_bind", &c_umq_bind)) return -1;
    return real ? real(umqh, bind_info, size) : -1;
}

int umq_unbind(uint64_t umqh) {
    static int (*real)(uint64_t);
    if (!real) real = (int (*)(uint64_t))real_sym(RTLD_NEXT, "umq_unbind");
    if (should_fail("umq_unbind", &c_umq_unbind)) return -1;
    return real ? real(umqh) : -1;
}

int umq_post(uint64_t umqh, void *qbuf, void *option, void **bad_qbuf) {
    static int (*real)(uint64_t, void *, void *, void **);
    if (!real) real = (int (*)(uint64_t, void *, void *, void **))real_sym(RTLD_NEXT, "umq_post");
    if (should_fail("umq_post", &c_umq_post)) return -1;
    return real ? real(umqh, qbuf, option, bad_qbuf) : -1;
}

int umq_poll(uint64_t umqh, void *option, void **buf, uint32_t max_buf_count) {
    static int (*real)(uint64_t, void *, void **, uint32_t);
    if (!real) real = (int (*)(uint64_t, void *, void **, uint32_t))real_sym(RTLD_NEXT, "umq_poll");
    if (should_fail("umq_poll", &c_umq_poll)) return -1;
    return real ? real(umqh, option, buf, max_buf_count) : -1;
}

int umq_enqueue(uint64_t umqh, void *qbuf, void **bad_qbuf) {
    static int (*real)(uint64_t, void *, void **);
    if (!real) real = (int (*)(uint64_t, void *, void **))real_sym(RTLD_NEXT, "umq_enqueue");
    if (should_fail("umq_enqueue", &c_umq_enqueue)) return -1;
    return real ? real(umqh, qbuf, bad_qbuf) : -1;
}

int umq_dev_add(void *trans_info) {
    static int (*real)(void *);
    if (!real) real = (int (*)(void *))real_sym(RTLD_NEXT, "umq_dev_add");
    if (should_fail("umq_dev_add", &c_umq_dev_add)) return -1;
    return real ? real(trans_info) : -1;
}

int umq_get_route_list(void *route_key, int trans_mode, void *route_list) {
    static int (*real)(void *, int, void *);
    if (!real) real = (int (*)(void *, int, void *))real_sym(RTLD_NEXT, "umq_get_route_list");
    if (should_fail("umq_get_route_list", &c_umq_route_list)) return -1;
    return real ? real(route_key, trans_mode, route_list) : -1;
}

int umq_state_set(uint64_t umqh, int state) {
    static int (*real)(uint64_t, int);
    if (!real) real = (int (*)(uint64_t, int))real_sym(RTLD_NEXT, "umq_state_set");
    if (should_fail("umq_state_set", &c_umq_state_set)) return -1;
    return real ? real(umqh, state) : -1;
}

uint32_t umq_transport_pool_resource_create(uint64_t umqh, void *option) {
    static uint32_t (*real)(uint64_t, void *);
    if (!real) real = (uint32_t (*)(uint64_t, void *))real_sym(RTLD_NEXT, "umq_transport_pool_resource_create");
    if (should_fail("umq_transport_pool_resource_create", &c_umq_tp_create)) { errno = EINVAL; return UINT32_MAX; }
    if (!real) { errno = EINVAL; return UINT32_MAX; }
    return real(umqh, option);
}

int umq_transport_pool_resource_destroy(uint64_t umqh, uint32_t handle_idx) {
    static int (*real)(uint64_t, uint32_t);
    if (!real) real = (int (*)(uint64_t, uint32_t))real_sym(RTLD_NEXT, "umq_transport_pool_resource_destroy");
    if (should_fail("umq_transport_pool_resource_destroy", &c_umq_tp_destroy)) return -1;
    return real ? real(umqh, handle_idx) : -1;
}

int umq_mempool_state_get(uint64_t umqh, uint32_t mempool_id, void *state) {
    static int (*real)(uint64_t, uint32_t, void *);
    if (!real) real = (int (*)(uint64_t, uint32_t, void *))real_sym(RTLD_NEXT, "umq_mempool_state_get");
    if (should_fail("umq_mempool_state_get", &c_umq_mempool_get)) return -1;
    return real ? real(umqh, mempool_id, state) : -1;
}

/* ---- libummu APIs ---- */
int ummu_allocate_tid(void *tid_attr, void *tid) {
    static int (*real)(void *, void *);
    if (!real) real = (int (*)(void *, void *))real_sym(RTLD_NEXT, "ummu_allocate_tid");
    if (should_fail("ummu_allocate_tid", &c_ummu_alloc_tid)) return -1;
    return real ? real(tid_attr, tid) : -1;
}

int ummu_free_tid(uint32_t tid) {
    static int (*real)(uint32_t);
    if (!real) real = (int (*)(uint32_t))real_sym(RTLD_NEXT, "ummu_free_tid");
    if (should_fail("ummu_free_tid", &c_ummu_free_tid)) return -1;
    return real ? real(tid) : -1;
}

int ummu_grant(uint32_t tid, void *data, size_t data_size, int perm, void *seg_attr) {
    static int (*real)(uint32_t, void *, size_t, int, void *);
    if (!real) real = (int (*)(uint32_t, void *, size_t, int, void *))real_sym(RTLD_NEXT, "ummu_grant");
    if (should_fail("ummu_grant", &c_ummu_grant)) return -1;
    return real ? real(tid, data, data_size, perm, seg_attr) : -1;
}

int ummu_ungrant(uint32_t tid, void *data, size_t size) {
    static int (*real)(uint32_t, void *, size_t);
    if (!real) real = (int (*)(uint32_t, void *, size_t))real_sym(RTLD_NEXT, "ummu_ungrant");
    if (should_fail("ummu_ungrant", &c_ummu_ungrant)) return -1;
    return real ? real(tid, data, size) : -1;
}

int ummu_ungrant_by_token(uint32_t tid, void *data, size_t size, uint32_t token_val) {
    static int (*real)(uint32_t, void *, size_t, uint32_t);
    if (!real) real = (int (*)(uint32_t, void *, size_t, uint32_t))real_sym(RTLD_NEXT, "ummu_ungrant_by_token");
    if (should_fail("ummu_ungrant_by_token", &c_ummu_ungrant_tok)) return -1;
    return real ? real(tid, data, size, token_val) : -1;
}

/* ---- libobmm APIs ---- */
uint64_t obmm_export(const void *length, unsigned long flags, void *desc) {
    static uint64_t (*real)(const void *, unsigned long, void *);
    if (!real) real = (uint64_t (*)(const void *, unsigned long, void *))real_sym(RTLD_NEXT, "obmm_export");
    if (should_fail("obmm_export", &c_obmm_export)) { errno = EINVAL; return 0; }
    if (!real) { errno = EINVAL; return 0; }
    return real(length, flags, desc);
}

int obmm_unexport(uint64_t id, unsigned long flags) {
    static int (*real)(uint64_t, unsigned long);
    if (!real) real = (int (*)(uint64_t, unsigned long))real_sym(RTLD_NEXT, "obmm_unexport");
    if (should_fail("obmm_unexport", &c_obmm_unexport)) return fail_errno();
    return real ? real(id, flags) : fail_errno();
}

uint64_t obmm_export_useraddr(int pid, void *va, size_t length, unsigned long flags, void *desc) {
    static uint64_t (*real)(int, void *, size_t, unsigned long, void *);
    if (!real) real = (uint64_t (*)(int, void *, size_t, unsigned long, void *))real_sym(RTLD_NEXT, "obmm_export_useraddr");
    if (should_fail("obmm_export_useraddr", &c_obmm_export_uaddr)) { errno = EINVAL; return 0; }
    if (!real) { errno = EINVAL; return 0; }
    return real(pid, va, length, flags, desc);
}

uint64_t obmm_import(const void *desc, unsigned long flags, int base_dist, void *numa) {
    static uint64_t (*real)(const void *, unsigned long, int, void *);
    if (!real) real = (uint64_t (*)(const void *, unsigned long, int, void *))real_sym(RTLD_NEXT, "obmm_import");
    if (should_fail("obmm_import", &c_obmm_import)) { errno = EINVAL; return 0; }
    if (!real) { errno = EINVAL; return 0; }
    return real(desc, flags, base_dist, numa);
}

int obmm_unimport(uint64_t id, unsigned long flags) {
    static int (*real)(uint64_t, unsigned long);
    if (!real) real = (int (*)(uint64_t, unsigned long))real_sym(RTLD_NEXT, "obmm_unimport");
    if (should_fail("obmm_unimport", &c_obmm_unimport)) return fail_errno();
    return real ? real(id, flags) : fail_errno();
}

int obmm_preimport(void *info, unsigned long flags) {
    static int (*real)(void *, unsigned long);
    if (!real) real = (int (*)(void *, unsigned long))real_sym(RTLD_NEXT, "obmm_preimport");
    if (should_fail("obmm_preimport", &c_obmm_preimport)) return fail_errno();
    return real ? real(info, flags) : fail_errno();
}

int obmm_unpreimport(const void *info, unsigned long flags) {
    static int (*real)(const void *, unsigned long);
    if (!real) real = (int (*)(const void *, unsigned long))real_sym(RTLD_NEXT, "obmm_unpreimport");
    if (should_fail("obmm_unpreimport", &c_obmm_unpreimport)) return fail_errno();
    return real ? real(info, flags) : fail_errno();
}

int obmm_set_ownership(int fd, void *start, void *end, int prot) {
    static int (*real)(int, void *, void *, int);
    if (!real) real = (int (*)(int, void *, void *, int))real_sym(RTLD_NEXT, "obmm_set_ownership");
    if (should_fail("obmm_set_ownership", &c_obmm_set_owner)) return fail_errno();
    return real ? real(fd, start, end, prot) : fail_errno();
}

int obmm_query_memid_by_pa(unsigned long pa, void *id, void *offset) {
    static int (*real)(unsigned long, void *, void *);
    if (!real) real = (int (*)(unsigned long, void *, void *))real_sym(RTLD_NEXT, "obmm_query_memid_by_pa");
    if (should_fail("obmm_query_memid_by_pa", &c_obmm_q_memid)) return fail_errno();
    return real ? real(pa, id, offset) : fail_errno();
}

int obmm_query_pa_by_memid(uint64_t id, unsigned long offset, void *pa) {
    static int (*real)(uint64_t, unsigned long, void *);
    if (!real) real = (int (*)(uint64_t, unsigned long, void *))real_sym(RTLD_NEXT, "obmm_query_pa_by_memid");
    if (should_fail("obmm_query_pa_by_memid", &c_obmm_q_pa)) return fail_errno();
    return real ? real(id, offset, pa) : fail_errno();
}

int obmm_switch_begin_import(uint64_t id, unsigned long flags, const void *target, const void *priv, uint16_t priv_len) {
    static int (*real)(uint64_t, unsigned long, const void *, const void *, uint16_t);
    if (!real) real = (int (*)(uint64_t, unsigned long, const void *, const void *, uint16_t))real_sym(RTLD_NEXT, "obmm_switch_begin_import");
    if (should_fail("obmm_switch_begin_import", &c_obmm_sw_beg_imp)) return fail_errno();
    return real ? real(id, flags, target, priv, priv_len) : fail_errno();
}

int obmm_switch_begin_export(uint64_t id, unsigned long flags, const void *target, void *desc, const void *priv, uint16_t priv_len) {
    static int (*real)(uint64_t, unsigned long, const void *, void *, const void *, uint16_t);
    if (!real) real = (int (*)(uint64_t, unsigned long, const void *, void *, const void *, uint16_t))real_sym(RTLD_NEXT, "obmm_switch_begin_export");
    if (should_fail("obmm_switch_begin_export", &c_obmm_sw_beg_exp)) return fail_errno();
    return real ? real(id, flags, target, desc, priv, priv_len) : fail_errno();
}

int obmm_switch_end(uint64_t id, int success) {
    static int (*real)(uint64_t, int);
    if (!real) real = (int (*)(uint64_t, int))real_sym(RTLD_NEXT, "obmm_switch_end");
    if (should_fail("obmm_switch_end", &c_obmm_sw_end)) return fail_errno();
    return real ? real(id, success) : fail_errno();
}

static void *find_hook(const char *name) {
    if (strcmp(name, "urma_create_jetty") == 0) return (void *)urma_create_jetty;
    if (strcmp(name, "urma_delete_jetty") == 0) return (void *)urma_delete_jetty;
    if (strcmp(name, "urma_import_jetty") == 0) return (void *)urma_import_jetty;
    if (strcmp(name, "urma_unimport_jetty") == 0) return (void *)urma_unimport_jetty;
    if (strcmp(name, "urma_bind_jetty") == 0) return (void *)urma_bind_jetty;
    if (strcmp(name, "urma_unbind_jetty") == 0) return (void *)urma_unbind_jetty;
    if (strcmp(name, "urma_create_jfr") == 0) return (void *)urma_create_jfr;
    if (strcmp(name, "urma_delete_jfr") == 0) return (void *)urma_delete_jfr;
    if (strcmp(name, "urma_create_jfs") == 0) return (void *)urma_create_jfs;
    if (strcmp(name, "urma_delete_jfs") == 0) return (void *)urma_delete_jfs;
    if (strcmp(name, "urma_create_jfc") == 0) return (void *)urma_create_jfc;
    if (strcmp(name, "urma_delete_jfc") == 0) return (void *)urma_delete_jfc;
    if (strcmp(name, "urma_init") == 0) return (void *)urma_init;
    if (strcmp(name, "urma_uninit") == 0) return (void *)urma_uninit;
    if (strcmp(name, "urma_create_context") == 0) return (void *)urma_create_context;
    if (strcmp(name, "urma_delete_context") == 0) return (void *)urma_delete_context;
    if (strcmp(name, "urma_modify_jetty") == 0) return (void *)urma_modify_jetty;
    if (strcmp(name, "urma_register_seg") == 0) return (void *)urma_register_seg;
    if (strcmp(name, "urma_unregister_seg") == 0) return (void *)urma_unregister_seg;
    if (strcmp(name, "urma_import_seg") == 0) return (void *)urma_import_seg;
    if (strcmp(name, "urma_unimport_seg") == 0) return (void *)urma_unimport_seg;
    if (strcmp(name, "urma_post_jetty_send_wr") == 0) return (void *)urma_post_jetty_send_wr;
    if (strcmp(name, "urma_post_jetty_recv_wr") == 0) return (void *)urma_post_jetty_recv_wr;
    if (strcmp(name, "urma_post_jfs_wr") == 0) return (void *)urma_post_jfs_wr;
    if (strcmp(name, "urma_poll_jfc") == 0) return (void *)urma_poll_jfc;
    if (strcmp(name, "urma_rearm_jfc") == 0) return (void *)urma_rearm_jfc;
    if (strcmp(name, "urma_flush_jetty") == 0) return (void *)urma_flush_jetty;
    if (strcmp(name, "umq_init") == 0) return (void *)umq_init;
    if (strcmp(name, "umq_create") == 0) return (void *)umq_create;
    if (strcmp(name, "umq_destroy") == 0) return (void *)umq_destroy;
    if (strcmp(name, "umq_bind") == 0) return (void *)umq_bind;
    if (strcmp(name, "umq_unbind") == 0) return (void *)umq_unbind;
    if (strcmp(name, "umq_post") == 0) return (void *)umq_post;
    if (strcmp(name, "umq_poll") == 0) return (void *)umq_poll;
    if (strcmp(name, "umq_enqueue") == 0) return (void *)umq_enqueue;
    if (strcmp(name, "umq_dev_add") == 0) return (void *)umq_dev_add;
    if (strcmp(name, "umq_get_route_list") == 0) return (void *)umq_get_route_list;
    if (strcmp(name, "umq_state_set") == 0) return (void *)umq_state_set;
    if (strcmp(name, "umq_transport_pool_resource_create") == 0) return (void *)umq_transport_pool_resource_create;
    if (strcmp(name, "umq_transport_pool_resource_destroy") == 0) return (void *)umq_transport_pool_resource_destroy;
    if (strcmp(name, "umq_mempool_state_get") == 0) return (void *)umq_mempool_state_get;
    if (strcmp(name, "ummu_allocate_tid") == 0) return (void *)ummu_allocate_tid;
    if (strcmp(name, "ummu_free_tid") == 0) return (void *)ummu_free_tid;
    if (strcmp(name, "ummu_grant") == 0) return (void *)ummu_grant;
    if (strcmp(name, "ummu_ungrant") == 0) return (void *)ummu_ungrant;
    if (strcmp(name, "ummu_ungrant_by_token") == 0) return (void *)ummu_ungrant_by_token;
    if (strcmp(name, "obmm_export") == 0) return (void *)obmm_export;
    if (strcmp(name, "obmm_unexport") == 0) return (void *)obmm_unexport;
    if (strcmp(name, "obmm_export_useraddr") == 0) return (void *)obmm_export_useraddr;
    if (strcmp(name, "obmm_import") == 0) return (void *)obmm_import;
    if (strcmp(name, "obmm_unimport") == 0) return (void *)obmm_unimport;
    if (strcmp(name, "obmm_preimport") == 0) return (void *)obmm_preimport;
    if (strcmp(name, "obmm_unpreimport") == 0) return (void *)obmm_unpreimport;
    if (strcmp(name, "obmm_set_ownership") == 0) return (void *)obmm_set_ownership;
    if (strcmp(name, "obmm_query_memid_by_pa") == 0) return (void *)obmm_query_memid_by_pa;
    if (strcmp(name, "obmm_query_pa_by_memid") == 0) return (void *)obmm_query_pa_by_memid;
    if (strcmp(name, "obmm_switch_begin_import") == 0) return (void *)obmm_switch_begin_import;
    if (strcmp(name, "obmm_switch_begin_export") == 0) return (void *)obmm_switch_begin_export;
    if (strcmp(name, "obmm_switch_end") == 0) return (void *)obmm_switch_end;
    if (strcmp(name, "urma_modify_jfc") == 0) return (void *)urma_modify_jfc;
    if (strcmp(name, "urma_active_jfc") == 0) return (void *)urma_active_jfc;
    if (strcmp(name, "urma_deactive_jfc") == 0) return (void *)urma_deactive_jfc;
    if (strcmp(name, "urma_free_jfc") == 0) return (void *)urma_free_jfc;
    if (strcmp(name, "urma_modify_jfs") == 0) return (void *)urma_modify_jfs;
    if (strcmp(name, "urma_active_jfs") == 0) return (void *)urma_active_jfs;
    if (strcmp(name, "urma_deactive_jfs") == 0) return (void *)urma_deactive_jfs;
    if (strcmp(name, "urma_free_jfs") == 0) return (void *)urma_free_jfs;
    if (strcmp(name, "urma_modify_jfr") == 0) return (void *)urma_modify_jfr;
    if (strcmp(name, "urma_active_jfr") == 0) return (void *)urma_active_jfr;
    if (strcmp(name, "urma_deactive_jfr") == 0) return (void *)urma_deactive_jfr;
    if (strcmp(name, "urma_free_jfr") == 0) return (void *)urma_free_jfr;
    if (strcmp(name, "urma_active_jetty") == 0) return (void *)urma_active_jetty;
    if (strcmp(name, "urma_deactive_jetty") == 0) return (void *)urma_deactive_jetty;
    if (strcmp(name, "urma_free_jetty") == 0) return (void *)urma_free_jetty;
    if (strcmp(name, "urma_delete_jfc_batch") == 0) return (void *)urma_delete_jfc_batch;
    if (strcmp(name, "urma_delete_jfs_batch") == 0) return (void *)urma_delete_jfs_batch;
    if (strcmp(name, "urma_delete_jfr_batch") == 0) return (void *)urma_delete_jfr_batch;
    if (strcmp(name, "urma_delete_jetty_batch") == 0) return (void *)urma_delete_jetty_batch;
    if (strcmp(name, "urma_import_jfr") == 0) return (void *)urma_import_jfr;
    if (strcmp(name, "urma_import_jfr_ex") == 0) return (void *)urma_import_jfr_ex;
    if (strcmp(name, "urma_unimport_jfr") == 0) return (void *)urma_unimport_jfr;
    if (strcmp(name, "urma_import_jetty_ex") == 0) return (void *)urma_import_jetty_ex;
    if (strcmp(name, "urma_bind_jetty_ex") == 0) return (void *)urma_bind_jetty_ex;
    if (strcmp(name, "urma_advise_jetty") == 0) return (void *)urma_advise_jetty;
    if (strcmp(name, "urma_unadvise_jetty") == 0) return (void *)urma_unadvise_jetty;
    if (strcmp(name, "urma_advise_jfr") == 0) return (void *)urma_advise_jfr;
    if (strcmp(name, "urma_advise_jfr_async") == 0) return (void *)urma_advise_jfr_async;
    if (strcmp(name, "urma_unadvise_jfr") == 0) return (void *)urma_unadvise_jfr;
    if (strcmp(name, "urma_get_tpn") == 0) return (void *)urma_get_tpn;
    if (strcmp(name, "urma_modify_tp") == 0) return (void *)urma_modify_tp;
    if (strcmp(name, "urma_get_tp_list") == 0) return (void *)urma_get_tp_list;
    if (strcmp(name, "urma_set_tp_attr") == 0) return (void *)urma_set_tp_attr;
    if (strcmp(name, "urma_get_tp_attr") == 0) return (void *)urma_get_tp_attr;
    if (strcmp(name, "urma_get_net_addr_list") == 0) return (void *)urma_get_net_addr_list;
    if (strcmp(name, "urma_alloc_token_id") == 0) return (void *)urma_alloc_token_id;
    if (strcmp(name, "urma_alloc_token_id_ex") == 0) return (void *)urma_alloc_token_id_ex;
    if (strcmp(name, "urma_free_token_id") == 0) return (void *)urma_free_token_id;
    if (strcmp(name, "urma_create_jetty_grp") == 0) return (void *)urma_create_jetty_grp;
    if (strcmp(name, "urma_delete_jetty_grp") == 0) return (void *)urma_delete_jetty_grp;
    if (strcmp(name, "urma_create_notifier") == 0) return (void *)urma_create_notifier;
    if (strcmp(name, "urma_delete_notifier") == 0) return (void *)urma_delete_notifier;
    if (strcmp(name, "umq_bind_info_get") == 0) return (void *)umq_bind_info_get;
    if (strcmp(name, "umq_get_async_event") == 0) return (void *)umq_get_async_event;
    if (strcmp(name, "umq_cfg_get") == 0) return (void *)umq_cfg_get;
    if (strcmp(name, "umq_user_ctl") == 0) return (void *)umq_user_ctl;
    if (strcmp(name, "uvs_create_agg_dev") == 0) return (void *)uvs_create_agg_dev;
    if (strcmp(name, "uvs_delete_agg_dev") == 0) return (void *)uvs_delete_agg_dev;
    if (strcmp(name, "uvs_get_device_name_by_eid") == 0) return (void *)uvs_get_device_name_by_eid;
    if (strcmp(name, "uvs_set_topo_info") == 0) return (void *)uvs_set_topo_info;
    if (strcmp(name, "uvs_set_share_topo_info") == 0) return (void *)uvs_set_share_topo_info;
    if (strcmp(name, "uvs_insert_main_ue_eid") == 0) return (void *)uvs_insert_main_ue_eid;
    if (strcmp(name, "uvs_insert_main_ue_eid_batch") == 0) return (void *)uvs_insert_main_ue_eid_batch;
    if (strcmp(name, "uvs_delete_main_ue_eid") == 0) return (void *)uvs_delete_main_ue_eid;
    if (strcmp(name, "uvs_lookup_main_ue_eid") == 0) return (void *)uvs_lookup_main_ue_eid;
    if (strcmp(name, "uvs_flush_main_ue_eid") == 0) return (void *)uvs_flush_main_ue_eid;
    if (strcmp(name, "uvs_get_topo_info") == 0) return (void *)uvs_get_topo_info;
    if (strcmp(name, "uvs_get_topo_info_v2") == 0) return (void *)uvs_get_topo_info_v2;
    if (strcmp(name, "uvs_get_path_set") == 0) return (void *)uvs_get_path_set;
    if (strcmp(name, "urma_get_device_list") == 0) return (void *)urma_get_device_list;
    if (strcmp(name, "urma_get_eid_list") == 0) return (void *)urma_get_eid_list;
    if (strcmp(name, "urma_get_device_by_name") == 0) return (void *)urma_get_device_by_name;
    if (strcmp(name, "urma_query_device") == 0) return (void *)urma_query_device;
    if (strcmp(name, "umq_uninit") == 0) return (void *)umq_uninit;
    if (strcmp(name, "umq_transport_pool_resource_modify") == 0) return (void *)umq_transport_pool_resource_modify;
    if (strcmp(name, "delete_module") == 0) return (void *)delete_module;
    if (strcmp(name, "init_module") == 0) return (void *)init_module;
    if (strcmp(name, "finit_module") == 0) return (void *)finit_module;
    if (strcmp(name, "urma_create_jfce") == 0) return (void *)urma_create_jfce;
    if (strcmp(name, "urma_delete_jfce") == 0) return (void *)urma_delete_jfce;
    if (strcmp(name, "urma_alloc_jfc") == 0) return (void *)urma_alloc_jfc;
    if (strcmp(name, "urma_alloc_jfs") == 0) return (void *)urma_alloc_jfs;
    if (strcmp(name, "urma_alloc_jfr") == 0) return (void *)urma_alloc_jfr;
    if (strcmp(name, "urma_alloc_jetty") == 0) return (void *)urma_alloc_jetty;
    if (strcmp(name, "urma_set_jfc_opt") == 0) return (void *)urma_set_jfc_opt;
    if (strcmp(name, "urma_get_jfc_opt") == 0) return (void *)urma_get_jfc_opt;
    if (strcmp(name, "urma_set_jfs_opt") == 0) return (void *)urma_set_jfs_opt;
    if (strcmp(name, "urma_get_jfs_opt") == 0) return (void *)urma_get_jfs_opt;
    if (strcmp(name, "urma_set_jfr_opt") == 0) return (void *)urma_set_jfr_opt;
    if (strcmp(name, "urma_get_jfr_opt") == 0) return (void *)urma_get_jfr_opt;
    if (strcmp(name, "urma_set_jetty_opt") == 0) return (void *)urma_set_jetty_opt;
    if (strcmp(name, "urma_get_jetty_opt") == 0) return (void *)urma_get_jetty_opt;
    if (strcmp(name, "urma_query_jfs") == 0) return (void *)urma_query_jfs;
    if (strcmp(name, "urma_query_jfr") == 0) return (void *)urma_query_jfr;
    if (strcmp(name, "urma_query_jetty") == 0) return (void *)urma_query_jetty;
    if (strcmp(name, "urma_set_context_opt") == 0) return (void *)urma_set_context_opt;
    if (strcmp(name, "urma_get_rjetty") == 0) return (void *)urma_get_rjetty;
    if (strcmp(name, "urma_get_seg_ctx") == 0) return (void *)urma_get_seg_ctx;
    if (strcmp(name, "urma_import_jetty_async") == 0) return (void *)urma_import_jetty_async;
    if (strcmp(name, "urma_unimport_jetty_async") == 0) return (void *)urma_unimport_jetty_async;
    if (strcmp(name, "urma_bind_jetty_async") == 0) return (void *)urma_bind_jetty_async;
    if (strcmp(name, "urma_unbind_jetty_async") == 0) return (void *)urma_unbind_jetty_async;
    if (strcmp(name, "urma_wait_jfc") == 0) return (void *)urma_wait_jfc;
    if (strcmp(name, "urma_ack_jfc") == 0) return (void *)urma_ack_jfc;
    if (strcmp(name, "urma_get_async_event") == 0) return (void *)urma_get_async_event;
    if (strcmp(name, "urma_ack_async_event") == 0) return (void *)urma_ack_async_event;
    if (strcmp(name, "urma_wait_notify") == 0) return (void *)urma_wait_notify;
    if (strcmp(name, "urma_ack_notify") == 0) return (void *)urma_ack_notify;
    if (strcmp(name, "urma_post_jfr_wr") == 0) return (void *)urma_post_jfr_wr;
    if (strcmp(name, "urma_flush_jfs") == 0) return (void *)urma_flush_jfs;
    if (strcmp(name, "urma_get_eid_by_ip") == 0) return (void *)urma_get_eid_by_ip;
    if (strcmp(name, "urma_get_ip_by_eid") == 0) return (void *)urma_get_ip_by_eid;
    if (strcmp(name, "umq_notify") == 0) return (void *)umq_notify;
    if (strcmp(name, "umq_ack_interrupt") == 0) return (void *)umq_ack_interrupt;
    if (strcmp(name, "umq_ack_async_event") == 0) return (void *)umq_ack_async_event;
    if (strcmp(name, "umq_get_cq_event") == 0) return (void *)umq_get_cq_event;
    if (strcmp(name, "umq_rearm_interrupt") == 0) return (void *)umq_rearm_interrupt;
    if (strcmp(name, "umq_interrupt_fd_get") == 0) return (void *)umq_interrupt_fd_get;
    if (strcmp(name, "umq_transport_pool_eventfd_get") == 0) return (void *)umq_transport_pool_eventfd_get;
    if (strcmp(name, "umq_dev_info_get") == 0) return (void *)umq_dev_info_get;
    if (strcmp(name, "umq_mempool_state_refresh") == 0) return (void *)umq_mempool_state_refresh;
    if (strcmp(name, "umq_log_config_set") == 0) return (void *)umq_log_config_set;
    if (strcmp(name, "umq_stats_perf_start") == 0) return (void *)umq_stats_perf_start;
    if (strcmp(name, "umq_stats_perf_stop") == 0) return (void *)umq_stats_perf_stop;
    if (strcmp(name, "umq_stats_trace_start") == 0) return (void *)umq_stats_trace_start;
    if (strcmp(name, "umq_stats_trace_stop") == 0) return (void *)umq_stats_trace_stop;
    if (strcmp(name, "ubsocket_init") == 0) return (void *)ubsocket_init;
    if (strcmp(name, "ubsocket_init_options") == 0) return (void *)ubsocket_init_options;
    if (strcmp(name, "ubsocket_uninit") == 0) return (void *)ubsocket_uninit;
    if (strcmp(name, "ubsocket_set_logger") == 0) return (void *)ubsocket_set_logger;
    if (strcmp(name, "ubsocket_set_log_level") == 0) return (void *)ubsocket_set_log_level;
    if (strcmp(name, "ubsocket_iobuf_allocate") == 0) return (void *)ubsocket_iobuf_allocate;
    if (strcmp(name, "ubsocket_iobuf_deallocate") == 0) return (void *)ubsocket_iobuf_deallocate;
    if (strcmp(name, "urpc_init") == 0) return (void *)urpc_init;
    if (strcmp(name, "urpc_uninit") == 0) return (void *)urpc_uninit;
    if (strcmp(name, "urpc_allocator_register") == 0) return (void *)urpc_allocator_register;
    if (strcmp(name, "urpc_allocator_unregister") == 0) return (void *)urpc_allocator_unregister;
    if (strcmp(name, "urpc_channel_create") == 0) return (void *)urpc_channel_create;
    if (strcmp(name, "urpc_channel_destroy") == 0) return (void *)urpc_channel_destroy;
    if (strcmp(name, "urpc_channel_cfg_get") == 0) return (void *)urpc_channel_cfg_get;
    if (strcmp(name, "urpc_channel_cfg_set") == 0) return (void *)urpc_channel_cfg_set;
    if (strcmp(name, "urpc_channel_server_attach") == 0) return (void *)urpc_channel_server_attach;
    if (strcmp(name, "urpc_channel_server_refresh") == 0) return (void *)urpc_channel_server_refresh;
    if (strcmp(name, "urpc_channel_server_detach") == 0) return (void *)urpc_channel_server_detach;
    if (strcmp(name, "urpc_server_start") == 0) return (void *)urpc_server_start;
    if (strcmp(name, "urpc_queue_create") == 0) return (void *)urpc_queue_create;
    if (strcmp(name, "urpc_queue_destroy") == 0) return (void *)urpc_queue_destroy;
    if (strcmp(name, "urpc_queue_modify") == 0) return (void *)urpc_queue_modify;
    if (strcmp(name, "urpc_queue_rx_post") == 0) return (void *)urpc_queue_rx_post;
    if (strcmp(name, "urpc_func_register") == 0) return (void *)urpc_func_register;
    if (strcmp(name, "urpc_func_unregister") == 0) return (void *)urpc_func_unregister;
    if (strcmp(name, "urpc_func_call") == 0) return (void *)urpc_func_call;
    if (strcmp(name, "urpc_func_poll") == 0) return (void *)urpc_func_poll;
    if (strcmp(name, "urpc_func_id_get") == 0) return (void *)urpc_func_id_get;
    if (strcmp(name, "urpc_mem_seg_register") == 0) return (void *)urpc_mem_seg_register;
    if (strcmp(name, "urpc_mem_seg_unregister") == 0) return (void *)urpc_mem_seg_unregister;
    if (strcmp(name, "urpc_mem_seg_remote_access_enable") == 0) return (void *)urpc_mem_seg_remote_access_enable;
    if (strcmp(name, "urpc_mem_seg_remote_access_disable") == 0) return (void *)urpc_mem_seg_remote_access_disable;
    if (strcmp(name, "urpc_log_config_set") == 0) return (void *)urpc_log_config_set;
    if (strcmp(name, "urpc_log_config_get") == 0) return (void *)urpc_log_config_get;
    if (strcmp(name, "urpc_async_event_get") == 0) return (void *)urpc_async_event_get;
    if (strcmp(name, "urpc_async_event_fd_get") == 0) return (void *)urpc_async_event_fd_get;
    if (strcmp(name, "urpc_ctrl_msg_cb_register") == 0) return (void *)urpc_ctrl_msg_cb_register;
    if (strcmp(name, "urpc_perf_recorder_register") == 0) return (void *)urpc_perf_recorder_register;
    if (strcmp(name, "urpc_perf_recorder_unregister") == 0) return (void *)urpc_perf_recorder_unregister;
    if (strcmp(name, "dclient_lib_init") == 0) return (void *)dclient_lib_init;
    if (strcmp(name, "dclient_lib_deinit") == 0) return (void *)dclient_lib_deinit;
    if (strcmp(name, "dserver_lib_init") == 0) return (void *)dserver_lib_init;
    if (strcmp(name, "dserver_lib_deinit") == 0) return (void *)dserver_lib_deinit;
    if (strcmp(name, "get_client_debug_stats") == 0) return (void *)get_client_debug_stats;
    if (strcmp(name, "clear_client_debug_stats") == 0) return (void *)clear_client_debug_stats;
    if (strcmp(name, "get_server_debug_stats") == 0) return (void *)get_server_debug_stats;
    if (strcmp(name, "clear_server_debug_stats") == 0) return (void *)clear_server_debug_stats;
    return NULL;
}

void *dlsym(void *handle, const char *name) {
    if (g_in_dlsym) return real_sym_raw(handle, name);
    g_in_dlsym = 1;
    void *hook = NULL;
    if (handle_is_target(handle)) hook = find_hook(name);
    g_in_dlsym = 0;
    if (hook) return hook;
    return real_sym_raw(handle, name);
}
