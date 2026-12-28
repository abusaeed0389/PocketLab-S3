#!/usr/bin/env python3
"""Builds tools/meshes.json (simulator 3D) from prototype/case_viewer.html."""
import json,base64,array,math,pathlib
R=pathlib.Path(__file__).resolve().parent.parent
s=(R/'prototype/case_viewer.html').read_text()
P,_=json.JSONDecoder().raw_decode(s,s.index('const P=')+8)
keys=['front_case','back_cover','arrows','okkey','backkey','bezel','esp32','display','switches','buzzer','screws','usb','headers','irparts']
mesh,colors,layers={},{},{}
for k,p in zip(keys,P):
    a=array.array('f',base64.b64decode(p['d']))
    mesh[k]=[round(a[i+j],2) for i in range(0,len(a),6) for j in range(3)]
    colors[k]=[round(c,3) for c in p['c']]
    layers[k]=round(p['l']*(.7 if p['l']<6 else .85),2)
# PocketLab colours: white front, charcoal rear and keys, orange accents
colors.update(front_case=[.93,.93,.94],back_cover=[.2,.21,.24],bezel=[1,.62,.26],okkey=[1,.55,.12])
# status LED lens (dynamic colour)
led=[]
for i in range(16):
    a,b=2*math.pi*i/16,2*math.pi*(i+1)/16
    led+=[4,23,14.05, 4+1.7*math.cos(a),23+1.7*math.sin(a),14.05, 4+1.7*math.cos(b),23+1.7*math.sin(b),14.05]
mesh['led']=[round(v,2) for v in led]; colors['led']=[.3,.3,.32]; layers['led']=2.1
meta=dict(D=14,screen_z=11.95,screen_layer=layers['display'],screen=[-23,0],screen_half=11.7,dpad_pos=[27,-5],dpad_pitch=11,back_pos=[39,15],key_z=14.8,key_layer=layers['okkey'],colors=colors,layers=layers)
(R/'tools/meshes.json').write_text(json.dumps({'mesh':mesh,'meta':meta},separators=(',',':')))

