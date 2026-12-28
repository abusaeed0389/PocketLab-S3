// PocketLab S3 premium case (mm). [MEASURE] = placeholder, NOT print-ready.
// Layout inspired by ravindrajob/impression_3d #61 (CC BY-SA 4.0); geometry written new.
part="assembly"; gap=0;
$fn=40;
W=112; H=66; D=27; seam=13; wall=2; fit=0.3; cr=9;
// ESP32-S3-DevKitC-1
pcb_l=62.74; pcb_w=25.4; pcb_t=1.6; header_clear=9;           // [MEASURE]
usb_cy=6; plug_w=10.6; plug_h=8.5; usb_z=1.4;                 // [MEASURE] dual Micro-B
usb_w=2*usb_cy+plug_w+0.6; usb_h=plug_h+0.5;
disp_w=39.22; disp_h=27.78; disp_t=3.2; win_w=24.4; win_h=24.4;       // [MEASURE]
disp=[-23,0];
sw_h=5;                                                       // [MEASURE]
dpad=[27,-5]; pitch=11; backpos=[39,15]; bb=[10.8,-20,35.2,42];   // button board x,y,w,h
led=[4,23]; buzz=[4,-7]; buzz_d=12;                           // [MEASURE]
back_t=2; face_in=D-2;
pcb_x0=-W/2+wall+0.4; pcb_z=back_t+header_clear; pcb_top=pcb_z+pcb_t;
sw_top=face_in-1.4; bb_z=sw_top-sw_h-1.6;

module four(x,y){for(a=[-1,1],b=[-1,1]) translate([a*x,b*y,0]) children();}
module bosses() four(W/2-5.5,H/2-5.5) children();
module rrect(w,h,r,t) hull() four(w/2-r,h/2-r) cylinder(r=r,h=t);
module body() hull(){           // softened edges front and back
  for(l=[[0,2.4],[0.7,1],[2.4,0],[D-2.4,0],[D-0.7,1],[D-0.1,2.4]])
    translate([0,0,l[0]]) rrect(W-2*l[1],H-2*l[1],cr-l[1],0.1);
}
module slab(a,b) translate([-W,-H,a]) cube([2*W,2*H,b-a]);
module ports(){
  translate([-W/2-2,-usb_w/2,pcb_top+usb_z-usb_h/2]) cube([8,usb_w,usb_h]);
  translate([W/2-6,9,19]) rotate([0,90,0]) cylinder(d=5.2,h=9);   // IR LED [MEASURE]
  translate([W/2-6,-12.5,15]) cube([9,7,8]);                      // IR RX  [MEASURE]
}
module front_shell() difference(){
  union(){
    difference(){
      intersection(){body(); slab(seam,D);}
      translate([0,0,seam-1]) rrect(W-2*wall,H-2*wall,cr-wall,face_in-seam+1);
    }
    bosses() translate([0,0,seam]) cylinder(d=6,h=face_in-seam+0.5);
    translate([disp[0],disp[1],face_in-disp_t]) difference(){
      translate([-disp_w/2-1.5,-disp_h/2-1.5,0]) cube([disp_w+3,disp_h+3,disp_t+0.5]);
      translate([-disp_w/2-fit,-disp_h/2-fit,-1]) cube([disp_w+2*fit,disp_h+2*fit,disp_t+3]);
      translate([-disp_w/2-4,-8,-1]) cube([7,16,disp_t+1]);
    }
    at(buzz,face_in-3) ring(12.4,13.6,3.5);                  // buzzer seat
    at(led,face_in-3) ring(5.2,7,3.5);                       // RGB LED collar
    at(backpos,face_in-1.3) ring(8.6,10.4,1.8);              // Back key guide
    translate([W/2-wall-3,9,19]) rotate([0,90,0]) ring(5.2,7,3.5);  // IR LED collar
    translate([W/2-wall-3,-13.7,13.8]) cube([3.5,9.4,1.2]);  // IR receiver ledge
    for(x=[bb[0]+2,bb[0]+bb[2]-2],y=[bb[1]+2,bb[1]+bb[3]-2]) translate([x,y,bb_z+1.6])
      difference(){cylinder(d=3.6,h=face_in-bb_z-1.1); translate([0,0,-1]) cylinder(d=1.6,h=5);}
  }
  ports();
  bosses(){ translate([0,0,seam-1]) cylinder(d=2.4,h=D); translate([0,0,D-1.3]) cylinder(d1=2.4,d2=4.4,h=1.31); }
  translate([disp[0],disp[1],0]){
    translate([-win_w/2,-win_h/2,face_in-1]) cube([win_w,win_h,6]);
    translate([0,0,D-0.8]) rrect(32,32,3,2);                  // bezel recess
  }
  translate([dpad[0],dpad[1],face_in-1]){
    cylinder(d=9,h=5);
    for(a=[0:90:270]) rotate(a) translate([pitch-4.25,-4.25,0]) cube([8.5,8.5,5]);
  }
  translate([backpos[0],backpos[1],face_in-1]) cylinder(d=7,h=5);
  translate([led[0],led[1],face_in-1]) cylinder(d=5.2,h=5);
  for(i=[0:3]) translate([buzz[0]-4.2+i*2.3,buzz[1]-6,face_in-1]) cube([1.2,12,5]);
  translate([-22,-24,D-0.5]) linear_extrude(1) text("PocketLab S3",size=4.2,halign="center",font="DejaVu Sans:style=Bold");
}
module ring(i,o,h) difference(){cylinder(d=o,h=h); translate([0,0,-1]) cylinder(d=i,h=h+2);}
module mounts(){
  for(x=[pcb_x0+4,pcb_x0+pcb_l-3],y=[-6,6]) translate([x,y,back_t-0.5]) cylinder(d=4,h=header_clear+0.5);
  for(x=[pcb_x0+1,pcb_x0+pcb_l-6],y=[-pcb_w/2-fit-1.2,pcb_w/2+fit]) translate([x,y,back_t-0.5]) cube([5,1.2,header_clear+pcb_t+2]);
  translate([pcb_x0+pcb_l+fit,-4,back_t-0.5]) cube([1.2,8,header_clear+pcb_t+0.5]);
}
module rear_shell() difference(){
  union(){
    difference(){
      intersection(){body(); slab(-1,seam);}
      translate([0,0,back_t]) rrect(W-2*wall,H-2*wall,cr-wall,seam);
    }
    difference(){       // seam alignment lip
      union(){
        translate([0,0,seam-3]) rrect(W-2*wall+0.1,H-2*wall+0.1,cr-wall,3);
        translate([0,0,seam-0.01]) rrect(W-2*wall-2*fit,H-2*wall-2*fit,cr-wall-fit,2);
      }
      translate([0,0,seam-4]) rrect(W-2*wall-2.8,H-2*wall-2.8,cr-wall-1.4,8);
      bosses() cylinder(d=6.6,h=D);
      translate([pcb_x0-0.3,-pcb_w/2-0.3,pcb_z-0.3]) cube([20,pcb_w+0.6,9]);
      translate([W/2-6,-14,13.5]) cube([6,10,4]);   // clear IR ledge
    }
    bosses() translate([0,0,back_t-0.5]) cylinder(d=6,h=seam-back_t+0.5);
    mounts();
  }
  ports();
  bosses() translate([0,0,5]) cylinder(d=1.7,h=seam);
  for(i=[-4:4]) translate([i*5+22,-16,-1]) cube([2,32,1.6]);   // grip grooves
}
module arrow() linear_extrude(1) polygon([[1.8,0],[-1,1.8],[-1,-1.8]]);
module key(a) difference(){
  union(){ translate([-5,-5,0]) cube([10,10,1.2]); translate([-4,-4,1]) cube([8,8,2.8]); }
  rotate(a) translate([0,0,3.3]) arrow();
}
module okkey(d=8.5){ cylinder(d=d+1.5,h=1.2); translate([0,0,1]) cylinder(d=d,h=3.2); }
module navigation_pad(){ for(a=[0:90:270]) translate([pitch*cos(a),pitch*sin(a),0]) key(a); }
module bezel() difference(){ rrect(31.6,31.6,2.8,0.8); translate([-12.5,-12.5,-1]) cube([25,25,3]); }
module buttons_plate(){ for(i=[0:3]) translate([i*13,0,0]) key(i*90); translate([52,0,0]) okkey(); translate([65,0,0]) okkey(6.5); }

module g_pcb(){ translate([pcb_x0,-pcb_w/2,pcb_z]) cube([pcb_l,pcb_w,pcb_t]);
  translate([pcb_x0+pcb_l-19,-9,pcb_top]) cube([25.5,18,3.1]); }
module g_display() translate([disp[0]-disp_w/2,disp[1]-disp_h/2,face_in-disp_t]) cube([disp_w,disp_h,disp_t-0.1]);
module g_buttons(){ translate([bb[0],bb[1],bb_z]) cube([bb[2],bb[3],1.6]);
  for(p=[dpad,dpad+[pitch,0],dpad-[pitch,0],dpad+[0,pitch],dpad-[0,pitch],backpos]) translate([p[0]-3,p[1]-3,bb_z+1.6]) cube([6,6,sw_h-0.05]); }
module g_buzzer() translate([buzz[0],buzz[1],face_in-8]) cylinder(d=buzz_d,h=8);
module g_usb() for(y=[-usb_cy,usb_cy]) translate([pcb_x0,y-3.75,pcb_top]) cube([5.6,7.5,2.8]);
module g_headers() for(y=[-11.43,11.43]) translate([pcb_x0+4.7,y-1.27,pcb_z-8.5]) cube([53.34,2.54,8.5]);
module g_leds(){ at(led,face_in-8.6) cylinder(d=5,h=8.6+2);
  translate([47,9,19]) rotate([0,90,0]) cylinder(d=5,h=8.6); translate([48,-12.2,15]) cube([5,6.4,7.4]); }
module g_screws() bosses(){ translate([0,0,D-20]) cylinder(d=1.7,h=19); translate([0,0,D-1.25]) cylinder(d1=2.2,d2=4,h=1.2); }

module at(p,z){ translate([p[0],p[1],z]) children(); }
if(part=="front_shell") translate([0,0,D]) rotate([180,0,0]) front_shell();
else if(part=="rear_shell") rear_shell();
else if(part=="navigation_pad") navigation_pad();
else if(part=="individual_buttons") buttons_plate();
else if(part=="display_bezel") bezel();
else if(part=="internal_mounts") mounts();
else if(part=="a_front") front_shell();
else if(part=="a_rear") rear_shell();
else if(part=="a_nav") at(dpad,sw_top) navigation_pad();
else if(part=="a_ok") at(dpad,sw_top) okkey();
else if(part=="a_back") at(backpos,sw_top) okkey(6.5);
else if(part=="a_bezel") at(disp,D-0.8) bezel();
else if(part=="g_pcb") g_pcb();
else if(part=="g_display") g_display();
else if(part=="g_buttons") g_buttons();
else if(part=="g_buzzer") g_buzzer();
else if(part=="g_usb") g_usb();
else if(part=="g_headers") g_headers();
else if(part=="g_leds") g_leds();
else if(part=="g_screws") g_screws();
else { // assembly / exploded
  color("#33363b") translate([0,0,-gap]) rear_shell();
  color("teal"){ g_pcb(); g_usb(); g_headers(); }
  translate([0,0,gap]) g_leds();
  translate([0,0,gap]){ g_display(); g_buttons(); g_buzzer(); }
  translate([0,0,2*gap]){ color("#222") at(dpad,sw_top) navigation_pad(); color("orange") at(dpad,sw_top) okkey(); at(backpos,sw_top) okkey(6.5); }
  color("#44484f") translate([0,0,3*gap]) front_shell();
  color("#111") at(disp,D-0.8+4*gap) bezel();
  color("goldenrod") translate([0,0,5*gap]) g_screws();
}
