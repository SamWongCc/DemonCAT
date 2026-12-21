#!/bin/sh
# rUB_ras_notify: trigger a RAS interrupt via UBFM debug sysfs.
# inject: echo "<devid> <dieId>" > <ubdevm>/ras/notify
# params: devid (required); die (optional, default 0).
# inject-only (transient interrupt trigger; no clean/query).
# NOTE: requires UBFM Debug build (UBFM_DEBUG / CFG_BUILD_DEBUG).
. "$(dirname "$0")/_common.sh"
devid=${DCAT_PARAM_DEVID:-}
die=${DCAT_PARAM_DIE:-0}

case "${DCAT_OP:-inject}" in
    inject)
        [ -n "$devid" ] || { echo "missing required param: devid" >&2; exit 1; }
        ub_validate_uint "$devid" || { echo "invalid numeric value for devid: '$devid'" >&2; exit 1; }
        ub_validate_uint "$die" || { echo "invalid numeric value for die: '$die'" >&2; exit 1; }
        node=$(ub_find_ubfm_file "ras/notify")
        if [ -z "$node" ]; then
            echo "UBFM ras notify interface not found (requires UBFM_DEBUG / CFG_BUILD_DEBUG debug driver build)" >&2
            exit 1
        fi
        if echo "$devid $die" > "$node" 2>/dev/null; then
            echo "triggered RAS interrupt via $node (devid=$devid die=$die)"
        else
            echo "failed to write $node (need root / UBFM debug build)" >&2
            exit 1
        fi
        ;;
    *) echo "unknown op: $DCAT_OP (rUB_ras_notify is inject-only)" >&2; exit 1 ;;
esac
