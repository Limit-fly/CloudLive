"""Aggregate CloudLive --audit NetLog events. Never emit URLs or headers."""
import collections
import csv
import json
from pathlib import Path
import sys

root = Path("build")
short = "--switch" in sys.argv
phases = {}
for row in (root / "phases.txt").read_text().splitlines():
    t, phase, *active = row.split()
    phases[phase] = (int(t), "".join(active))

# NetLog's tunnel headers associate proxy socket ids with CDN hosts. Count only
# raw socket events, never SSL plaintext, HTTP body or cache read events.
hosts = {}
events = []
with (root / "traffic.json").open(encoding="utf8") as src:
    for line in src:
        if '"constants":' in line:
            constants = json.loads(line.strip().removesuffix(",").split(":", 1)[1])
            break
    names = {v:k for k,v in constants["logEventTypes"].items()}
    offset = int(constants["timeTickOffset"])
    for line in src:
        if not line.startswith('{"'):
            continue
        e, _ = json.JSONDecoder().raw_decode(line)
        if "type" not in e:
            continue
        event = names[e["type"]]
        source = e["source"]["id"]
        p = e.get("params", {})
        if event == "HTTP_TRANSACTION_SEND_TUNNEL_HEADERS" and "line" in p:
            hosts[source] = p["line"].split()[1].split(":")[0]
        if event in ("SOCKET_BYTES_RECEIVED","SOCKET_BYTES_SENT","UDP_BYTES_RECEIVED","UDP_BYTES_SENT"):
            events.append((int(e["time"])+offset, source, event.endswith("SENT"), p["byte_count"], event.startswith("UDP")))

def platform(host):
    if host.endswith(".bilivideo.com") and host.startswith("d") and "gotcha" in host:
        return "B"
    if host.endswith(".edgesrv.com") and host.startswith("stream-"):
        return "Y"
    if host.endswith(".douyincdn.com") and host.startswith("pull-"):
        return "D"

targets = [("catalog-Y","B"),("catalog-D","Y"),("remove-B","B"),
           ("remove-Y","Y"),("remove-D","D"),("leave-multi","B")]
if short:
    targets = [("switch-from-D","D"),("remove-Y","Y")]
if "end" not in phases:
    raise SystemExit("Incomplete test")
report = []
for action, site in targets:
    at, active = phases[action]
    if active["BYD".index(site)] != "1":
        raise SystemExit("No playing video before " + action)
    by_id = collections.Counter()
    for t, sid, sent, count, udp in events:
        if udp and at-10000 <= t < at:
            by_id[sid] += count
    # UDP cannot be mapped to a site from CONNECT headers. Report separately.
    for scope in ("media","all-udp","previous-busy-udp","all-webview"):
        values = [0]*6
        last = -1
        for t,sid,sent,count,udp in events:
            dt = t-at
            if dt < -10000 or dt >= 10000:
                continue
            if scope == "media" and platform(hosts.get(sid,"")) != site:
                continue
            if scope == "all-udp" and not udp:
                continue
            if scope == "previous-busy-udp" and (not udp or by_id[sid]<20000):
                continue
            values[(0 if dt<0 else 2 if dt<2000 else 4)+int(sent)] += count
            if dt >= 0:
                last = max(last,dt)
        if scope == "media" and not any(at-30000<=t<at and not sent and platform(hosts.get(sid,""))==site for t,sid,sent,count,udp in events):
            raise SystemExit("No mapped media before " + action)
        report.append([action,site,scope,*values,last])
        if scope=="media":
            print(report[-1])
out=Path("switch.csv" if short else "traffic.csv")
with out.open("w", encoding="utf8", newline="") as stream:
    writer=csv.writer(stream)
    writer.writerow(["action","site","scope","rx_before_10s","tx_before_10s","rx_first_2s","tx_first_2s","rx_next_8s","tx_next_8s","last_event_ms"])
    writer.writerows(report)


