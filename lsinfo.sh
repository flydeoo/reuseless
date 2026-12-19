#!/bin/bash

OUTPUT="/root/litespeed_workers.txt"
SHOW_PID=0
SHOW_FD=0

usage() {
    echo "Usage: $0 [-p] [-f]" >&2
    echo "  -p  Show Main PID of lshttpd.service" >&2
    echo "  -f  Show file descriptors (fd) for LiteSpeed workers" >&2
    exit 1
}

while getopts ":fp" opt; do
    case "$opt" in
        f) SHOW_FD=1 ;;
        p) SHOW_PID=1 ;;
        *) usage ;;
    esac
done

if (( SHOW_PID == 0 && SHOW_FD == 0 )); then
    usage
fi

parts=()

if (( SHOW_PID == 1 )); then
    main_pid=$(systemctl show -p MainPID --value lshttpd.service | tr -d '[:space:]')
    [[ -n "$main_pid" ]] && parts+=("$main_pid")
fi

if (( SHOW_FD == 1 )); then
    : > "$OUTPUT"

    # Single ss call for all :443 listening sockets, filtered to worker PIDs
    ss_out=$(ss -ntlp '( sport = :443 )')

    while read -r pid worker; do
        printf '%s\n' "$ss_out" |
            grep -oE "pid=${pid},fd=[0-9]+" |
            cut -d= -f3 >> "$OUTPUT"
    done < <(
        systemctl status lsws --no-pager |
        sed -nE 's/.*├─ *([0-9]+) "litespeed \(lshttpd - (#.*)\)".*/\1 \2/p;
                s/.*└─ *([0-9]+) "litespeed \(lshttpd - (#.*)\)".*/\1 \2/p'
    )

    fds=$(tr '\n' ' ' < "$OUTPUT" | xargs)
    [[ -n "$fds" ]] && parts+=("$fds")
fi

printf '%s\n' "${parts[*]}"
