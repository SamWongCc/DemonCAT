#!/bin/sh
# rUB_driver_unbind: unbind a UB device from its PCI driver (simulate driver abnormality).
# pci = PCI BDF (e.g. 0000:01:00.0); driver = optional driver name (auto-detected from sysfs).
# inject: echo <pci> > /sys/bus/pci/drivers/<driver>/unbind (inject-only).
# query:  check that the device is no longer bound to the recorded driver.
. "$(dirname "$0")/_common.sh"
pci=${DCAT_PARAM_PCI:-}
driver=${DCAT_PARAM_DRIVER:-}
case "$pci" in
    '') ;;
    *)
        pci=$(printf '%s' "$pci" | tr 'A-Z' 'a-z')
        ub_validate_pci "$pci" || { echo "invalid pci bdf: $pci" >&2; exit 1; }
        ;;
esac
SIDECAR="/tmp/dcat-rUB_driver_unbind-${pci}.bak"

current_driver() {
    _link=$(readlink -f "/sys/bus/pci/devices/$1/driver" 2>/dev/null)
    [ -n "$_link" ] || return 0
    basename "$_link"
}

case "${DCAT_OP:-inject}" in
    inject)
        [ -n "$pci" ] || { echo "missing required param: pci" >&2; exit 1; }
        ub_pci_present "$pci" || { echo "PCI device not found: $pci" >&2; exit 1; }
        if [ -z "$driver" ]; then
            driver=$(current_driver "$pci")
            [ -n "$driver" ] || { echo "device $pci is not bound to any driver" >&2; exit 1; }
        fi
        case "$driver" in
            ''|*[!a-zA-Z0-9_-]*) echo "invalid driver name: '$driver'" >&2; exit 1 ;;
        esac
        [ -e "/sys/bus/pci/drivers/$driver/unbind" ] || { echo "driver '$driver' unbind interface not found" >&2; exit 1; }
        printf '%s\n' "${pci}|${driver}" > "$SIDECAR"
        if echo "$pci" > "/sys/bus/pci/drivers/$driver/unbind" 2>/dev/null; then
            echo "driver unbind on $pci (driver $driver)"
        else
            rm -f "$SIDECAR"
            echo "unbind failed for $pci (driver $driver, need root)" >&2
            exit 1
        fi
        ;;
    query)
        if [ -n "$pci" ]; then
            if [ -f "$SIDECAR" ]; then
                state=$(cat "$SIDECAR")
                bdf=${state%%|*}
                drv=${state#*|}
                cur=$(current_driver "$bdf")
                if [ -z "$cur" ] || [ "$cur" != "$drv" ]; then
                    echo "FAULT CONFIRMED: driver unbind active on $bdf (driver $drv -> '${cur:-none}')"
                    exit 0
                fi
            fi
            echo "FAULT NOT ACTIVE"
            exit 1
        fi
        found=0
        for f in /tmp/dcat-rUB_driver_unbind-*.bak; do
            [ -f "$f" ] || continue
            state=$(cat "$f" 2>/dev/null)
            bdf=${state%%|*}
            drv=${state#*|}
            [ -n "$bdf" ] || continue
            cur=$(current_driver "$bdf")
            if [ -z "$cur" ] || [ "$cur" != "$drv" ]; then
                echo "FAULT CONFIRMED: driver unbind active on $bdf (driver $drv -> '${cur:-none}')"
                found=1
            fi
        done
        [ "$found" = 1 ] && exit 0 || { echo "FAULT NOT ACTIVE"; exit 1; }
        ;;
    *) echo "unknown op: $DCAT_OP" >&2; exit 1 ;;
esac
