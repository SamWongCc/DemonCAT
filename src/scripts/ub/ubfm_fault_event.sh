#!/bin/sh
# rUB_fault_event: inject a UBFM test fault event via faultmgr sysfs.
# inject: echo 1 > <ubdevm>/faultmgr/inject (triggers fault event 0x10011111 "event_test").
# inject-only (transient event, no clean/query).
# NOTE: requires UBFM Debug build (UBFM_DEBUG / CFG_BUILD_DEBUG). Huawei internal debug
#       builds usually provide it; external commercial releases may not. The script probes
#       the sysfs node and errors clearly when it is unavailable.
. "$(dirname "$0")/_common.sh"

case "${DCAT_OP:-inject}" in
    inject)
        node=$(ub_find_ubfm_file "faultmgr/inject")
        if [ -z "$node" ]; then
            echo "UBFM faultmgr inject interface not found (requires UBFM_DEBUG / CFG_BUILD_DEBUG debug driver build)" >&2
            exit 1
        fi
        if echo 1 > "$node" 2>/dev/null; then
            echo "injected UBFM test fault event via $node (eventId=0x10011111)"
        else
            echo "failed to write $node (need root / UBFM debug build)" >&2
            exit 1
        fi
        ;;
    *) echo "unknown op: $DCAT_OP (rUB_fault_event is inject-only)" >&2; exit 1 ;;
esac
