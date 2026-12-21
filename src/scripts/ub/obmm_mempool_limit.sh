#!/bin/sh
# rUB_obmm_mempool_limit: shrink/limit an OBMM memory pool via sysfs max_total.
# node  = NUMA node id (default 0).
# limit = new max_total value (e.g. 0, 1G, 4096M; see obmm_mempool_sysfs doc).
# inject: save original /sys/kernel/obmm_mempool/obmm-<node>/max_total, write limit.
# clean:  restore original value (idempotent).
# query:  confirm current max_total differs from original.
. "$(dirname "$0")/_common.sh"
node=${DCAT_PARAM_NODE:-0}
limit=${DCAT_PARAM_LIMIT:-}
NODE_DIR="/sys/kernel/obmm_mempool/obmm-${node}"
SIDECAR="/tmp/dcat-rUB_obmm_mempool_limit-${node}.bak"

case "${DCAT_OP:-inject}" in
    inject)
        [ -n "$limit" ] || { echo "missing required param: limit" >&2; exit 1; }
        ub_validate_uint "$node" || { echo "invalid numeric value for node: '$node'" >&2; exit 1; }
        case "$limit" in
            *[!0-9a-fA-FxXkKmMgGtTpP]*) echo "invalid limit value: '$limit'" >&2; exit 1 ;;
        esac
        nodefile="$NODE_DIR/max_total"
        [ -e "$nodefile" ] || { echo "OBMM mempool sysfs not found: $nodefile (need OBMM module loaded)" >&2; exit 1; }
        orig=$(cat "$nodefile" 2>/dev/null)
        if [ -z "$orig" ]; then echo "cannot read $nodefile" >&2; exit 1; fi
        printf '%s\n' "${orig}|${limit}" > "$SIDECAR"
        if echo "$limit" > "$nodefile" 2>/dev/null; then
            echo "limited OBMM mempool node $node max_total: $orig -> $limit"
        else
            rm -f "$SIDECAR"
            echo "failed to write $nodefile (need root / valid limit)" >&2
            exit 1
        fi
        ;;
    clean)
        if [ -n "${DCAT_PARAM_NODE:-}" ]; then files="$SIDECAR"; else
            files=""
            for f in /tmp/dcat-rUB_obmm_mempool_limit-*.bak; do [ -f "$f" ] || continue; files="$files $f"; done
        fi
        cleaned=0
        for f in $files; do
            [ -f "$f" ] || continue
            state=$(cat "$f" 2>/dev/null)
            orig=${state%%|*}
            n=${f##*/dcat-rUB_obmm_mempool_limit-}; n=${n%.bak}
            nodefile="/sys/kernel/obmm_mempool/obmm-${n}/max_total"
            if [ -e "$nodefile" ] && [ -n "$orig" ]; then
                if echo "$orig" > "$nodefile" 2>/dev/null; then
                    echo "restored OBMM mempool node $n max_total=$orig"
                    rm -f "$f"; cleaned=1
                else
                    echo "failed to restore $nodefile" >&2
                    exit 1
                fi
            else
                echo "skip restore for node $n (sysfs missing)"
                rm -f "$f"; cleaned=1
            fi
        done
        [ "$cleaned" = 1 ] || echo "no active OBMM mempool limit injection"
        exit 0
        ;;
    query)
        if [ -n "${DCAT_PARAM_NODE:-}" ]; then files="$SIDECAR"; else
            files=""
            for f in /tmp/dcat-rUB_obmm_mempool_limit-*.bak; do [ -f "$f" ] || continue; files="$files $f"; done
        fi
        found=0
        for f in $files; do
            [ -f "$f" ] || continue
            state=$(cat "$f" 2>/dev/null)
            orig=${state%%|*}
            n=${f##*/dcat-rUB_obmm_mempool_limit-}; n=${n%.bak}
            cur=$(cat "/sys/kernel/obmm_mempool/obmm-${n}/max_total" 2>/dev/null)
            if [ -n "$cur" ] && [ "$cur" != "$orig" ]; then
                echo "FAULT CONFIRMED: OBMM mempool node $n max_total=$cur (orig $orig)"
                found=1
            fi
        done
        [ "$found" = 1 ] && exit 0 || { echo "FAULT NOT ACTIVE"; exit 1; }
        ;;
    *) echo "unknown op: $DCAT_OP" >&2; exit 1 ;;
esac
