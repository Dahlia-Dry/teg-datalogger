"""Plot ina226_calibration.csv (true current vs. INA226 shunt voltage)
with a least-squares fit. The slope is the board's effective shunt
resistance - put it into INA226_SHUNT_OHMS in lib/common/config.h.

Usage: python3 data/plot_ina226_calibration.py  (needs numpy + matplotlib)
Saves ina226_calibration.png next to the CSV.
"""
import csv
from pathlib import Path

import matplotlib.pyplot as plt
import numpy as np

HERE = Path(__file__).parent
CSV_PATH = HERE / "ina226_calibration.csv"
NOMINAL_SHUNT_OHMS = 0.5  # R15

current_mA, shunt_mV = [], []
with open(CSV_PATH, newline="") as f:
    rows = csv.reader(f)
    next(rows)  # header
    for row in rows:
        if len(row) >= 2 and row[0].strip():
            current_mA.append(float(row[0]))
            shunt_mV.append(float(row[1].strip().rstrip(";")))
current_mA = np.array(current_mA)
shunt_mV = np.array(shunt_mV)

slope, intercept = np.polyfit(current_mA, shunt_mV, 1)  # mV/mA == ohm
fit_x = np.linspace(0, current_mA.max(), 100)

fig, ax = plt.subplots(figsize=(7, 5))
ax.plot(current_mA, shunt_mV, "o", label="measured")
ax.plot(fit_x, slope * fit_x + intercept, "-",
        label=f"fit: {slope:.5f} mV/mA {intercept:+.3f} mV")
ax.plot(fit_x, NOMINAL_SHUNT_OHMS * fit_x, "--", color="gray",
        label=f"nominal {NOMINAL_SHUNT_OHMS} ohm")
ax.set_xlabel("True current (mA)")
ax.set_ylabel("INA226 shunt voltage (mV)")
ax.set_title("INA226 calibration")
ax.text(0.04, 0.80, f"slope = effective shunt = {slope:.5f} ohm\n"
        f"({(slope / NOMINAL_SHUNT_OHMS - 1) * 100:+.2f}% vs nominal)",
        transform=ax.transAxes, fontsize=11,
        bbox=dict(boxstyle="round", facecolor="white", alpha=0.8))
ax.grid(True, alpha=0.3)
ax.legend(loc="lower right")
fig.tight_layout()

out = CSV_PATH.with_suffix(".png")
fig.savefig(out, dpi=150)
print(f"Effective shunt: {slope:.5f} ohm (intercept {intercept:+.4f} mV)")
print(f"Saved {out}")
plt.show()
