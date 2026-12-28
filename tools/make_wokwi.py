#!/usr/bin/env python3
"""Writes simulation/diagram.json and the flat copy used by wokwi.com."""
import json, pathlib, shutil
root = pathlib.Path(__file__).resolve().parent.parent
parts, con = [], []
def part(type, id, x, y, **attrs): parts.append({"type": type, "id": id, "left": x, "top": y, "attrs": attrs})
def wire(a, b, color="green"): con.append([a, b, color, []])
def gnd(a): wire(a, "esp:GND.1", "black")
def v33(a): wire(a, "esp:3V3.1", "red")
part("board-esp32-s3-devkitc-1", "esp", 0, 0)
part("wokwi-ili9341", "lcd", 180, -220)
v33("lcd:VCC"); gnd("lcd:GND")
for pin, gpio in [("CS",10),("RST",8),("D/C",9),("MOSI",11),("SCK",12),("LED",7)]: wire(f"lcd:{pin}", f"esp:{gpio}", "blue")
for i, (n, gpio, key, x, y) in enumerate([("up",4,"ArrowUp",520,-120),("down",5,"ArrowDown",520,0),("left",6,"ArrowLeft",440,-60),("right",15,"ArrowRight",600,-60),("ok",16,"Enter",520,-60),("back",48,"Escape",680,-120)]):
    part("wokwi-pushbutton", "btn_"+n, x, y, color="green" if n == "ok" else "gray", key=key, label=n.upper())
    wire(f"btn_{n}:1.l", f"esp:{gpio}"); gnd(f"btn_{n}:2.l")
part("wokwi-buzzer", "bz", 440, 100); wire("bz:2", "esp:17", "orange"); gnd("bz:1")
part("wokwi-rgb-led", "rgb", 540, 110, common="cathode"); gnd("rgb:COM")
for c, gpio in [("R",39),("G",40),("B",41)]:
    part("wokwi-resistor", "r_"+c, 540, 190 + 20*"RGB".index(c), value="330")
    wire(f"rgb:{c}", f"r_{c}:2"); wire(f"r_{c}:1", f"esp:{gpio}")
def led(name, gpio, color, x, y, label):
    part("wokwi-led", name, x, y, color=color, label=label); part("wokwi-resistor", "r_"+name, x, y+60, value="330")
    wire(f"r_{name}:1", f"esp:{gpio}"); wire(f"r_{name}:2", f"{name}:A"); gnd(f"{name}:C")
led("irtx", 18, "purple", -100, -120, "IR TX")
led("lab", 42, "yellow", -180, -120, "GPIO42")
part("wokwi-ir-receiver", "irrx", -200, 20); v33("irrx:VCC"); gnd("irrx:GND"); wire("irrx:DAT", "esp:21", "purple")
part("wokwi-ir-remote", "remote", -380, -60)
part("wokwi-potentiometer", "pot", -200, 160); v33("pot:VCC"); gnd("pot:GND"); wire("pot:SIG", "esp:2", "yellow")
part("wokwi-slide-switch", "sw", -100, 200); v33("sw:1"); wire("sw:2", "esp:47", "yellow"); gnd("sw:3")
part("wokwi-mpu6050", "imu", 180, 200); v33("imu:VCC"); gnd("imu:GND"); wire("imu:SDA", "esp:13", "cyan"); wire("imu:SCL", "esp:14", "white")
part("board-ssd1306", "oled", 300, 200); v33("oled:VCC"); gnd("oled:GND"); wire("oled:SDA", "esp:13", "cyan"); wire("oled:SCL", "esp:14", "white")
wire("esp:TX", "$serialMonitor:RX", ""); wire("esp:RX", "$serialMonitor:TX", "")
d = json.dumps({"version": 1, "author": "PocketLab S3", "editor": "wokwi", "parts": parts, "connections": con, "dependencies": {}}, indent=2)
sim = root/"simulation"; web = sim/"wokwi-web"; web.mkdir(parents=True, exist_ok=True)
(sim/"diagram.json").write_text(d); (web/"diagram.json").write_text(d)
for f in list((root/"firmware/src").glob("*.cpp")) + list((root/"firmware/include").glob("*.h")): shutil.copy(f, web/f.name)
(web/"sketch.ino").write_text("// PocketLab S3: setup() and loop() are in main.cpp\n")
(web/"libraries.txt").write_text("Adafruit GFX Library\nAdafruit ILI9341\nIRremote\n")
print(len(parts), "parts,", len(con), "wires")
