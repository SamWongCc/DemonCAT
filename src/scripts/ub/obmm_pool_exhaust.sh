#!/bin/sh
# rUB_obmm_pool_exhaust: consume OBMM memory export capacity via obmmctl.
# size  = bytes to export per segment (e.g. 512M, 1G); required.
# node  = local NUMA node id (default 0).
# count = number of export segments (default 1).
# inject: run `obmmctl export --size <size> --node <node>` count times; record mem_ids.
# clean:  `obmmctl unexport --memid <id>` for each recorded id (idempotent).
# query:  confirm recorded exports are still present (/dev/obmm_shmdev<id> or obmmctl).
# Prerequisite: obmmctl (https://atomgit.com/obmm-ecology/obmmctl) and libobmm installed.
. "$(dirname "$0")/_common.sh"
size=${DCAT_PARAM_SIZE:-}
node=${DCAT_PARAM_NODE:-0}
count=${DCAT_PARAM_COUNT:-1}
SIDECAR="/tmp/dcat-rUB_obmm_pool_exhaust-${node}.bak"

case "${DCAT_OP:-inject}" in
    inject)
        [ -n "$size" ] || { echo "missing required param: size" >&2; exit 1; }
        ub_validate_uint "$node" || { echo "invalid numeric value for node: '$node'" >&2; exit 1; }
        ub_validate_uint "$count" || { echo "invalid numeric value for count: '$count'" >&2; exit 1; }
        [ "$count" -ge 1 ] || { echo "count must be >= 1" >&2; exit 1; }
        ub_require_cmd obmmctl || {
            echo "obmmctl not found (build/install from https://atomgit.com/obmm-ecology/obmmctl)" >&2
            exit 1
        }
        if [ -f "$SIDECAR" ]; then
            echo "OBMM pool exhaust already active for node $node (clean first)" >&2
            exit 1
        fi
        : > "$SIDECAR"
        i=0
        while [ "$i" -lt "$count" ]; do
            out=$(obmmctl export --size "$size" --node "$node" 2>&1) || {
                echo "obmmctl export failed: $out" >&2
                [ -s "$SIDECAR" ] || rm -f "$SIDECAR"
                exit 1
            }
            id=$(printf '%s\n' "$out" | awk '/^Exported:/ { print $2; exit }')
            [ -n "$id" ] || {
                echo "cannot parse mem_id from obmmctl output: $out" >&2
                [ -s "$SIDECAR" ] || rm -f "$SIDECAR"
                exit 1
            }
            printf '%s\n' "$id" >> "$SIDECAR"
            i=$((i + 1))
        done
        echo "exported $count OBMM segment(s) size=$size node=$node (ids: $(tr '\n' ' ' < "$SIDECAR"))"
        ;;
    clean)
        if [ -n "$node" ]; then
            files="$SIDECAR"
        else
            files=""
            for f in /tmp/dcat-rUB_obmm_pool_exhaust-*.bak; do
                [ -f "$f" ] || continue
                files="$files $f"
            done
        fi
        require_obmmctl=0
        cleaned=0
        for f in $files; do
            [ -f "$f" ] || continue
            if ! command -v obmmctl >/dev/null 2>&1; then
                require_obmmctl=1
                break
            fi
            remaining=""
            while IFS= read -r id; do
                [ -n "$id" ] || continue
                if obmmctl unexport --memid "$id" >/dev/null 2>&1; then
                    echo "unexported OBMM segment $id"
                else
                    echo "failed to unexport OBMM segment $id" >&2
                    remaining="$remaining$id
"
                fi
            done < "$f"
            if [ -n "$remaining" ]; then
                printf '%s' "$remaining" > "$f"
            else
                rm -f "$f"
                cleaned=1
            fi
        done
        if [ "$require_obmmctl" = 1 ]; then
            echo "obmmctl not found; cannot unexport OBMM segments (install obmmctl)" >&2
            exit 1
        fi
        [ "$cleaned" = 1 ] || echo "no active OBMM pool exhaust injection"
        exit 0
        ;;
    query)
        if [ -n "$node" ]; then
            files="$SIDECAR"
        else
            files=""
            for f in /tmp/dcat-rUB_obmm_pool_exhaust-*.bak; do
                [ -f "$f" ] || continue
                files="$files $f"
            done
        fi
        found=0
        for f in $files; do
            [ -f "$f" ] || continue
            while IFS= read -r id; do
                [ -n "$id" ] || continue
                if [ -e "/dev/obmm_shmdev$id" ]; then
                    echo "FAULT CONFIRMED: OBMM segment $id still exported (file $f)"
                    found=1
                fi
            done < "$f"
        done
        [ "$found" = 1 ] && exit 0 || { echo "FAULT NOT ACTIVE"; exit 1; }
        ;;
    *) echo "unknown op: $DCAT_OP" >&2; exit 1 ;;
esac
