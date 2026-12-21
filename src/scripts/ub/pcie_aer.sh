#!/bin/sh
# rUB_pcie_aer: inject a PCIe AER error into a device via aer_inject debugfs (inject-only).
# Requires kernel CONFIG_PCIEAER_INJECT + aer_inject module + mounted debugfs.
# pci = PCI BDF; error_type = AER error type passed to aer_inject (default 1; format/values
#         depend on kernel aer_inject, commonly 0=correctable, 1=uncorrectable non-fatal,
#         2=uncorrectable fatal — verify on target kernel).
. "$(dirname "$0")/_common.sh"
pci=${DCAT_PARAM_PCI:-}
err_type=${DCAT_PARAM_ERROR_TYPE:-1}
pci=$(printf '%s' "$pci" | tr 'A-Z' 'a-z')
if [ -n "$pci" ]; then
    ub_validate_pci "$pci" || { echo "invalid pci bdf: $pci" >&2; exit 1; }
fi
if [ -n "$err_type" ]; then
    ub_validate_uint "$err_type" || { echo "invalid error_type: '$err_type'" >&2; exit 1; }
fi

case "${DCAT_OP:-inject}" in
    inject)
        [ -n "$pci" ] || { echo "missing required param: pci" >&2; exit 1; }
        if ! grep -q '^aer_inject ' /proc/modules 2>/dev/null; then
            command -v modprobe >/dev/null 2>&1 && modprobe aer_inject >/dev/null 2>&1 || true
        fi
        node=""
        for f in /sys/kernel/debug/pcie/aer_inject /sys/kernel/debug/aer_inject /sys/kernel/debug/*/aer_inject; do
            if [ -e "$f" ]; then node="$f"; break; fi
        done
        if [ -z "$node" ]; then
            echo "aer_inject debugfs interface not found (need CONFIG_PCIEAER_INJECT + modprobe aer_inject + mounted debugfs)" >&2
            exit 1
        fi
        if echo "$pci $err_type" > "$node" 2>/dev/null; then
            echo "injected PCIe AER error on $pci (type=$err_type) via $node"
        else
            echo "failed to write $node (need root; format/values depend on kernel aer_inject)" >&2
            exit 1
        fi
        ;;
    *) echo "unknown op: $DCAT_OP (rUB_pcie_aer is inject-only)" >&2; exit 1 ;;
esac
