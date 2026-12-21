#!/bin/sh
# rUB_pcie_down: downgrade PCIe link speed of a UB device via setpci.
# pci = PCI BDF (e.g. 0000:01:00.0); gen = target generation 1-3 (default 1).
# inject: set Target Link Speed on endpoint + upstream root port, retrain link.
# clean:  restore original LnkCtl2 values, retrain link.
# query:  report current link speed for sidecar-recorded devices.
. "$(dirname "$0")/_common.sh"
pci=${DCAT_PARAM_PCI:-}
gen=${DCAT_PARAM_GEN:-1}
case "$pci" in
    '') ;;
    *)
        pci=$(printf '%s' "$pci" | tr 'A-Z' 'a-z')
        ub_validate_pci "$pci" || { echo "invalid pci bdf: $pci" >&2; exit 1; }
        ;;
esac
SIDECAR="/tmp/dcat-rUB_pcie_down-${pci}.bak"

gen_speed() { case "$1" in 1) echo "2.5";; 2) echo "5";; 3) echo "8";; *) echo "2.5";; esac; }

get_parent_bdf() {
    _p=$(readlink -f "/sys/bus/pci/devices/$1/.." 2>/dev/null)
    [ -n "$_p" ] && basename "$_p"
}

get_cap_off() { setpci -s "$1" 34.B 2>/dev/null; }

read_lnkctl2() {
    _off=$(printf '%x' $((0x$2 + 0x30)))
    setpci -s "$1" "${_off}.L" 2>/dev/null
}

write_lnkctl2() {
    _off=$(printf '%x' $((0x$2 + 0x30)))
    setpci -s "$1" "${_off}.L=$3" 2>/dev/null
}

retrain_link() {
    _off=$(printf '%x' $((0x$2 + 0x10)))
    _cur=$(setpci -s "$1" "${_off}.W" 2>/dev/null)
    [ -n "$_cur" ] || return 1
    _new=$(printf '%04x' $((0x$_cur | 0x0020)))
    setpci -s "$1" "${_off}.W=$_new" 2>/dev/null
}

get_link_speed() { lspci -s "$1" -vvv 2>/dev/null | grep 'LnkSta:' | head -1 | grep -oE 'Speed [0-9.]+GT/s'; }

restore_one() {
    _state=$(cat "$1" 2>/dev/null)
    [ -n "$_state" ] || return 0
    _bdf=${_state%%|*}; _rest=${_state#*|}
    _parent=${_rest%%|*}; _rest=${_rest#*|}
    _cap_n=${_rest%%|*}; _rest=${_rest#*|}
    _cap_p=${_rest%%|*}; _rest=${_rest#*|}
    _orig_n=${_rest%%|*}; _rest=${_rest#*|}
    _orig_p=${_rest%%|*}; _rest=${_rest#*|}
    _orig_speed=${_rest}
    write_lnkctl2 "$_bdf" "$_cap_n" "$_orig_n"
    write_lnkctl2 "$_parent" "$_cap_p" "$_orig_p"
    retrain_link "$_parent" "$_cap_p"
    sleep 3
    echo "restored $1: $(get_link_speed "$_bdf") (original was $_orig_speed)"
    rm -f "$1"
}

case "${DCAT_OP:-inject}" in
    inject)
        [ -n "$pci" ] || { echo "missing required param: pci" >&2; exit 1; }
        case "$gen" in 1|2|3) ;; *) echo "gen must be 1-3 (1=Gen1 2.5GT/s, 2=Gen2 5GT/s, 3=Gen3 8GT/s)" >&2; exit 1 ;; esac
        ub_pci_present "$pci" || { echo "PCI device not found: $pci" >&2; exit 1; }
        ub_require_cmd setpci lspci || exit 1

        parent_bdf=$(get_parent_bdf "$pci")
        [ -n "$parent_bdf" ] || { echo "cannot find upstream root port for $pci" >&2; exit 1; }
        cap_n=$(get_cap_off "$pci")
        cap_p=$(get_cap_off "$parent_bdf")
        [ -n "$cap_n" ] && [ -n "$cap_p" ] || { echo "cannot read PCIe capability offset for $pci / $parent_bdf" >&2; exit 1; }
        orig_n=$(read_lnkctl2 "$pci" "$cap_n")
        orig_p=$(read_lnkctl2 "$parent_bdf" "$cap_p")
        [ -n "$orig_n" ] && [ -n "$orig_p" ] || { echo "cannot read LnkCtl2 for $pci / $parent_bdf" >&2; exit 1; }
        orig_speed=$(get_link_speed "$pci")

        printf '%s\n' "${pci}|${parent_bdf}|${cap_n}|${cap_p}|${orig_n}|${orig_p}|${orig_speed}" > "$SIDECAR"

        new_n=$(printf '%08x' $(( (0x$orig_n & 0xFFFFFFF0) | gen )))
        new_p=$(printf '%08x' $(( (0x$orig_p & 0xFFFFFFF0) | gen )))
        if ! write_lnkctl2 "$pci" "$cap_n" "$new_n" || ! write_lnkctl2 "$parent_bdf" "$cap_p" "$new_p" || ! retrain_link "$parent_bdf" "$cap_p"; then
            restore_one "$SIDECAR" >/dev/null 2>&1 || rm -f "$SIDECAR"
            echo "failed to set PCIe link speed for $pci (need root/setpci)" >&2
            exit 1
        fi
        sleep 3
        cur_speed=$(get_link_speed "$pci")
        target_speed="$(gen_speed "$gen")GT/s"
        echo "ub pci $pci (parent $parent_bdf): ${orig_speed} -> Gen$gen ($target_speed), current: ${cur_speed}"
        ;;
    clean)
        if [ -n "$pci" ]; then
            if [ -f "$SIDECAR" ]; then
                restore_one "$SIDECAR"
            else
                echo "no active pcie_down injection for $pci"
            fi
        else
            found=0
            for f in /tmp/dcat-rUB_pcie_down-*.bak; do
                [ -f "$f" ] || continue
                found=1
                restore_one "$f"
            done
            [ "$found" = 1 ] || echo "no active pcie_down injection"
        fi
        exit 0
        ;;
    query)
        if [ -n "$pci" ]; then
            if [ -f "$SIDECAR" ]; then
                state=$(cat "$SIDECAR")
                bdf=${state%%|*}
                echo "FAULT CONFIRMED: PCIe link downgraded on $bdf (current: $(get_link_speed "$bdf"))"
                exit 0
            fi
            echo "FAULT NOT ACTIVE"
            exit 1
        fi
        found=0
        for f in /tmp/dcat-rUB_pcie_down-*.bak; do
            [ -f "$f" ] || continue
            state=$(cat "$f")
            bdf=${state%%|*}
            echo "FAULT CONFIRMED: PCIe link downgraded on $bdf (current: $(get_link_speed "$bdf"))"
            found=1
        done
        [ "$found" = 1 ] && exit 0 || { echo "FAULT NOT ACTIVE"; exit 1; }
        ;;
    *) echo "unknown op: $DCAT_OP" >&2; exit 1 ;;
esac
