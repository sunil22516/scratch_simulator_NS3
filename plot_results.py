#!/usr/bin/env python3
"""
plot_results.py — Plot throughput and completion time from NS-3 simulation output.
Run after each simulation part to generate figures.

Usage:
    python3 plot_results.py --part b
    python3 plot_results.py --part c
    python3 plot_results.py --part d
    python3 plot_results.py --part e
    python3 plot_results.py --part all
"""

import argparse
import os
import csv
import matplotlib
matplotlib.use('Agg')
import matplotlib.pyplot as plt
import matplotlib.gridspec as gridspec
import numpy as np

plt.rcParams.update({
    'font.size': 12, 'axes.titlesize': 13, 'axes.labelsize': 12,
    'figure.dpi': 150, 'axes.grid': True, 'grid.alpha': 0.3,
})
COLORS = ['#2196F3', '#F44336', '#4CAF50', '#FF9800', '#9C27B0']

# ─── Helpers ──────────────────────────────────────────────────────────────────

def read_csv(fname, cols):
    """Read a CSV file; return dict col→list."""
    data = {c: [] for c in cols}
    if not os.path.exists(fname):
        print(f"  [!] File not found: {fname}")
        return data
    with open(fname) as f:
        reader = csv.DictReader(f)
        for row in reader:
            for c in cols:
                if c in row:
                    data[c].append(float(row[c]))
    return data


def bar_chart(ax, labels, values, title, ylabel, colors=COLORS, annotate=True):
    bars = ax.bar(labels, values, color=colors[:len(labels)], edgecolor='black', linewidth=0.6)
    ax.set_title(title)
    ax.set_ylabel(ylabel)
    ax.set_xlabel("Client")
    if annotate:
        for bar, v in zip(bars, values):
            ax.text(bar.get_x() + bar.get_width()/2, bar.get_height() + max(values)*0.01,
                    f'{v:.2f}', ha='center', va='bottom', fontsize=10)


# ─── Part b ───────────────────────────────────────────────────────────────────

def plot_part_b():
    tp = read_csv("throughput_b.csv", ["client","throughput_mbps"])
    ct = read_csv("completion_b.csv", ["client","completion_time_s"])
    if not tp["client"]: return

    labels = [f"STA {int(c)}" for c in tp["client"]]
    fig, axes = plt.subplots(1, 2, figsize=(12, 5))
    fig.suptitle("Q1(b) — TCP Upload: N Clients (No Background Traffic)", fontsize=14, fontweight='bold')

    bar_chart(axes[0], labels, tp["throughput_mbps"], "Per-Client Upload Throughput", "Throughput (Mbps)")
    bar_chart(axes[1], labels, ct["completion_time_s"], "Per-Client Completion Time", "Time (s)")

    plt.tight_layout()
    plt.savefig("plot_part_b.png", bbox_inches='tight')
    print("Saved: plot_part_b.png")
    plt.close()


# ─── Part c (compare with b) ──────────────────────────────────────────────────

def plot_part_c():
    tpB = read_csv("throughput_b.csv", ["client","throughput_mbps"])
    tpC = read_csv("throughput_c.csv", ["client","throughput_mbps"])
    ctB = read_csv("completion_b.csv", ["client","completion_time_s"])
    ctC = read_csv("completion_c.csv", ["client","completion_time_s"])

    if not tpC["client"]: return
    n = len(tpC["client"])
    labels = [f"STA {int(c)}" for c in tpC["client"]]
    x = np.arange(n)
    w = 0.35

    fig, axes = plt.subplots(1, 2, figsize=(13, 5))
    fig.suptitle("Q1(c) vs Q1(b) — Impact of 500 Kbps UDP Background Traffic", fontsize=13, fontweight='bold')

    # Throughput comparison
    ax = axes[0]
    if tpB["throughput_mbps"]:
        ax.bar(x - w/2, tpB["throughput_mbps"], w, label="No BG (b)", color='#2196F3', edgecolor='black')
    ax.bar(x + w/2, tpC["throughput_mbps"], w, label="+UDP BG (c)", color='#F44336', edgecolor='black')
    ax.set_xticks(x); ax.set_xticklabels(labels)
    ax.set_title("Upload Throughput: b vs c"); ax.set_ylabel("Throughput (Mbps)")
    ax.legend()

    # Completion time comparison
    ax = axes[1]
    if ctB["completion_time_s"]:
        ax.bar(x - w/2, ctB["completion_time_s"], w, label="No BG (b)", color='#2196F3', edgecolor='black')
    ax.bar(x + w/2, ctC["completion_time_s"], w, label="+UDP BG (c)", color='#F44336', edgecolor='black')
    ax.set_xticks(x); ax.set_xticklabels(labels)
    ax.set_title("Completion Time: b vs c"); ax.set_ylabel("Time (s)")
    ax.legend()

    plt.tight_layout()
    plt.savefig("plot_part_c.png", bbox_inches='tight')
    print("Saved: plot_part_c.png")
    plt.close()


# ─── Part d ───────────────────────────────────────────────────────────────────

def plot_part_d():
    tp = read_csv("throughput_d.csv", ["client","distance_m","throughput_mbps"])
    ct = read_csv("completion_d.csv", ["client","distance_m","completion_time_s"])
    if not tp["client"]: return

    labels = [f"STA {int(c)}\n({int(d)}m)" for c, d in zip(tp["client"], tp["distance_m"])]
    fig, axes = plt.subplots(1, 2, figsize=(12, 5))
    fig.suptitle("Q1(d) — Path Loss + Nakagami Fading + AARF + Varying Distances", fontsize=13, fontweight='bold')

    bar_chart(axes[0], labels, tp["throughput_mbps"], "Upload Throughput vs Distance", "Throughput (Mbps)")
    bar_chart(axes[1], labels, ct["completion_time_s"], "Completion Time vs Distance", "Time (s)")

    # Annotate trend
    axes[0].text(0.98, 0.95, "↓ Throughput with ↑ distance\n(AARF selects lower MCS)",
                 transform=axes[0].transAxes, ha='right', va='top',
                 fontsize=9, style='italic', color='gray')

    plt.tight_layout()
    plt.savefig("plot_part_d.png", bbox_inches='tight')
    print("Saved: plot_part_d.png")
    plt.close()


# ─── Part e ───────────────────────────────────────────────────────────────────

def plot_part_e():
    s500  = read_csv("results_e_500.csv",  ["client","distance_m","throughput_mbps","completion_time_s"])
    s1500 = read_csv("results_e_1500.csv", ["client","distance_m","throughput_mbps","completion_time_s"])

    if not s500["client"] and not s1500["client"]: return
    ref = s500 if s500["client"] else s1500
    n = len(ref["client"])
    labels = [f"STA {int(c)}\n({int(d)}m)" for c, d in zip(ref["client"], ref["distance_m"])]
    x = np.arange(n); w = 0.35

    fig, axes = plt.subplots(1, 2, figsize=(13, 5))
    fig.suptitle("Q1(e) — RTS/CTS: 500B vs 1500B Payload Size Comparison", fontsize=13, fontweight='bold')

    for ax, metric, ylabel, title in [
        (axes[0], "throughput_mbps",   "Throughput (Mbps)", "Upload Throughput"),
        (axes[1], "completion_time_s", "Time (s)",          "Completion Time"),
    ]:
        if s500[metric]:
            ax.bar(x - w/2, s500[metric],  w, label="500B payload",  color='#FF9800', edgecolor='black')
        if s1500[metric]:
            ax.bar(x + w/2, s1500[metric], w, label="1500B payload", color='#4CAF50', edgecolor='black')
        ax.set_xticks(x); ax.set_xticklabels(labels)
        ax.set_title(title); ax.set_ylabel(ylabel); ax.legend()

    axes[0].text(0.02, 0.95,
        "RTS/CTS overhead larger fraction\nfor small packets → lower goodput",
        transform=axes[0].transAxes, ha='left', va='top',
        fontsize=8, style='italic', color='gray')

    plt.tight_layout()
    plt.savefig("plot_part_e.png", bbox_inches='tight')
    print("Saved: plot_part_e.png")
    plt.close()


# ─── Main ─────────────────────────────────────────────────────────────────────

if __name__ == "__main__":
    parser = argparse.ArgumentParser(description="Plot NS-3 simulation results")
    parser.add_argument("--part", default="all",
                        choices=["b", "c", "d", "e", "all"],
                        help="Which part to plot")
    args = parser.parse_args()

    part = args.part
    if part in ("b", "all"): plot_part_b()
    if part in ("c", "all"): plot_part_c()
    if part in ("d", "all"): plot_part_d()
    if part in ("e", "all"): plot_part_e()

    print("\nDone. Use these plots in your report PDF.")
