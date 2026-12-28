#!/usr/bin/env python3
"""Interference check: volume shared between parts (uses current .scad values)."""
import pathlib, itertools
from export_stl import *
root = pathlib.Path(__file__).resolve().parent.parent
sc = Scad(root/"enclosure/pocketlab_case.scad", {})
names = ["front_case","back_cover","ghost_pcb","ghost_module","ghost_usb","ghost_headers","ghost_display","ghost_btnboard",
         "ghost_switches","ghost_caps","ghost_led","ghost_irtx","ghost_irrx","ghost_buzzer"]
parts = {n: sc.module(n) for n in names}
def vol(ps):
    if not ps: return 0.0
    return sum(float(p.v[0] @ np.cross(p.v[i], p.v[i+1])) for p in ps for i in range(1, len(p.v)-1)) / 6
bad = 0
for a, b in itertools.combinations(names, 2):
    if apart(parts[a], parts[b]): continue
    shared = vol(parts[a]) - vol(subtract(parts[a], parts[b]))
    if shared > 1.0:
        bad += 1; print(f"  overlap {a} / {b}: {shared:.1f} mm3")
print(f"{bad} overlapping pairs above 1 mm3")
