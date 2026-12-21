#!/bin/sh
# rUB_module_unload: unload a UB kernel module via rmmod (inject-only).
# module = kernel module name (must be in the UB module whitelist and currently loaded).
# inject: rmmod <module>; recovery may require modprobe or a reboot.
# query:  check that the recorded module is no longer loaded.
. "$(dirname "$0")/_common.sh"
module=${DCAT_PARAM_MODULE:-}
if [ -n "$module" ]; then
    ub_module_whitelist "$module" || { echo "module '$module' is not in UB module whitelist" >&2; exit 1; }
fi
SIDECAR="/tmp/dcat-rUB_module_unload-${module}.bak"

case "${DCAT_OP:-inject}" in
    inject)
        [ -n "$module" ] || { echo "missing required param: module" >&2; exit 1; }
        ub_module_loaded "$module" || { echo "module '$module' is not loaded" >&2; exit 1; }
        ub_require_cmd rmmod || exit 1
        if rmmod "$module" 2>/dev/null; then
            printf '%s\n' "$module" > "$SIDECAR"
            echo "unloaded UB module $module"
        else
            rm -f "$SIDECAR"
            echo "rmmod failed for $module (in use / need root)" >&2
            exit 1
        fi
        ;;
    query)
        if [ -n "$module" ]; then
            if [ -f "$SIDECAR" ] && ! ub_module_loaded "$module"; then
                echo "FAULT CONFIRMED: UB module $module unloaded"
                exit 0
            fi
            echo "FAULT NOT ACTIVE"
            exit 1
        fi
        found=0
        for f in /tmp/dcat-rUB_module_unload-*.bak; do
            [ -f "$f" ] || continue
            m=$(cat "$f" 2>/dev/null)
            [ -n "$m" ] || continue
            if ! ub_module_loaded "$m"; then
                echo "FAULT CONFIRMED: UB module $m unloaded"
                found=1
            fi
        done
        [ "$found" = 1 ] && exit 0 || { echo "FAULT NOT ACTIVE"; exit 1; }
        ;;
    *) echo "unknown op: $DCAT_OP" >&2; exit 1 ;;
esac
