#!/bin/sh
# rUB_urma_jfr_exhaust: exhaust URMA JFR resources by holding a urma_diag server.
# dev     = URMA device name (e.g. udma1), required.
# jettys  = number of jettys / JFRs to create (default 1024; --jettys_pre_jfr 1 => 1 JFR per jetty).
# eid_idx = EID index (default 0).
# port    = TCP control port passed to urma_diag -P (optional, default 21115).
# extra   = extra urma_diag arguments (optional, appended).
# inject: start urma_diag server in background; record pid.
# clean:  kill the launched process group (idempotent).
# query:  confirm the holder process is alive (use `urma_admin show dev <dev> jfr` to inspect count).
# Prerequisite: urma_diag from UMDK tools.
. "$(dirname "$0")/_common.sh"
dev=${DCAT_PARAM_DEV:-}
jettys=${DCAT_PARAM_JETTYS:-1024}
eid_idx=${DCAT_PARAM_EID_IDX:-0}
port=${DCAT_PARAM_PORT:-}
extra=${DCAT_PARAM_EXTRA:-}
case "$dev" in
    '') ;;
    *[!a-zA-Z0-9_-]*) echo "invalid dev name: '$dev'" >&2; exit 1 ;;
esac
PIDFILE="/tmp/dcat-rUB_urma_jfr_exhaust-${dev}.pid"
LOG="/tmp/dcat-rUB_urma_jfr_exhaust-${dev}.log"

case "${DCAT_OP:-inject}" in
    inject)
        [ -n "$dev" ] || { echo "missing required param: dev" >&2; exit 1; }
        ub_validate_uint "$jettys" || { echo "invalid jettys value: '$jettys'" >&2; exit 1; }
        [ "$jettys" -ge 1 ] || { echo "jettys must be >= 1" >&2; exit 1; }
        ub_validate_uint "$eid_idx" || { echo "invalid eid_idx: '$eid_idx'" >&2; exit 1; }
        if [ -n "$port" ]; then
            ub_validate_uint "$port" || { echo "invalid port: '$port'" >&2; exit 1; }
        fi
        ub_require_cmd urma_diag || {
            echo "urma_diag not found (install UMDK tools; see openEuler/umdk)" >&2
            exit 1
        }
        if [ -f "$PIDFILE" ] && kill -0 "$(cat "$PIDFILE" 2>/dev/null)" 2>/dev/null; then
            echo "URMA JFR exhaustion already active for $dev (clean first)" >&2
            exit 1
        fi
        rm -f "$PIDFILE"
        set -- urma_diag --op write -d "$dev" --eid_idx "$eid_idx" -J "$jettys" \
            --jettys_pre_jfr 1 --seg_pre_jetty --pattern_index 1 --tp_aware --ctp --enable_ipv6
        if [ -n "$port" ]; then set -- "$@" -P "$port"; fi
        # shellcheck disable=SC2086
        setsid "$@" $extra > "$LOG" 2>&1 &
        pid=$!
        printf '%s\n' "$pid" > "$PIDFILE"
        sleep 1
        if ! kill -0 "$pid" 2>/dev/null; then
            echo "urma_diag holder exited immediately for $dev (jettys=$jettys, jfr per jetty); log:" >&2
            tail -5 "$LOG" >&2 2>/dev/null
            rm -f "$PIDFILE"
            exit 1
        fi
        echo "started urma_diag JFR holder for $dev (jettys=$jettys pid=$pid)"
        ;;
    clean)
        if [ -n "$dev" ]; then
            files="$PIDFILE"
        else
            files=""
            for f in /tmp/dcat-rUB_urma_jfr_exhaust-*.pid; do
                [ -f "$f" ] || continue
                files="$files $f"
            done
        fi
        cleaned=0
        for f in $files; do
            [ -f "$f" ] || continue
            pid=$(cat "$f" 2>/dev/null)
            if [ -n "$pid" ]; then
                kill -TERM "-$pid" 2>/dev/null
                kill -TERM "$pid" 2>/dev/null
                sleep 0.2
                kill -KILL "-$pid" 2>/dev/null
                kill -KILL "$pid" 2>/dev/null
                echo "stopped urma_diag JFR holder pid=$pid"
            fi
            rm -f "$f"
            cleaned=1
        done
        [ "$cleaned" = 1 ] || echo "no active URMA JFR exhaustion"
        exit 0
        ;;
    query)
        if [ -n "$dev" ]; then
            files="$PIDFILE"
        else
            files=""
            for f in /tmp/dcat-rUB_urma_jfr_exhaust-*.pid; do
                [ -f "$f" ] || continue
                files="$files $f"
            done
        fi
        found=0
        for f in $files; do
            [ -f "$f" ] || continue
            pid=$(cat "$f" 2>/dev/null)
            key=${f##*/dcat-rUB_urma_jfr_exhaust-}; key=${key%.pid}
            if [ -n "$pid" ] && kill -0 "$pid" 2>/dev/null; then
                echo "FAULT CONFIRMED: URMA JFR holder active (dev=$key pid=$pid)"
                found=1
            fi
        done
        [ "$found" = 1 ] && exit 0 || { echo "FAULT NOT ACTIVE"; exit 1; }
        ;;
    *) echo "unknown op: $DCAT_OP" >&2; exit 1 ;;
esac
