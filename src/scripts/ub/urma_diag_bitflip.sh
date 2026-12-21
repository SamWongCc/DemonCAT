#!/bin/sh
# rUB_urma_diag_bitflip: run urma_diag server+client pair with --inject to inject
# data-plane bit errors (requires urma_diag built with -DDIAG_ENABLE_INJECT), and
# verify the client detects bit errors (client exit code 2). inject-only.
# Params: dev (required), server_ip (required), inject (required, e.g. "0:3" or "0:3,0:100"),
#         op (write|read, default write), eid_idx (default 0), size (default 16M),
#         iters (default 1), port (optional -P), extra (optional extra diag args).
. "$(dirname "$0")/_common.sh"
dev=${DCAT_PARAM_DEV:-}
server_ip=${DCAT_PARAM_SERVER_IP:-}
inject=${DCAT_PARAM_INJECT:-}
op=${DCAT_PARAM_OP:-write}
eid_idx=${DCAT_PARAM_EID_IDX:-0}
size=${DCAT_PARAM_SIZE:-16M}
iters=${DCAT_PARAM_ITERS:-1}
port=${DCAT_PARAM_PORT:-}
extra=${DCAT_PARAM_EXTRA:-}

case "${DCAT_OP:-inject}" in
    inject)
        [ -n "$dev" ] || { echo "missing required param: dev" >&2; exit 1; }
        [ -n "$server_ip" ] || { echo "missing required param: server_ip" >&2; exit 1; }
        [ -n "$inject" ] || { echo "missing required param: inject" >&2; exit 1; }
        case "$dev" in *[!a-zA-Z0-9_-]*) echo "invalid dev: '$dev'" >&2; exit 1 ;; esac
        case "$server_ip" in *[!A-Za-z0-9_.:-]*) echo "invalid server_ip: '$server_ip'" >&2; exit 1 ;; esac
        case "$inject" in *[!0-9:,]*) echo "invalid inject list: '$inject' (expect round:bit[,round:bit...])" >&2; exit 1 ;; esac
        case "$op" in write|read) ;; *) echo "op must be write or read" >&2; exit 1 ;; esac
        ub_validate_uint "$eid_idx" || { echo "invalid eid_idx: '$eid_idx'" >&2; exit 1; }
        ub_validate_uint "$iters" || { echo "invalid iters: '$iters'" >&2; exit 1; }
        [ "$iters" -ge 1 ] || { echo "iters must be >= 1" >&2; exit 1; }
        case "$size" in ''|*[!0-9KkMmGg]*) echo "invalid size: '$size'" >&2; exit 1 ;; esac
        if [ -n "$port" ]; then ub_validate_uint "$port" || { echo "invalid port: '$port'" >&2; exit 1; }; fi
        ub_require_cmd urma_diag || { echo "urma_diag not found (install UMDK tools)" >&2; exit 1; }
        if ! urma_diag --help 2>&1 | grep -q -- '--inject'; then
            echo "urma_diag has no --inject option (rebuild with -DDIAG_ENABLE_INJECT)" >&2
            exit 1
        fi

        SLOG="/tmp/dcat-rUB_urma_diag_bitflip-server.log"
        CLOG="/tmp/dcat-rUB_urma_diag_bitflip-client.log"
        set -- urma_diag --op "$op" -d "$dev" --eid_idx "$eid_idx" -s "$size" -n "$iters" \
            --pattern_index 1 --tp_aware --ctp --enable_ipv6 --bind_ip "$server_ip"
        if [ -n "$port" ]; then set -- "$@" -P "$port"; fi
        # --inject must be active on the verifying side: server for write, client for read;
        # pass it to both sides (same as urma_diag diag_test_suite.sh).
        for inj in $(printf '%s' "$inject" | tr ',' ' '); do
            set -- "$@" --inject "$inj"
        done
        # shellcheck disable=SC2086
        setsid "$@" $extra > "$SLOG" 2>&1 &
        spid=$!

        ok=0
        i=0
        while [ "$i" -lt 50 ]; do
            if grep -q "Waiting for client" "$SLOG" 2>/dev/null; then ok=1; break; fi
            if ! kill -0 "$spid" 2>/dev/null; then break; fi
            sleep 0.2
            i=$((i + 1))
        done
        if [ "$ok" != 1 ]; then
            echo "urma_diag server did not reach listen state; server log:" >&2
            tail -10 "$SLOG" >&2 2>/dev/null
            kill -TERM "-$spid" 2>/dev/null; kill -TERM "$spid" 2>/dev/null
            kill -KILL "-$spid" 2>/dev/null; kill -KILL "$spid" 2>/dev/null
            exit 1
        fi

        set -- urma_diag --op "$op" -d "$dev" --eid_idx "$eid_idx" -s "$size" -n "$iters" \
            --pattern_index 1 --tp_aware --ctp --enable_ipv6 --bind_ip "$server_ip"
        if [ -n "$port" ]; then set -- "$@" -P "$port"; fi
        set -- "$@" -S "$server_ip"
        for inj in $(printf '%s' "$inject" | tr ',' ' '); do
            set -- "$@" --inject "$inj"
        done
        # shellcheck disable=SC2086
        "$@" $extra > "$CLOG" 2>&1
        rc=$?

        kill -TERM "-$spid" 2>/dev/null; kill -TERM "$spid" 2>/dev/null
        sleep 0.2
        kill -KILL "-$spid" 2>/dev/null; kill -KILL "$spid" 2>/dev/null
        wait "$spid" 2>/dev/null

        if [ "$rc" = 2 ]; then
            echo "bit error injected and detected by urma_diag (client rc=2)"
            exit 0
        fi
        echo "bit error injection check failed: client rc=$rc (expected 2); client log:" >&2
        tail -15 "$CLOG" >&2 2>/dev/null
        exit 1
        ;;
    *) echo "unknown op: $DCAT_OP (rUB_urma_diag_bitflip is inject-only)" >&2; exit 1 ;;
esac
