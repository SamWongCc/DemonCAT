# shellcheck shell=bash
# _common.sh — ub module shared helpers. Sourced by rUB_*.sh scripts.

ub_validate_pci() {
    case "$1" in
        ''|*[!0-9a-fA-F:.]*) return 1 ;;
    esac
    return 0
}

ub_pci_present() {
    [ -d "/sys/bus/pci/devices/$1" ]
}

ub_require_cmd() {
    for _cmd in "$@"; do
        command -v "$_cmd" >/dev/null 2>&1 || {
            echo "missing required command: $_cmd" >&2
            return 1
        }
    done
    return 0
}

ub_module_loaded() {
    grep -q "^$1 " /proc/modules 2>/dev/null
}

ub_module_whitelist() {
    case "$1" in
        ubcore|uburma|udma|cdma|ummu|ummu_core|obmm|ubus|ubase|unic|ubagg|ums|mami_ubfabric|mami_fmdevm|mami_linkcom|mami_mctrlq|drv_auth|drv_xshmem)
            return 0 ;;
        *)
            return 1 ;;
    esac
}

ub_validate_uint() {
    case "$1" in
        ''|*[!0-9]*) return 1 ;;
    esac
    return 0
}

ub_validate_num() {
    case "$1" in
        ''|*[!0-9a-fA-FxX]*) return 1 ;;
    esac
    return 0
}

ub_find_ubfm_file() {
    for _d in /sys/devices/platform/ubdevm /sys/bus/platform/devices/ubdevm /sys/devices/platform/*; do
        if [ -e "$_d/$1" ]; then
            echo "$_d/$1"
            return 0
        fi
    done
    return 1
}

ub_validate_service() {
    case "$1" in
        ''|*[!a-zA-Z0-9_-]*)
            echo "invalid service name: '$1' (alphanumeric, underscore, hyphen only)" >&2
            return 1 ;;
    esac
    case "$1" in
        sshd|sshd-test|network|NetworkManager|firewalld|iptables|systemd|dbus|docker|containerd)
            echo "service '$1' is not allowed to be stopped" >&2
            return 1 ;;
    esac
    return 0
}
