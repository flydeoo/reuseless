# reuseless
A PoC for isolating and steering SO_REUSEPORT traffic across LiteSpeed worker sockets using eBPF

<img width="1158" height="338" alt="image" src="https://github.com/user-attachments/assets/d0fbe959-1ca9-420b-baac-b625619e117a" />

Read the full investigation, from LiteSpeed WebAdmin to Linux kernel internals, in the [Medium article](https://medium.com/@thisisflydeoo/from-litespeed-webadmin-to-kernel-source-code-google-friendly-litespeed-7fb5b88013ab).

## How It Works

On every incoming request to the listening sockets, the eBPF program checks the source IP against the `special_ips` (`lpm_trie`) map populated from `google.batch`:

- **Google IP ranges:** steered to **slots `0-7`** (isolating workers `0-7` for Google traffic).
- **All other traffic:** steered to **slots `8-15`**.





## Prerequisites

- Linux kernel with eBPF `SO_REUSEPORT` and `lpm_trie` support
- `root` or `sudo` privileges
- `clang`, `llvm`, `gcc`
- `bpftool`
- `libbpf` development headers (`-lbpf`)
- `python3`
- `litespeed webserver` with 16 workers



## Usage

Run the orchestration script as root:

```bash
bash pre.sh
