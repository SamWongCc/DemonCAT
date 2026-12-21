#!/bin/sh
# rUB_pcie_remove: remove a UB device from the PCIe bus (simulate device loss).
# pci = PCI BDF (e.g. 0000:01:00.0).
# inject: echo 1 > /sys/bus/pci/devices/<pci>/remove (inject-only; needs reboot/rescan).
# query:  check whether the device is gone and sidecar records the injection.
. "$(dirname "$0")/_common.sh"
pci=${DCAT_PARAM_PCI:-}
case "$pci" in
    '') ;;
    *)
        pci=$(printf '%s' "$pci" | tr 'A-Z' 'a-z')
        ub_validate_pci "$pci" || { echo "invalid pci bdf: $pci" >&2; exit 1; }
        ;;
esac
SIDECAR="/tmp/dcat-rUB_pcie_remove-${pci}.bak"

case "${DCAT_OP:-inject}" in
    inject)
        [ -n "$pci" ] || { echo "missing required param: pci" >&2; exit 1; }
        ub_pci_present "$pci" || { echo "PCI device not found: $pci" >&2; exit 1; }
        printf '%s\n' "$pci" > "$SIDECAR"
        if echo 1 > "/sys/bus/pci/devices/$pci/remove" 2>/dev/null; then
            echo "PCIe remove on $pci — device removed from bus"
        else
            rm -f "$SIDECAR"
            echo "PCIe remove failed for $pci (need root)" >&2
            exit 1
        fi
        ;;
    query)
        if [ -n "$pci" ]; then
            if [ -f "$SIDECAR" ] && [ ! -d "/sys/bus/pci/devices/$pci" ]; then
                echo "FAULT CONFIRMED: PCIe remove active on $pci (device absent)"
                exit 0
            fi
            echo "FAULT NOT ACTIVE"
            exit 1
        fi
        found=0
        for f in /tmp/dcat-rUB_pcie_remove-*.bak; do
            [ -f "$f" ] || continue
            bdf=$(cat "$f" 2>/dev/null)
            [ -n "$bdf" ] || continue
            if [ ! -d "/sys/bus/pci/devices/$bdf" ]; then
                echo "FAULT CONFIRMED: PCIe remove active on $bdf (device absent)"
                found=1
            fi
        done
        [ "$found" = 1 ] && exit 0 || { echo "FAULT NOT ACTIVE"; exit 1; }
        ;;
    *) echo "unknown op: $DCAT_OP" >&2; exit 1 ;;
esac
