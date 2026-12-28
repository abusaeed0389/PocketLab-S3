// PocketLab S3 - parametric enclosure (millimetres)
// Axes: X = length, Y = height, Z = depth (0 = outer back, D = front face).
// Tags:  [DATASHEET] from Espressif drawing, verify on your board
//        [MEASURE]   UNKNOWN - placeholder, measure YOUR part before printing
//        [DESIGN]    free choice

part = "assembly"; // front_case | back_cover | button_parts | assembly | exploded
$fn = 32;

// ---------- Case [DESIGN] ----------
W = 96;  H = 52;  D = 27;
wall = 2;  front_t = 2;  back_t = 2;
corner_r = 6;  edge_r = 2;  fit = 0.3;

// ---------- ESP32-S3-DevKitC-1 ----------
pcb_l = 62.74;          // [DATASHEET]
pcb_w = 25.40;          // [DATASHEET]
pcb_t = 1.6;            // [MEASURE]
module_overhang = 6.5;  // [MEASURE] antenna module past the board end
header_clear = 9;       // [MEASURE] space under board for header pins / wires
header_rows = 22.86;    // [MEASURE] distance between the two pin rows

// ---------- USB end (official board has TWO Micro-USB; many clones use USB-C) ----------
usb_w = 24;             // [MEASURE] one slot covering both ports
usb_h = 8;              // [MEASURE] room for the cable plug body
usb_z = 1.5;            // [MEASURE] slot centre above PCB top face

// ---------- Display: 1.3 inch 240x240 ST7789 module ----------
disp_mod_w = 39;        // [MEASURE] module PCB along X
disp_mod_h = 28;        // [MEASURE] module PCB along Y
disp_mod_t = 4;         // [MEASURE] total module thickness
win_w = 24.4;           // [MEASURE] visible window (1.3" square panel is about 23.4)
win_h = 24.4;           // [MEASURE]
win_dx = 0;             // [MEASURE] window offset from module centre
win_dy = 0;             // [MEASURE]
disp_pos = [-20, 0];    // [DESIGN]

// ---------- Navigation: 5 tact switches on a small perfboard ----------
dpad_pos = [28, -3];    // [DESIGN]
dpad_pitch = 10;        // [DESIGN]
cap_d = 7;  ok_d = 7;   // [DESIGN]
sw_h = 5;               // [MEASURE] perfboard top to switch actuator top
btn_board = 30;         // [MEASURE] square perfboard side
flange_t = 1.2;  cap_proud = 1.5;

// ---------- Front LED, side IR, back buzzer ----------
led_pos = [38, 17];     // [DESIGN]
led_d = 5.2;            // [MEASURE] 5 mm RGB LED
ir_tx_d = 5.2;          // [MEASURE] 5 mm IR LED
ir_rx_w = 7;            // [MEASURE] receiver window along Y
ir_rx_h = 8;            // [MEASURE] receiver window along Z
ir_z = 12.5;  ir_dy = 9;
buzz_pos = [31, -9];    // [DESIGN]
buzz_d = 12;            // [MEASURE]

// ---------- Screws: M2 self-tapping from the back ----------
boss_d = 6;  pilot_d = 1.7;  clear_d = 2.4;  head_d = 4.4;  head_t = 1.2;
boss_x = W/2 - 5;  boss_y = H/2 - 5;

// ---------- Derived ----------
pcb_x0 = -W/2 + wall + 0.4;
pcb_x1 = pcb_x0 + pcb_l;
pcb_z0 = back_t + header_clear;
pcb_top = pcb_z0 + pcb_t;
front_in = D - front_t;
sw_top = front_in - flange_t - 0.2;
btn_z = sw_top - sw_h - 1.6;      // underside of button perfboard

module corners(x, y) { for (p = [[-1,-1],[1,-1],[1,1],[-1,1]]) translate([p[0]*x, p[1]*y, 0]) children(); }

module rbox(w, h, t, r) { hull() corners(w/2 - r, h/2 - r) cylinder(r = r, h = t); }

// rounded box with a softened top (front) edge
module shell_outer(z0, z1) {
  hull() corners(W/2 - corner_r, H/2 - corner_r) {
    translate([0,0,z0]) cylinder(r = corner_r, h = z1 - z0 - edge_r);
    translate([0,0,z1 - edge_r]) cylinder(r1 = corner_r, r2 = corner_r - 0.3*edge_r, h = 0.7*edge_r);
    translate([0,0,z1 - 0.3*edge_r]) cylinder(r1 = corner_r - 0.3*edge_r, r2 = corner_r - edge_r, h = 0.3*edge_r);
  }
}

module front_case() {
  difference() {
    union() {
      difference() {
        shell_outer(back_t, D);
        translate([0,0,back_t - 1]) rbox(W - 2*wall, H - 2*wall, front_in - back_t + 1, corner_r - wall);
      }
      // screw bosses
      corners(boss_x, boss_y) translate([0,0,back_t]) cylinder(d = boss_d, h = front_in - back_t + 0.5);
      // display locating frame
      translate([disp_pos[0], disp_pos[1], front_in - disp_mod_t]) difference() {
        translate([-(disp_mod_w/2 + fit + 1.2), -(disp_mod_h/2 + fit + 1.2), 0])
          cube([disp_mod_w + 2*fit + 2.4, disp_mod_h + 2*fit + 2.4, disp_mod_t + 0.5]);
        translate([-(disp_mod_w/2 + fit), -(disp_mod_h/2 + fit), -1])
          cube([disp_mod_w + 2*fit, disp_mod_h + 2*fit, disp_mod_t + 3]);
        // wire exit
        translate([-(disp_mod_w/2 + 4), -8, -1]) cube([6, 16, disp_mod_t + 0.5]);
      }
      // button perfboard posts (glue or M2 self-tap)
      translate([dpad_pos[0], dpad_pos[1], btn_z + 1.6]) corners(btn_board/2 - 2, btn_board/2 - 2)
        difference() {
          cylinder(d = 3.6, h = front_in - btn_z - 1.6 + 0.5);
          translate([0,0,-1]) cylinder(d = 1.6, h = 5);
        }
    }
    // pilot holes
    corners(boss_x, boss_y) translate([0,0,back_t - 1]) cylinder(d = pilot_d, h = 11);
    // display window
    translate([disp_pos[0] + win_dx - win_w/2, disp_pos[1] + win_dy - win_h/2, front_in - 1]) cube([win_w, win_h, front_t + 2]);
    // five button holes
    for (p = [[0,0,ok_d],[1,0,cap_d],[-1,0,cap_d],[0,1,cap_d],[0,-1,cap_d]])
      translate([dpad_pos[0] + p[0]*dpad_pitch, dpad_pos[1] + p[1]*dpad_pitch, front_in - 1]) cylinder(d = p[2], h = front_t + 2);
    // status LED
    translate([led_pos[0], led_pos[1], front_in - 1]) cylinder(d = led_d, h = front_t + 2);
    // USB opening, left end
    translate([-W/2 - 1, -usb_w/2, pcb_top + usb_z - usb_h/2]) cube([wall + 2, usb_w, usb_h]);
    // IR LED and receiver, right end
    translate([W/2 - wall - 1, ir_dy, ir_z]) rotate([0,90,0]) cylinder(d = ir_tx_d, h = wall + 2);
    translate([W/2 - wall - 1, -ir_dy - ir_rx_w/2, ir_z - ir_rx_h/2]) cube([wall + 2, ir_rx_w, ir_rx_h]);
  }
}

module back_cover() {
  difference() {
    union() {
      // plate with rounded outer edge
      hull() corners(W/2 - corner_r, H/2 - corner_r) {
        cylinder(r1 = corner_r - 1, r2 = corner_r, h = 1);
        translate([0,0,1]) cylinder(r = corner_r, h = back_t - 1);
      }
      // alignment lip
      translate([0,0,back_t - 0.5]) difference() {
        rbox(W - 2*wall - 2*fit, H - 2*wall - 2*fit, 2.5, corner_r - wall - fit);
        translate([0,0,-1]) rbox(W - 2*wall - 2*fit - 2.4, H - 2*wall - 2*fit - 2.4, 5, 1);
        corners(boss_x, boss_y) translate([0,0,-1]) cylinder(d = boss_d + 2*fit, h = 5);
      }
      // board posts, between the header rows
      for (x = [pcb_x0 + 3, pcb_x1 - 3]) for (y = [-6, 6])
        translate([x, y, back_t - 0.5]) cylinder(d = 4, h = header_clear + 0.5);
      // board side guides and end stop
      for (x = [pcb_x0 + 1, pcb_x1 - 6]) for (y = [-pcb_w/2 - fit - 1.2, pcb_w/2 + fit])
        translate([x, y, back_t - 0.5]) cube([5, 1.2, header_clear + pcb_t + 1.5]);
      translate([pcb_x1 + fit, -4, back_t - 0.5]) cube([1.2, 8, header_clear + pcb_t + 0.5]);
      // buzzer ring
      translate([buzz_pos[0], buzz_pos[1], back_t - 0.5]) difference() {
        cylinder(d = buzz_d + 2*fit + 2, h = 4.5);
        translate([0,0,0.5]) cylinder(d = buzz_d + 2*fit, h = 6);
      }
    }
    // screw clearance + head recess
    corners(boss_x, boss_y) {
      translate([0,0,-1]) cylinder(d = clear_d, h = back_t + 5);
      translate([0,0,-1]) cylinder(d = head_d, h = head_t + 1);
    }
    // buzzer sound holes
    for (p = [[0,0],[3.5,0],[-3.5,0],[1.75,3],[-1.75,3],[1.75,-3],[-1.75,-3]])
      translate([buzz_pos[0] + p[0], buzz_pos[1] + p[1], -1]) cylinder(d = 2, h = back_t + 2);
  }
}

module cap(d) {
  cylinder(d = d + 2, h = flange_t);
  translate([0,0,flange_t - 0.2]) cylinder(d = d - 0.5, h = front_t + cap_proud + 0.4);
}

// five caps laid out flange-down, ready to print
module button_parts() {
  cap(ok_d);
  for (x = [12, 24, 36, 48]) translate([x, 0, 0]) cap(cap_d);
}

// ---------- Reference parts (never printed) ----------
module ghost_pcb()     { translate([pcb_x0, -pcb_w/2, pcb_z0]) cube([pcb_l, pcb_w, pcb_t]); }
module ghost_module()  { translate([pcb_x1 + module_overhang - 25.5, -9, pcb_top]) cube([25.5, 18, 3.1]); }
module ghost_usb()     { for (y = [-10, 2]) translate([pcb_x0, y, pcb_top]) cube([6, 8, 3]); }
module ghost_headers() { for (y = [-header_rows/2, header_rows/2]) translate([pcb_x0 + 4.7, y - 1.25, pcb_z0 - 8.5]) cube([53.34, 2.5, 8.5]); }
module ghost_display() { translate([disp_pos[0] - disp_mod_w/2, disp_pos[1] - disp_mod_h/2, front_in - disp_mod_t]) cube([disp_mod_w, disp_mod_h, disp_mod_t - 0.1]); }
module ghost_btnboard(){ translate([dpad_pos[0] - btn_board/2, dpad_pos[1] - btn_board/2, btn_z]) cube([btn_board, btn_board, 1.6]); }
module ghost_switches(){
  for (p = [[0,0],[1,0],[-1,0],[0,1],[0,-1]]) translate([dpad_pos[0] + p[0]*dpad_pitch, dpad_pos[1] + p[1]*dpad_pitch, btn_z + 1.6]) {
    translate([-3,-3,0]) cube([6, 6, 3.5]);
    cylinder(d = 3.5, h = sw_h);
  }
}
module ghost_caps() {
  translate([dpad_pos[0], dpad_pos[1], sw_top]) cap(ok_d);
  for (p = [[1,0],[-1,0],[0,1],[0,-1]]) translate([dpad_pos[0] + p[0]*dpad_pitch, dpad_pos[1] + p[1]*dpad_pitch, sw_top]) cap(cap_d);
}
module ghost_led()    { translate([led_pos[0], led_pos[1], D - 7]) cylinder(d = 5, h = 8); }
module ghost_irtx()   { translate([W/2 - 7, ir_dy, ir_z]) rotate([0,90,0]) cylinder(d = 5, h = 8); }
module ghost_irrx()   { translate([W/2 - 7, -ir_dy - 3.2, ir_z - 3.7]) cube([5, 6.4, 7.4]); }
module ghost_buzzer() { translate([buzz_pos[0], buzz_pos[1], back_t]) cylinder(d = buzz_d, h = 8); }
module ghost_screws() { corners(boss_x, boss_y) { translate([0,0,0]) cylinder(d = 4, h = head_t); cylinder(d = 2, h = 9); } }

module assembly(gap) {
  translate([0,0,-gap]) { back_cover(); ghost_screws(); ghost_buzzer(); }
  color("teal") { ghost_pcb(); ghost_module(); ghost_usb(); ghost_headers(); }
  translate([0,0,gap]) { ghost_display(); ghost_btnboard(); ghost_switches(); ghost_irtx(); ghost_irrx(); }
  translate([0,0,2*gap]) { ghost_caps(); ghost_led(); }
  translate([0,0,3*gap]) color("gray", 0.4) front_case();
}

if (part == "front_case") translate([0,0,D]) rotate([180,0,0]) front_case();   // face down on the bed
if (part == "back_cover") back_cover();
if (part == "button_parts") button_parts();
if (part == "assembly") assembly(0);
if (part == "exploded") assembly(18);
