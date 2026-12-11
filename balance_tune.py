"""Automatic balance pass: plays full round-robins between same-level CPUs (pc/test_balance.c), then nudges each fighter's damage and
weight multipliers in tools/balance.json toward a 50% win rate. Run: python3 tools/balance_tune.py [iterations]"""
import json, os, re, subprocess, sys
ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
SCR = os.environ.get("LSW_SCRATCH", "/tmp")
BAL = os.path.join(ROOT, "tools", "balance.json")
def build():
    subprocess.check_call(["python3", os.path.join(ROOT, "tools", "gen_data.py")], stdout=subprocess.DEVNULL)
    src = ["test_balance.c"] + ["../source/%s" % f for f in ("game.c", "ai.c", "data_gen.c")]
    subprocess.check_call(["gcc", "-std=c11", "-O2", "-I../source"] + src + ["-lm", "-o", SCR + "/test_balance"], cwd=os.path.join(ROOT, "pc"))
def measure():
    tot = {}; cnt = {}
    for lv in (2, 4, 6, 8, 9):
        out = subprocess.check_output([SCR + "/test_balance", str(lv), "5400"], text=True)
        for line in out.splitlines()[1:]:
            m = re.match(r"\s*\d+\s+(\w+)\s+([\d.]+)%", line)
            if m: tot[m.group(1)] = tot.get(m.group(1), 0) + float(m.group(2)); cnt[m.group(1)] = cnt.get(m.group(1), 0) + 1
    return {k: tot[k] / cnt[k] / 100.0 for k in tot}
def main():
    iters = int(sys.argv[1]) if len(sys.argv) > 1 else 10
    bal = json.load(open(BAL)) if os.path.exists(BAL) else {}
    for it in range(iters):
        json.dump(bal, open(BAL, "w"), indent=1, sort_keys=True); build()
        wr = measure(); spread = max(wr.values()) - min(wr.values()); sd = (sum((v - 0.5) ** 2 for v in wr.values()) / len(wr)) ** 0.5
        print("iter %d: win-rate spread %.0f%%..%.0f%%  std %.1f%%" % (it, min(wr.values()) * 100, max(wr.values()) * 100, sd * 100), flush=True)
        for cid, w in wr.items():
            e = 0.5 - w; b = bal.setdefault(cid, {"dmg": 1.0, "weight": 1.0, "lag": 1.0, "speed": 1.0})
            b["dmg"] = round(min(1.7, max(0.6, b["dmg"] * (1 + 0.45 * e))), 3)
            b["weight"] = round(min(1.3, max(0.85, b["weight"] * (1 + 0.14 * e))), 3)
            b["lag"] = round(min(1.32, max(0.72, b.get("lag", 1.0) * (1 - 0.30 * e))), 3)
            b["speed"] = round(min(1.14, max(0.9, b.get("speed", 1.0) * (1 + 0.07 * e))), 3)
    json.dump(bal, open(BAL, "w"), indent=1, sort_keys=True); build(); wr = measure()
    sd = (sum((v - 0.5) ** 2 for v in wr.values()) / len(wr)) ** 0.5
    print("final: spread %.0f%%..%.0f%%  std %.1f%%" % (min(wr.values()) * 100, max(wr.values()) * 100, sd * 100))
    for cid, v in sorted(wr.items(), key=lambda kv: -kv[1])[:5] + sorted(wr.items(), key=lambda kv: -kv[1])[-5:]: print("  %-10s %.0f%%" % (cid, v * 100))
main()
