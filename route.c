
#include <linux/bpf.h>
#include <linux/if_ether.h>
#include <bpf/bpf_helpers.h>
#include <bpf/bpf_endian.h>


#define SLOTS_PER_GROUP 8
#define SPECIAL_BASE    0                  /* slots 0..7  */
#define DEFAULT_BASE    SLOTS_PER_GROUP    /* slots 8..15 */



struct lpm_key {
    __u32 prefixlen;
    __u32 ip;            /* IPv4, network byte order */
};

struct {
    __uint(type, BPF_MAP_TYPE_LPM_TRIE);
    __uint(max_entries, 4096);
    __type(key, struct lpm_key);
    __type(value, __u8);
    __uint(map_flags, BPF_F_NO_PREALLOC);
} special_ips SEC(".maps");




struct {
    __uint(type, BPF_MAP_TYPE_REUSEPORT_SOCKARRAY);
    __uint(max_entries, 2 * SLOTS_PER_GROUP);
    __type(key, __u32);
    __type(value, __u64);
} sockets SEC(".maps");

SEC("sk_reuseport")
int route(struct sk_reuseport_md *ctx)
{
    __u32 key;
    __u32 src_ip = 0;
    long err;

    /* IPv4 only: read the source address (offset 12 in the IP header) */
    if (ctx->eth_protocol == bpf_htons(ETH_P_IP))
        bpf_skb_load_bytes_relative(ctx, 12, &src_ip, 4, BPF_HDR_START_NET);



    /* pick a slot inside the group by tuple hash */
    key = ctx->hash % SLOTS_PER_GROUP;


    struct lpm_key k = { .prefixlen = 32, .ip = src_ip };

    int is_google = bpf_map_lookup_elem(&special_ips, &k) != 0;

    if (is_google)
        key += SPECIAL_BASE;
    else
        key += DEFAULT_BASE;


    err = bpf_sk_select_reuseport(ctx, &sockets, &key, 0);

    /* goes to the kernel trace ring buffer(/sys/kernel/tracing/trace_pipe). err != 0 means selection failed */

    if (is_google)
        bpf_printk("google: src=%pI4 slot=%u err=%ld", &src_ip, key, err);
    else
        bpf_printk("normal: src=%pI4 slot=%u err=%ld", &src_ip, key, err);


    return SK_PASS;
}

char LICENSE[] SEC("license") = "GPL";

