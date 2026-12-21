#!/bin/sh
# rUB_pcie_reset: trigger a PCIe function reset on a UB device.
# pci = PCI BDF (e.g. 0000:01:00.0).
# inject: echo 1 > /sys/bus/pci/devices/<pci>/reset
# inject-only (instantaneous reset; no persistent fault state).
. "$(dirname "$0")/_common.sh"
pci=${DCAT_PARAM_PCI:-}
pci=$(printf '%s' "$pci" | tr 'A-Z' 'a-z')
if [ -n "$pci" ]; then
    ub_validate_pci "$pci" || { echo "invalid pci bdf: $pci" >&2; exit 1; }
fi

case "${DCAT_OP:-inject}" in
    inject)
        [ -n "$pci" ] || { echo "missing required param: pci" >&2; exit 1; }
        ub_pci_present "$pci" || { echo "PCI device not found: $pci" >&2; exit 1; }
        [ -e "/sys/bus/pci/devices/$pci/reset" ] || { echo "reset interface not found for $pci" >&2; exit 1; }
        if echo 1 > "/sys/bus/pci/devices/$pci/reset" 2>/dev/null; then
            echo "PCIe reset triggered on $pci"
        else
            echo "PCIe reset failed for $pci (need root / driver reset support)" >&2
            exit 1
        fi
        ;;
    *) echo "unknown op: $DCAT_OP (rUB_pcie_reset is inject-only)" >&2; exit 1 ;;
esac
