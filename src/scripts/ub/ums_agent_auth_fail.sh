#!/bin/sh
# rUB_ums_agent_auth_fail: make UMS agent auth parameters invalid via sysfs module params.
# params: uid (optional, default 0), gid (optional, default 0).
# inject: save original ums_agent_uid/gid, write new values.
# clean:  restore original values (idempotent).
# query:  confirm current uid/gid differ from original.
. "$(dirname "$0")/_common.sh"
uid_v=${DCAT_PARAM_UID:-0}
gid_v=${DCAT_PARAM_GID:-0}
UID_FILE="/sys/module/ums/parameters/ums_agent_uid"
GID_FILE="/sys/module/ums/parameters/ums_agent_gid"
SIDECAR="/tmp/dcat-rUB_ums_agent_auth_fail.bak"

case "${DCAT_OP:-inject}" in
    inject)
        ub_validate_uint "$uid_v" || { echo "invalid uid: '$uid_v'" >&2; exit 1; }
        ub_validate_uint "$gid_v" || { echo "invalid gid: '$gid_v'" >&2; exit 1; }
        if [ ! -e "$UID_FILE" ] || [ ! -e "$GID_FILE" ]; then
            echo "UMS agent sysfs params not found (need UMS module loaded: /sys/module/ums/parameters/)" >&2
            exit 1
        fi
        orig_uid=$(cat "$UID_FILE" 2>/dev/null)
        orig_gid=$(cat "$GID_FILE" 2>/dev/null)
        [ -n "$orig_uid" ] && [ -n "$orig_gid" ] || { echo "cannot read original ums_agent uid/gid" >&2; exit 1; }
        printf '%s|%s\n' "$orig_uid" "$orig_gid" > "$SIDECAR"
        if echo "$uid_v" > "$UID_FILE" 2>/dev/null && echo "$gid_v" > "$GID_FILE" 2>/dev/null; then
            echo "set ums_agent uid/gid: $orig_uid/$orig_gid -> $uid_v/$gid_v"
        else
            echo "$orig_uid" > "$UID_FILE" 2>/dev/null || true
            echo "$orig_gid" > "$GID_FILE" 2>/dev/null || true
            rm -f "$SIDECAR"
            echo "failed to write $UID_FILE or $GID_FILE (need root)" >&2
            exit 1
        fi
        ;;
    clean)
        if [ ! -f "$SIDECAR" ]; then
            echo "no active ums_agent auth injection"
            exit 0
        fi
        state=$(cat "$SIDECAR" 2>/dev/null)
        ou=${state%%|*}; og=${state#*|}
        echo "$ou" > "$UID_FILE" 2>/dev/null || { echo "failed to restore $UID_FILE" >&2; exit 1; }
        echo "$og" > "$GID_FILE" 2>/dev/null || { echo "failed to restore $GID_FILE" >&2; exit 1; }
        rm -f "$SIDECAR"
        echo "restored ums_agent uid/gid to $ou/$og"
        exit 0
        ;;
    query)
        if [ ! -f "$SIDECAR" ]; then
            echo "FAULT NOT ACTIVE"
            exit 1
        fi
        state=$(cat "$SIDECAR" 2>/dev/null)
        ou=${state%%|*}; og=${state#*|}
        cu=$(cat "$UID_FILE" 2>/dev/null)
        cg=$(cat "$GID_FILE" 2>/dev/null)
        if [ "$cu" != "$ou" ] || [ "$cg" != "$og" ]; then
            echo "FAULT CONFIRMED: ums_agent uid/gid changed (uid=$cu gid=$cg)"
            exit 0
        fi
        echo "FAULT NOT ACTIVE"
        exit 1
        ;;
    *) echo "unknown op: $DCAT_OP" >&2; exit 1 ;;
esac
