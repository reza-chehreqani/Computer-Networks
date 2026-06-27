import matplotlib
matplotlib.use("Agg")

import subprocess
import numpy as np
import matplotlib.pyplot as plt
from collections import defaultdict

# ===================== PARAMETERS =====================
RUNS = 10
TIME_BIN = 1.0   # seconds

protocols = {
    "Tahoe":   ("tahoeCode.tcl",   "tahoeTrace.tr"),
    "Vegas":   ("vegasCode.tcl",   "vegasTrace.tr"),
    "NewReno": ("newrenoCode.tcl", "newrenoTrace.tr")
}

# ===================== NS2 RUN =====================
def run_ns2(script):
    subprocess.run(["ns", script],
                   stdout=subprocess.DEVNULL,
                   stderr=subprocess.DEVNULL)

# ===================== TRACE PARSER =====================
def parse_trace(filename):
    throughput = defaultdict(lambda: defaultdict(float))
    loss = defaultdict(lambda: defaultdict(int))
    rtt = defaultdict(lambda: defaultdict(list))

    with open(filename) as f:
        for line in f:
            parts = line.split()
            if len(parts) < 2:
                continue

            # ---------- RTT (from TCP variable trace) ----------
            if "rtt_" in line:
                time = float(parts[0])
                fid = int(parts[1]) + 1   # flow id = 1 or 2
                tbin = int(time // TIME_BIN)
                rtt_val = float(parts[-1])
                if rtt_val > 0:
                    rtt[fid][tbin].append(rtt_val)
                continue

            # ---------- Packet-level trace ----------
            event = parts[0]
            if event not in ["r", "d"]:
                continue

            time = float(parts[1])
            size = int(parts[5])
            fid = int(parts[7])
            tbin = int(time // TIME_BIN)

            # Throughput (received packets)
            if event == "r":
                throughput[fid][tbin] += size * 8  # bits

            # Packet loss
            elif event == "d":
                loss[fid][tbin] += 1

    return throughput, loss, rtt

# ===================== AVERAGING =====================
def average_metric(runs):
    avg = defaultdict(dict)
    for fid in runs[0]:
        times = set()
        for r in runs:
            times |= set(r[fid].keys())
        for t in sorted(times):
            values = [r[fid].get(t, 0) for r in runs]
            avg[fid][t] = np.mean(values)
    return avg

def average_rtt(runs):
    avg = defaultdict(dict)
    for fid in runs[0]:
        times = set()
        for r in runs:
            times |= set(r[fid].keys())
        for t in sorted(times):
            vals = []
            for r in runs:
                vals.extend(r[fid].get(t, []))
            if vals:
                avg[fid][t] = np.mean(vals)
    return avg

# ===================== MAIN LOOP =====================
final_throughput = {}
final_loss = {}
final_rtt = {}

for proto in protocols:
    tcl, trace = protocols[proto]

    thr_runs = []
    loss_runs = []
    rtt_runs = []

    print("Running {} simulations...".format(proto))

    for _ in range(RUNS):
        run_ns2(tcl)
        thr, los, rtt = parse_trace(trace)
        thr_runs.append(thr)
        loss_runs.append(los)
        rtt_runs.append(rtt)

    final_throughput[proto] = average_metric(thr_runs)
    final_loss[proto] = average_metric(loss_runs)
    final_rtt[proto] = average_rtt(rtt_runs)

# ===================== PLOTTING =====================
def plot_metric(data, ylabel, title):
    plt.figure(figsize=(10, 6))
    for proto in data:
        for fid in sorted(data[proto]):
            times = sorted(data[proto][fid].keys())
            values = [data[proto][fid][t] for t in times]
            plt.plot(times, values, label="{} - Flow {}".format(proto, fid))
    plt.xlabel("Time (s)")
    plt.ylabel(ylabel)
    plt.title(title)
    plt.legend()
    plt.grid(True)
    plt.tight_layout()
    plt.savefig("{}.pdf".format(title.split()[1]), bbox_inches="tight")
    plt.close()
    # plt.show()

# Throughput (bit/s)
plot_metric(final_throughput,
            "Throughput (bit/s)",
            "Average Throughput vs Time (10 runs)")

# RTT (s)
plot_metric(final_rtt,
            "RTT (s)",
            "Average RTT vs Time (10 runs)")

# Packet Loss
plot_metric(final_loss,
            "Packet Loss (packets)",
            "Average Packet Loss vs Time (10 runs)")

