#!/bin/sh
# rUB_sriov_numvfs: change the number of SR-IOV VFs on a UB device (default 0 = disable VFs).
# pci = PCI BDF (e.g. 0000:01:00.0); numvfs = target VF count (default 0).
# inject: save original sriov_numvfs, write target to /sys/bus/pci/devices/<pci>/sriov_numvfs.
# clean:  restore original value (idempotent).
# query:  confirm the current sriov_numvfs equals the recorded target.
. "$(dirname "$0")/_common.sh"
pci=${DCAT_PARAM_PCI:-}
numvfs=${DCAT_PARAM_NUMVFS:-0}
pci=$(printf '%s' "$pci" | tr 'A-Z' 'a-z')
if [ -n "$pci" ]; then
    ub_validate_pci "$pci" || { echo "invalid pci bdf: $pci" >&2; exit 1; }
fi
SIDECAR="/tmp/dcat-rUB_sriov_numvfs-${pci}.bak"

restore_one() {
    _state=$(cat "$1" 2>/dev/null)
    [ -n "$_state" ] || { rm -f "$1"; return 0; }
    _bdf=${_state%%|*}; _rest=${_state#*|}
    _orig=${_rest%%|*}
    _node="/sys/bus/pci/devices/$_bdf/sriov_numvfs"
    if [ -e "$_node" ] && [ -n "$_orig" ]; then
        echo "$_orig" > "$_node" 2>/dev/null || { echo "failed to restore sriov_numvfs on $_bdf" >&2; return 1; }
        echo "restored sriov_numvfs on $_bdf: $(cat "$_node" 2>/dev/null)"
    else
        echo "skip restore for $_bdf (device or node gone)"
    fi
    rm -f "$1"
}

case "${DCAT_OP:-inject}" in
    inject)
        [ -n "$pci" ] || { echo "missing required param: pci" >&2; exit 1; }
        ub_validate_uint "$numvfs" || { echo "invalid numvfs: '$numvfs'" >&2; exit 1; }
        ub_pci_present "$pci" || { echo "PCI device not found: $pci" >&2; exit 1; }
        node="/sys/bus/pci/devices/$pci/sriov_numvfs"
        [ -e "$node" ] || { echo "SR-IOV not supported for $pci (sriov_numvfs not found)" >&2; exit 1; }
        orig=$(cat "$node" 2>/dev/null)
        ub_validate_uint "$orig" || { echo "cannot read current sriov_numvfs for $pci" >&2; exit 1; }
        printf '%s\n' "${pci}|${orig}|${numvfs}" > "$SIDECAR"
        if echo "$numvfs" > "$node" 2>/dev/null; then
            echo "sriov_numvfs on $pci: ${orig} -> ${numvfs}"
        else
            rm -f "$SIDECAR"
            echo "failed to set sriov_numvfs on $pci (need root / valid numvfs <= sriov_totalvfs)" >&2
            exit 1
        fi
        ;;
    clean)
        if [ -n "$pci" ]; then
            if [ -f "$SIDECAR" ]; then
                restore_one "$SIDECAR" || exit 1
            else
                echo "no active sriov_numvfs injection for $pci"
            fi
        else
            found=0
            for f in /tmp/dcat-rUB_sriov_numvfs-*.bak; do
                [ -f "$f" ] || continue
                found=1
                restore_one "$f" || exit 1
            done
            [ "$found" = 1 ] || echo "no active sriov_numvfs injection"
        fi
        exit 0
        ;;
    query)
        if [ -n "$pci" ]; then
            if [ -f "$SIDECAR" ]; then
                state=$(cat "$SIDECAR")
                bdf=${state%%|*}; rest=${state#*|}
                target=${rest#*|}
                cur=$(cat "/sys/bus/pci/devices/$bdf/sriov_numvfs" 2>/dev/null)
                if [ "$cur" = "$target" ]; then
                    echo "FAULT CONFIRMED: sriov_numvfs on $bdf is $cur (target $target)"
                    exit 0
                fi
            fi
            echo "FAULT NOT ACTIVE"
            exit 1
        fi
        found=0
        for f in /tmp/dcat-rUB_sriov_numvfs-*.bak; do
            [ -f "$f" ] || continue
            state=$(cat "$f" 2>/dev/null)
            bdf=${state%%|*}; rest=${state#*|}
            target=${rest#*|}
            [ -n "$bdf" ] || continue
            cur=$(cat "/sys/bus/pci/devices/$bdf/sriov_numvfs" 2>/dev/null)
            if [ "$cur" = "$target" ]; then
                echo "FAULT CONFIRMED: sriov_numvfs on $bdf is $cur (target $target)"
                found=1
            fi
        done
        [ "$found" = 1 ] && exit 0 || { echo "FAULT NOT ACTIVE"; exit 1; }
        ;;
    *) echo "unknown op: $DCAT_OP" >&2; exit 1 ;;
esac
