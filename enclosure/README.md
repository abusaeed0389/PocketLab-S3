# Enclosure

`pocketlab_case.scad` is the editable source. **The included STLs use placeholder sizes. Measure your parts and re-export before printing.**

## View
Install OpenSCAD (openscad.org), open the file, set `part` at the top to `assembly` or `exploded`, press F5.

## Export with OpenSCAD (recommended)
Set `part`, press F6, then F7. Or from a terminal:

    openscad -o front_case.stl   -D 'part="front_case"'   pocketlab_case.scad
    openscad -o back_cover.stl   -D 'part="back_cover"'   pocketlab_case.scad
    openscad -o button_parts.stl -D 'part="button_parts"' pocketlab_case.scad

## How the included STLs were made
`tools/export_stl.py` (needs numpy + scipy) reads this .scad file and builds the meshes, because OpenSCAD was
not installed. All three are watertight; `tools/check_fit.py` finds no overlap above 1 mm3 between the case
and the placeholder parts. The .scad has **not** been opened in real OpenSCAD yet.

## Measure these (marked [MEASURE] in the file)
| Parameter | What to measure |
|---|---|
| disp_mod_w/h/t, win_w/h, win_dx/dy | display module PCB, thickness, visible area and its offset |
| usb_w, usb_h, usb_z | your board's USB connectors (official = 2x Micro-USB, clones often USB-C) |
| pcb_t, header_clear, module_overhang, header_rows | your DevKit; pcb_l/pcb_w too if it is a clone |
| sw_h, btn_board | tact switch height and perfboard |
| led_d, ir_tx_d, ir_rx_w/h, buzz_d | LED, IR parts, buzzer |

## Printing
PLA or PETG, 0.2 mm layers, 3 walls. front_case prints face down (already oriented), back_cover flat,
button caps flange down. The USB and IR openings need only short bridges.

## Limits
No battery bay, power switch or charger mount: their sizes depend on parts not yet chosen.
The PCB rests on posts; add a little foam tape inside so it cannot lift. LEDs, IR parts and buzzer are glued.
