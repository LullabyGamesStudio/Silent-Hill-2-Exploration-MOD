"""Build the location index for the installed North American 1.0 game.

Inputs: game folder, Enhanced Edition Patches.h, sh2rooms.py directory, output header.
Only place names, stage IDs and arrival points are exported.
"""
import collections
import hashlib
import json
import math
import re
import struct
import sys
from pathlib import Path

import numpy as np

root, names_file, rooms_dir, output = map(Path, sys.argv[1:])
sys.path.insert(0, str(rooms_dir.resolve()))
from sh2rooms import room_id

exe = (root / "sh2pc.exe").read_bytes()
assert hashlib.sha256(exe).hexdigest() == "f31a221779fadca4dae8fe758546ecde8b88a88fa6e80fad7dee115d2ef620e8"
u32 = lambda b, o: struct.unpack_from("<I", b, o)[0]
pe = u32(exe, 60)
nt = pe + 24 + struct.unpack_from("<H", exe, pe + 20)[0]
sections = [struct.unpack_from("<4I", exe, nt + 40*i + 8)
            for i in range(struct.unpack_from("<H", exe, pe + 6)[0])]

def offset(va):
    for vs, rva, size, ptr in sections:
        delta = va - 0x400000 - rva
        if 0 <= delta < size:
            return ptr + delta
    raise ValueError(f"Unmapped game data: {va:x}")

def packed_float(off):
    h, = struct.unpack_from("<H", exe, off)
    return (-1 if h & 0x8000 else 1) * (1 + (h & 1023)/1024) * 2**(((h >> 10) & 31)-15)

stages, arrivals, uses = {}, [], collections.defaultdict(collections.Counter)
for stage in range(1,59):
    stub = offset(u32(exe,offset(0x495048)+4*(stage-1)))
    assert exe[stub] == 0xb8
    sd = offset(u32(exe,stub+1))
    stages[stage] = u32(exe,sd+36)
    events, positions = (offset(u32(exe,sd+d)) for d in (0,4))
    for i in range(1024):
        _, cond, result, _ = struct.unpack_from("<4I",exe,events+16*i)
        if not cond and not result: break
        if result >> 28 not in (4,5): continue
        target = (result >> 5) & 127 or stage
        p = positions + ((result >> 16) & 4095)
        x, _, z = struct.unpack_from("<fHf",exe,p)
        y = packed_float(p+4)
        shape = (result >> 12) & 15
        w = packed_float(p+10) if 1 <= shape <= 5 else 0
        yaw = 0.0
        if shape == 1: x,z = x+w/2,z+250
        if shape == 2: x,z,yaw = x-w/2,z-250,math.pi
        if shape == 3: x,z,yaw = x+250,z-w/2,math.pi/2
        if shape == 4: x,z,yaw = x-250,z+w/2,-math.pi/2
        if shape == 5:
            d = packed_float(p+12)
            yaw = math.atan2(w,d)-math.pi/2
            x,z = x+w/2+250*math.sin(yaw), z+d/2+250*math.cos(yaw)
        if target != 1 and stage != 1: arrivals.append((target,x,y,z,yaw))
    else: raise ValueError("Unterminated event table")

names = {int(value,16):name for name,value in
         re.findall(r"^\s*R_(\w+)\s*=\s*0x([\dA-Fa-f]+)",names_file.read_text(),re.M)}
special = {1:"Toilettes du belvÃ©dÃ¨re",2:"BelvÃ©dÃ¨re",3:"ForÃªt et cimetiÃ¨re",4:"South Vale Est",
           5:"Camping-car",6:"Neelyâ€™s Bar",7:"Cour des appartements",8:"South Vale Ouest",
           9:"EntrÃ©e du bowling",10:"ArriÃ¨re-salle du bowling",11:"Pistes de bowling",
           12:"Heavenâ€™s Night â€” coulisses",13:"Heavenâ€™s Night â€” salle",14:"Lac Toluca",
           0x3d:"Salle de lâ€™hÃ´pital",0xa4:"HÃ´tel â€” aile est",0xbc:"Chambre de Mary",0xbd:"Salle de contrÃ´le",
           0xbf:"Chambre de Mary",0xd5:"Chambre de Maria"}
words = dict(RM="Chambre",ROOM="Salle",APT="Appartements",HSP="HÃ´pital",HTL="HÃ´tel",PS="Prison",LAB="Labyrinthe",
             MAN="Manoir",ALT="altÃ©rÃ©",HALL="Couloir",HALLWAY="Couloir",STAIRCASE="Escalier",STAIRS="Escalier",
             E="est",W="ouest",N="nord",S="sud",BF="sous-sol",RF="toit",TOP="haut",BOTTOM="bas",
             LOBBY="Hall",ELEVATOR="Ascenseur",BASEMENT="Sous-sol",ROOF="Toit",KITCHEN="Cuisine",
             RECEPTION="RÃ©ception",EMPLOYEE="Personnel",READING="Lecture",DAY="DÃ©tente",STORE="RÃ©serve",
             GARDEN="Jardin",MAIN="principal",BOSS="Boss",FINAL="final",BATHROOM="Toilettes")
words.update({"1F":"RDC","2F":"1er Ã©tage","3F":"2e Ã©tage","SW":"sud-ouest","SE":"sud-est",
              "LOCKER":"Vestiaire","WOMENS":"femmes","MENS":"hommes","DOC":"mÃ©decin","DR":"mÃ©decins",
              "EXAMINING":"Examen","LOUNGE":"Salon","BASEMENT":"sous-sol","HALLWAY":"Couloir",
              "EMPLOYEE":"du personnel","BOILER":"ChaudiÃ¨re","CLOAK":"Vestiaire","VISITATION":"Parloir",
              "STOREROOM":"RÃ©serve","CELLS":"Cellules","SHOWER":"Douche","SHOWERS":"Douches",
              "YARD":"Cour","GUARD":"Garde","ARMORY":"Armurerie","ATTIC":"Grenier","TUNNEL":"Tunnel",
              "FIRE":"Incendie","BOWL":"Bowling","GRAND":"Grand","BEDROOM":"Chambre",
              "PANTRY":"Garde-manger","STUDY":"Bureau","RESTROOMS":"Toilettes","STAIR":"Escalier",
              "PADDED":"CapitonnÃ©e","LONG":"long","NINE":"neuf","SAVE":"sauvegardes","STORE":"RÃ©serve",
              "SPC":"spÃ©ciaux","TREAT":"Soins","BLUE":"Blue","CREEK":"Creek"})
special.update({0x3e:"Salle de soins spÃ©ciaux",0x3f:"Salle capitonnÃ©e",0x35:"Vestiaire des femmes",
    0x36:"Vestiaire des hommes",0x5b:"Couloir de la poursuite",0x5c:"Hall de la SociÃ©tÃ© historique",
    0x5d:"ArriÃ¨re-salle de la SociÃ©tÃ© historique",0x65:"Salle des insectes",0x72:"Cour de la prison",
    0x8e:"Couloir des chambres froides",0x8f:"Chambre froide â€” Eddie (1)",0x90:"Chambre froide â€” Eddie (2)",
    0xa2:"Chambre 312",0xaa:"Escalier en flammes",0xac:"Salle des deux Pyramid Heads",
    0xaf:"Salle des neuf sauvegardes",0xba:"Dernier couloir",0xbb:"Salle du boss final",
    0xbe:"Neelyâ€™s Bar altÃ©rÃ©",0xc0:"EntrÃ©e du manoir Baldwin"})

def label(rid):
    return special.get(rid) or " ".join(words.get(t,t.capitalize()) for t in names.get(rid,"Secteur").split("_"))

def group(s):
    if s <= 4: return "BelvÃ©dÃ¨re et forÃªt"
    if s in (5,13,14,16): return "Rues de South Vale"
    if s <= 9: return "Wood Side Apartments"
    if s <= 12: return "Blue Creek Apartments"
    if s <= 17: return "Bowling et Heavenâ€™s Night"
    if s <= 21: return "HÃ´pital Brookhaven"
    if s <= 27: return "Brookhaven altÃ©rÃ©"
    if s <= 30: return "SociÃ©tÃ© historique"
    if s <= 33: return "Prison Toluca"
    if s <= 37: return "Labyrinthe"
    if s == 38: return "Lac Toluca"
    if s <= 42: return "Lakeview Hotel"
    if s <= 47: return "Lakeview Hotel altÃ©rÃ©"
    if s <= 52: return "Fins et scÃ¨nes"
    return "Born from a Wish"

variants = {48:"Leave",49:"Maria",50:"In Water",51:"Rebirth",52:"Dog"}
static_glb = dict(ap=9,bw=7,ca=1,cb=2,cc=3,cd=4,er=6,hp=10,ma=16,ob=5,ps=11,rr=12,ru=13,th=8)
tiles = []
for area,glb in static_glb.items():
    sub = ("bg2" if area == "ma" else "bg")+"/"+area
    for path in sorted((root/"data"/sub).glob("*.cld")):
        override=root/"sh2e"/sub/path.name
        raw=(override if override.is_file() else path).read_bytes()
        size,start = u32(raw,8),u32(raw,352)
        tris = []
        for off in range(start,start+size,80):
            if not raw[off]: continue
            v=np.array(struct.unpack_from("<16f",raw,off+16)).reshape(4,4)[:,:3]
            tris.append(v[[0,1,2]])
            if raw[off+1]: tris.append(v[[0,2,3]])
        if not tris: continue
        t=np.array(tris)
        area2=np.abs(np.cross(t[:,1]-t[:,0],t[:,2]-t[:,0])[:,1])
        if area2.max() < 1: continue
        center=t[area2.argmax()].mean(axis=0)
        tiles.append((area,path.stem,t,center))

def match_tile(glb,x,y,z):
    areas = ("ca","cb","cc") if glb in (1,2,3) else tuple(a for a,g in static_glb.items() if g==glb)
    best=(float("inf"),"")
    for area,name,t,_ in tiles:
        if area not in areas: continue
        near=(t[:,:,0].min(axis=1)<=x)&(t[:,:,0].max(axis=1)>=x)&(t[:,:,2].min(axis=1)<=z)&(t[:,:,2].max(axis=1)>=z)
        p=t[near]
        if not len(p): continue
        a=p[:,0]; b=p[:,1]-a; c=p[:,2]-a
        den=b[:,0]*c[:,2]-b[:,2]*c[:,0]
        good=np.abs(den)>0.001
        den=np.where(good,den,1)
        u=((x-a[:,0])*c[:,2]-(z-a[:,2])*c[:,0])/den
        v=(b[:,0]*(z-a[:,2])-b[:,2]*(x-a[:,0]))/den
        ok=good&(u>=-0.001)&(v>=-0.001)&(u+v<=1.001)
        if ok.any(): best=min(best,(abs((a[:,1]+b[:,1]*u+c[:,1]*v-y)[ok]).min(),name))
    return best[1] if best[0]<400 else ""

rows={}
def add(s,rid,code,x,y,z,yaw):
    key=(s,rid,code)
    if key in rows: return
    title=label(rid)
    if s in variants: title += " â€” "+variants[s]
    if code: title+=" Â· "+code.upper()
    grp=group(s)
    if s==2 and rid in (5,6,0xbe): grp="Rues de South Vale"
    if s==12 and names.get(rid,"").startswith("APT_E"): grp="Wood Side Apartments"
    rows[key]=(s,grp,title,x,y,z,yaw)

for s,x,y,z,yaw in arrivals:
    g=stages[s]; rid=room_id(g,x,z)
    code=match_tile(g,x,y,z)
    if code: uses[code][s]+=1
    if code or rid: add(s,rid,code,x,y,z,yaw)

# Tiles with no incoming door include intermediate streets and a few scripted rooms.
# Keep one point inside an actual floor triangle, and inherit the destination stage when known.
defaults=dict(ap=7,bw=15,ca=4,cb=5,cc=14,cd=38,er=2,hp=18,ma=55,ob=3,ps=31,rr=40,ru=44,th=17)
by_room=collections.defaultdict(collections.Counter)
for (s,rid,_),v in rows.items(): by_room[stages[s],rid][s]+=1
for area,name,t,center in tiles:
    if uses[name]: continue
    x,y,z=center
    glb=static_glb[area]; rid=room_id(glb,x,z)
    s=next(iter(dict(by_room[glb,rid].most_common(1))),defaults[area])
    if area in ("ca","cb","cc"): s=defaults[area]
    if rid==0xd5: s=53
    if rid==0xbe: s=5
    add(s,rid,name,x,y,z,0)
# The two scenario starts precede the first door. Keep explicit arrival points.
add(2,1,"er01",-19250,0,21250,math.pi/2)
add(53,0xd5,"th09",59622.3,0,20308.75,-math.pi/2)

ordered=sorted(rows.values(),key=lambda r:(r[0],r[2]))
def wide(s): return "L"+json.dumps(s,ensure_ascii=False)
english_titles = json.loads(Path(__file__).with_name("locations-en.json").read_text(encoding="utf-8"))
with output.open("w",encoding="utf-8") as f:
    f.write("// Generated place names and arrival points for the verified PC build.\n")
    f.write("static const Place places[] = {\n")
    for s,grp,title,*pos in ordered:
        assert all(math.isfinite(v) and abs(v)<=2000000 for v in pos)
        name, separator, code = title.partition(" · ")
        english_title = english_titles[name] + separator + code
        f.write("    {%d, %s, %s, %s, {%s}},\n"%(s,wide(grp),wide(title),wide(english_title),", ".join(f"{v:.5f}f" for v in pos)))
    f.write("};\n")
print("Destinations:",len(ordered),"stages:",sorted({r[0] for r in ordered}),"floor tiles:",len(tiles))
