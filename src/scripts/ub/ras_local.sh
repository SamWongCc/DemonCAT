#!/bin/sh
# rUB_ras_local: inject a LocalRAS error entry via UBFM debug sysfs.
# inject: echo "<devid> 1 <chipId> <dieId> <bodyId> <portId> <moduleId> <subModuleId> <regNum> <regVal0> ..." \
#             > <ubdevm>/ras/ras_cmd
# params: devid (required), regs (required; comma/space separated register values),
#         chip/die/body/port/module/sub_module (optional, default 0).
# inject-only (writes a RAS error-data entry; no remove interface).
# NOTE: requires UBFM Debug build (UBFM_DEBUG / CFG_BUILD_DEBUG).
. "$(dirname "$0")/_common.sh"
devid=${DCAT_PARAM_DEVID:-}
regs=${DCAT_PARAM_REGS:-}
chip=${DCAT_PARAM_CHIP:-0}
die=${DCAT_PARAM_DIE:-0}
body=${DCAT_PARAM_BODY:-0}
port=${DCAT_PARAM_PORT:-0}
module_id=${DCAT_PARAM_MODULE:-0}
sub_module=${DCAT_PARAM_SUB_MODULE:-0}

require_uint() { ub_validate_uint "$1" || { echo "invalid numeric value for $2: '$1'" >&2; return 1; }; }

case "${DCAT_OP:-inject}" in
    inject)
        [ -n "$devid" ] || { echo "missing required param: devid" >&2; exit 1; }
        [ -n "$regs" ] || { echo "missing required param: regs" >&2; exit 1; }
        require_uint "$devid" devid || exit 1
        require_uint "$chip" chip || exit 1
        require_uint "$die" die || exit 1
        require_uint "$body" body || exit 1
        require_uint "$port" port || exit 1
        require_uint "$module_id" module || exit 1
        require_uint "$sub_module" sub_module || exit 1

        reg_line=""
        reg_num=0
        for v in $(printf '%s' "$regs" | tr ',' ' '); do
            ub_validate_num "$v" || { echo "invalid register value: '$v'" >&2; exit 1; }
            reg_num=$((reg_num + 1))
            reg_line="$reg_line $v"
        done
        [ "$reg_num" -ge 1 ] || { echo "regs must contain at least one value" >&2; exit 1; }

        node=$(ub_find_ubfm_file "ras/ras_cmd")
        if [ -z "$node" ]; then
            echo "UBFM ras_cmd interface not found (requires UBFM_DEBUG / CFG_BUILD_DEBUG debug driver build)" >&2
            exit 1
        fi
        if echo "$devid 1 $chip $die $body $port $module_id $sub_module $reg_num$reg_line" > "$node" 2>/dev/null; then
            echo "injected LocalRAS error via $node (devid=$devid reg_num=$reg_num)"
        else
            echo "failed to write $node (need root / UBFM debug build)" >&2
            exit 1
        fi
        ;;
    *) echo "unknown op: $DCAT_OP (rUB_ras_local is inject-only)" >&2; exit 1 ;;
esac
