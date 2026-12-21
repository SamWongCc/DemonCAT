#!/bin/sh
# rUB_ras_protoc: inject a Protocol RAS error entry via UBFM debug sysfs.
# inject: echo "<devid> 2 <chipId> <dieId> <eid> <cna> <portId>" > <ubdevm>/ras/ras_cmd
# params: devid (required); chip/die/eid/cna/port (optional, default 0).
# inject-only (writes a RAS error-data entry; no remove interface).
# NOTE: requires UBFM Debug build (UBFM_DEBUG / CFG_BUILD_DEBUG).
. "$(dirname "$0")/_common.sh"
devid=${DCAT_PARAM_DEVID:-}
chip=${DCAT_PARAM_CHIP:-0}
die=${DCAT_PARAM_DIE:-0}
eid=${DCAT_PARAM_EID:-0}
cna=${DCAT_PARAM_CNA:-0}
port=${DCAT_PARAM_PORT:-0}

case "${DCAT_OP:-inject}" in
    inject)
        [ -n "$devid" ] || { echo "missing required param: devid" >&2; exit 1; }
        ub_validate_uint "$devid" || { echo "invalid numeric value for devid: '$devid'" >&2; exit 1; }
        ub_validate_uint "$chip" || { echo "invalid numeric value for chip: '$chip'" >&2; exit 1; }
        ub_validate_uint "$die" || { echo "invalid numeric value for die: '$die'" >&2; exit 1; }
        ub_validate_num "$eid" || { echo "invalid value for eid: '$eid'" >&2; exit 1; }
        ub_validate_num "$cna" || { echo "invalid value for cna: '$cna'" >&2; exit 1; }
        ub_validate_uint "$port" || { echo "invalid numeric value for port: '$port'" >&2; exit 1; }

        node=$(ub_find_ubfm_file "ras/ras_cmd")
        if [ -z "$node" ]; then
            echo "UBFM ras_cmd interface not found (requires UBFM_DEBUG / CFG_BUILD_DEBUG debug driver build)" >&2
            exit 1
        fi
        if echo "$devid 2 $chip $die $eid $cna $port" > "$node" 2>/dev/null; then
            echo "injected protocol RAS error via $node (devid=$devid eid=$eid cna=$cna port=$port)"
        else
            echo "failed to write $node (need root / UBFM debug build)" >&2
            exit 1
        fi
        ;;
    *) echo "unknown op: $DCAT_OP (rUB_ras_protoc is inject-only)" >&2; exit 1 ;;
esac
