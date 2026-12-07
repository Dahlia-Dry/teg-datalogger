"""Plot a datalogger recording (log_NNNN.csv from the SD card) against
elapsed time: temperatures, bus voltage, current and power.

Usage: python3 data/plot_log.py [log_0010.csv ...]  (needs numpy + matplotlib)
With no arguments, plots the newest log_*.csv in this folder. Saves a
.png next to each CSV.

The firmware has no RTC, so time is elapsed since the start of the
recording (from the millis column).
"""
import sys
from pathlib import Path

import matplotlib.pyplot as plt
import numpy as np

HERE = Path(__file__).parent


def plot_log(csv_path):
    # "nan" fields (unplugged sensor etc.) load as NaN and leave gaps in the lines
    d = np.genfromtxt(csv_path, delimiter=",", names=True)
    t_s = (d["millis"] - d["millis"][0]) / 1000.0
    if t_s[-1] > 2 * 3600:
        t, t_unit = t_s / 3600, "h"
    elif t_s[-1] > 2 * 60:
        t, t_unit = t_s / 60, "min"
    else:
        t, t_unit = t_s, "s"

    fig, (ax_t, ax_v, ax_i, ax_p) = plt.subplots(
        4, 1, sharex=True, figsize=(10, 9), gridspec_kw={"height_ratios": [2, 1, 1, 1]})

    ax_t.plot(t, d["t1_C"], label="T1")
    ax_t.plot(t, d["t2_C"]-50, label="T2")
    ax_t.set_ylabel("Temperature (°C)")
    ax_t.legend(loc="best")

    ax_v.plot(t, d["bus_V"], color="tab:green")
    ax_v.set_ylabel("Bus (V)")

    ax_i.plot(t, d["current_mA"], color="tab:red")
    ax_i.set_ylabel("Current (mA)")

    ax_p.plot(t, d["power_mW"], color="tab:purple")
    ax_p.set_ylabel("Power (mW)")
    ax_p.set_xlabel(f"Elapsed time ({t_unit})")

    for ax in (ax_t, ax_v, ax_i, ax_p):
        ax.grid(True, alpha=0.3)

    duration_min = t_s[-1] / 60
    interval_s = np.median(np.diff(t_s)) if len(t_s) > 1 else 0
    # trapezoidal integral, written out (np.trapz is gone in numpy 2,
    # np.trapezoid doesn't exist in numpy 1)
    p = np.nan_to_num(d["power_mW"])
    energy_mWh = np.sum((p[1:] + p[:-1]) / 2 * np.diff(t_s)) / 3600
    fig.suptitle(
        f"{csv_path.name}: {len(t_s)} readings, {duration_min:.1f} min, "
        f"{interval_s:.1f} s interval\n"
        f"mean T1 {np.nanmean(d['t1_C']):.2f} °C, T2 {np.nanmean(d['t2_C']):.2f} °C | "
        f"mean power {np.nanmean(d['power_mW']):.2f} mW | energy {energy_mWh:.3f} mWh")
    fig.tight_layout()

    out = csv_path.with_suffix(".png")
    fig.savefig(out, dpi=150)
    print(f"Saved {out}")


if __name__ == "__main__":
    paths = [Path(p) for p in sys.argv[1:]]
    if not paths:
        logs = sorted(HERE.glob("log_*.csv"))
        if not logs:
            sys.exit(f"No log_*.csv files in {HERE}")
        paths = [logs[-1]]
    for p in paths:
        plot_log(p)
    plt.show()
