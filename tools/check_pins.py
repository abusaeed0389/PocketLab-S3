#!/usr/bin/env python3
"""Checks config.h for GPIO conflicts / reserved pins and that diagram.json matches."""
import json, pathlib, re, sys
root = pathlib.Path(__file__).resolve().parent.parent
pins = {n: int(v) for n, v in re.findall(r"#define\s+(PIN_\w+)\s+(\d+)", (root/"firmware/include/config.h").read_text())}
reserved = {0:"boot strap",3:"strap",45:"strap",46:"strap",19:"USB",20:"USB",43:"UART TX",44:"UART RX",38:"on-board RGB (v1.1)"}
reserved.update({g: "flash/PSRAM" for g in range(26, 38)})
errors = []
for g in set(pins.values()):
    names = [n for n, v in pins.items() if v == g]
    if len(names) > 1: errors.append(f"GPIO{g} used twice: {names}")
    if g in reserved: errors.append(f"GPIO{g} ({names[0]}) is reserved: {reserved[g]}")
for n in ("PIN_LAB_ADC", "PIN_BATT_ADC"):
    if not 1 <= pins[n] <= 10: errors.append(f"{n} must be on ADC1 (GPIO1-10)")
d = json.loads((root/"simulation/diagram.json").read_text())
wired = {int(x.split(":")[1]) for c in d["connections"] for x in c[:2] if x.startswith("esp:") and x.split(":")[1].isdigit()}
need = set(pins.values()) - {pins["PIN_BATT_ADC"]}          # battery is faked in Wokwi
if need - wired: errors.append(f"not wired in diagram.json: {sorted(need - wired)}")
if wired - set(pins.values()): errors.append(f"wired but not in config.h: {sorted(wired - set(pins.values()))}")
ids = {p["id"] for p in d["parts"]}
for c in d["connections"]:
    for x in c[:2]:
        if not x.startswith("$") and x.split(":")[0] not in ids: errors.append(f"unknown part in wire: {x}")
print("\n".join(errors) if errors else f"OK: {len(pins)} pins, no conflicts, diagram.json matches config.h")
sys.exit(1 if errors else 0)
