
set -euo pipefail

SCRIPT_DIR="$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")" && pwd)"
LSINFO="${SCRIPT_DIR}/lsinfo.sh"

step() {
    local msg="$1"
    shift
    printf '[..] %s\n' "$msg"
    if "$@"; then
        printf '[OK] %s\n' "$msg"
    else
        local rc=$?
        printf '[ERR] %s (exit code %d) - halting.\n' "$msg" "$rc" >&2
        exit "$rc"
    fi
}

step_shell() {
    local msg="$1"
    local cmd="$2"
    printf '[..] %s\n' "$msg"
    if bash -o pipefail -c "$cmd"; then
        printf '[OK] %s\n' "$msg"
    else
        local rc=$?
        printf '[ERR] %s (exit code %d) - halting.\n' "$msg" "$rc" >&2
        exit "$rc"
    fi
}

# Verify prerequisites
for f in "$LSINFO" detach.c feed_sockets_map.c google_ip.py route.c attach.c; do
    if [[ ! -e "$f" ]]; then
        printf '[ERR] Missing required file: %s\n' "$f" >&2
        exit 1
    fi
done

step "Remove old pinned maps" rm -f /sys/fs/bpf/sockets /sys/fs/bpf/special_ips

step "Compile detach.c" gcc -O2 -Wall -o detach detach.c

printf '[..] Detach using first pid and first fd (errors ignored)\n'
if bash -o pipefail -c "bash '$LSINFO' -pf | awk '{print \$1, \$2}' | xargs ./detach"; then
    printf '[OK] Detach finished\n'
else
    rc=$?
    printf '[WARN] detach returned exit code %d - continuing.\n' "$rc" >&2
fi

step "Create pinned sockets map" \
    sudo bpftool map create /sys/fs/bpf/sockets type reuseport_sockarray key 4 value 8 entries 16 name sockets

step "Compile feed_sockets_map.c" gcc feed_sockets_map.c -o feed_sockets_map -lbpf
step_shell "Feed sockets map" "bash '$LSINFO' -pf | xargs ./feed_sockets_map"

step "Create pinned special_ips map" \
    sudo bpftool map create /sys/fs/bpf/special_ips type lpm_trie key 8 value 1 entries 4096 name special_ips flags 1

step "Generate google.batch" python3 google_ip.py
if [[ ! -s google.batch ]]; then
    printf '[ERR] google.batch is missing or empty - halting.\n' >&2
    exit 1
fi

step "Load google.batch into bpftool" sudo bpftool batch file google.batch

step "Compile BPF program route.o" \
    clang -O2 -g -target bpf -I"/usr/include/$(uname -m)-linux-gnu" -c route.c -o route.o

step "Remove previous pinned prog slot0 (if present)" sudo rm -f /sys/fs/bpf/slot0

step "Load and pin route.o to slot0" \
    sudo bpftool prog load route.o /sys/fs/bpf/slot0 \
        map name sockets pinned /sys/fs/bpf/sockets \
        map name special_ips pinned /sys/fs/bpf/special_ips

step "Compile attach.c" gcc attach.c -o attach -lbpf
step_shell "Attach program using main PID and all FDs" "bash '$LSINFO' -pf | xargs ./attach"

printf '[DONE] Trace log with: cat /sys/kernel/tracing/trace_pipe\n'

