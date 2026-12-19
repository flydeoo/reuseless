import json, ipaddress, urllib.request

BASE = "https://developers.google.com/static/crawling/ipranges/"
FILES = ["common-crawlers", "special-crawlers", "user-triggered-fetchers",
         "user-triggered-fetchers-google", "user-triggered-agents"]

nets = set()
for f in FILES:
    with urllib.request.urlopen(f"{BASE}{f}.json") as r:
        for p in json.load(r)["prefixes"]:
            if "ipv4Prefix" in p:
                nets.add(ipaddress.ip_network(p["ipv4Prefix"]))

with open("google.batch", "w") as out:
    for n in sorted(nets):
        key = n.prefixlen.to_bytes(4, "little") + n.network_address.packed
        hexkey = " ".join(f"{b:02x}" for b in key)
        out.write(f"map update pinned /sys/fs/bpf/special_ips key hex {hexkey} value hex 01\n")

print(len(nets), "IPv4 ranges")

