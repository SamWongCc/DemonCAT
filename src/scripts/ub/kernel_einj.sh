#!/bin/sh
# rUB_kernel_einj: inject a hardware error via ACPI EINJ debugfs (inject-only).
# Requires kernel CONFIG_ACPI_APEI_EINJ + mounted debugfs (/sys/kernel/debug/apei/einj).
# error_type = EINJ error type (e.g. 0x8 memory error; see available_error_type on target);
# param1..param4 = optional EINJ parameters (write only when provided).
. "$(dirname "$0")/_common.sh"
err_type=${DCAT_PARAM_ERROR_TYPE:-}
p1=${DCAT_PARAM_PARAM1:-}
p2=${DCAT_PARAM_PARAM2:-}
p3=${DCAT_PARAM_PARAM3:-}
p4=${DCAT_PARAM_PARAM4:-}
EINJ_DIR="/sys/kernel/debug/apei/einj"

check_num() {
    case "$1" in
        ''|*[!0-9a-fA-FxX]*) return 1 ;;
    esac
    return 0
}

case "${DCAT_OP:-inject}" in
    inject)
        [ -n "$err_type" ] || { echo "missing required param: error_type" >&2; exit 1; }
        check_num "$err_type" || { echo "invalid error_type: '$err_type'" >&2; exit 1; }
        for v in "$p1" "$p2" "$p3" "$p4"; do
            if [ -n "$v" ]; then check_num "$v" || { echo "invalid EINJ parameter: '$v'" >&2; exit 1; }; fi
        done
        [ -d "$EINJ_DIR" ] || { echo "ACPI EINJ interface not found: $EINJ_DIR (need CONFIG_ACPI_APEI_EINJ + mounted debugfs)" >&2; exit 1; }
        [ -w "$EINJ_DIR/error_type" ] || { echo "$EINJ_DIR/error_type not writable (need root)" >&2; exit 1; }
        echo "$err_type" > "$EINJ_DIR/error_type" 2>/dev/null || { echo "failed to set error_type" >&2; exit 1; }
        if [ -n "$p1" ]; then echo "$p1" > "$EINJ_DIR/param1" 2>/dev/null || { echo "failed to set param1" >&2; exit 1; }; fi
        if [ -n "$p2" ]; then echo "$p2" > "$EINJ_DIR/param2" 2>/dev/null || { echo "failed to set param2" >&2; exit 1; }; fi
        if [ -n "$p3" ]; then echo "$p3" > "$EINJ_DIR/param3" 2>/dev/null || { echo "failed to set param3" >&2; exit 1; }; fi
        if [ -n "$p4" ]; then echo "$p4" > "$EINJ_DIR/param4" 2>/dev/null || { echo "failed to set param4" >&2; exit 1; }; fi
        if echo 1 > "$EINJ_DIR/error_inject" 2>/dev/null; then
            echo "triggered EINJ error injection (error_type=$err_type)"
        else
            echo "failed to trigger EINJ error_inject (check available_error_type / platform support)" >&2
            exit 1
        fi
        ;;
    *) echo "unknown op: $DCAT_OP (rUB_kernel_einj is inject-only)" >&2; exit 1 ;;
esac
