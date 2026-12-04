"""cLOVER: PSU enclosure (Mean Well LRS-350-36) and TPU loom straps, cadquery build.
Outputs real STEP files plus print STLs. All dimensions mm. Same design as build_psu.py (trimesh/manifold version)."""
import math, numpy as np, cadquery as cq, trimesh
# ---------- parameters ----------
PL,PW,PH = 215.0,115.0,30.0          # LRS-350 body
FRONT,REAR = 25.0,15.0               # cable room at the terminal end (+x) and far end
SIDE = 2.0; STAND = 10.0; TOP = 8.0
WALL=3.0; FLOOR=3.0; LIDT=3.0; CH=5.0
IX = REAR+PL+FRONT; IY = PW+2*SIDE; IZ = STAND+PH+TOP      # cavity 255 x 119 x 48
OX,OY = IX+2*WALL, IY+2*WALL
PX0,PY0 = REAR, SIDE
hole_x = [PX0+PL-32.5, PX0+PL-182.5]; hole_y=[PY0+32.5, PY0+82.5]
fan = (PX0+PL-47.45, PY0+PW-36.7); FANR=33.0
cy = IY/2; cx = IX/2
BOSS=[(5.5,5.5),(IX-5.5,5.5),(5.5,IY-5.5),(IX-5.5,IY-5.5)]
def oct_wp(w,h,c,wp):
    hw,hh=w/2,h/2
    return wp.polyline([(-hw+c,-hh),(hw-c,-hh),(hw,-hh+c),(hw,hh-c),(hw-c,hh),(-hw+c,hh),(-hw,hh-c),(-hw,-hh+c)]).close()
def box(x0,x1,y0,y1,z0,z1):
    return cq.Workplane("XY").box(x1-x0,y1-y0,z1-z0,centered=False).translate((x0,y0,z0))
def cylz(r,z0,z1,x,y):
    return cq.Workplane("XY").circle(r).extrude(z1-z0).translate((x,y,z0))
def cylx(r,x0,x1,y,z):
    return cq.Workplane("YZ").circle(r).extrude(x1-x0).translate((x0,y,z))
# ---------- signature glyph (raised 0.4, line 0.8): one sine period 12 wide, 2.1 amplitude, tick at the start ----------
def signature(x0,y0,z0,h=0.4,w=0.8):
    us=np.linspace(-6,6,121); v=2.1*np.sin(2*np.pi*(us+6)/12); dv=2.1*(2*np.pi/12)*np.cos(2*np.pi*(us+6)/12)
    n=np.c_[-dv,np.ones_like(dv)]; n/= np.linalg.norm(n,axis=1)[:,None]
    left=np.c_[us,v]+n*w/2; right=np.c_[us,v]-n*w/2
    poly=[tuple(p) for p in np.vstack([left,right[::-1]])]
    g=cq.Workplane("XY").polyline(poly).close().extrude(h)
    tick=cq.Workplane("XY").box(w,2.4,h,centered=(True,True,False)).translate((-6,0,0))
    return g.union(tick).translate((x0,y0,z0))
# ---------- tray ----------
outer = oct_wp(OX,OY,CH, cq.Workplane("XY")).extrude(FLOOR+IZ).translate((cx,cy,-FLOOR))
outer = outer.faces("<Z").chamfer(2.0)                                   # 2 mm bottom bevel
tray = outer.cut(box(0,IX,0,IY,0,IZ+1))
for bx,by in BOSS:                                                       # solid corner bosses fused to both walls
    x0,x1 = (0,bx+5) if bx<cx else (bx-5,IX)
    y0,y1 = (0,by+5) if by<cy else (by-5,IY)
    tray = tray.union(box(x0,x1,y0,y1,0,IZ))
    tray = tray.cut(cylz(1.3,IZ-12,IZ+1,bx,by))                          # Ø2.6 pilot, 12 deep
for hx in hole_x:                                                        # PSU standoffs, M4 from below, countersunk
    for hy in hole_y:
        tray = tray.union(cylz(5.0,0,STAND,hx,hy))
        tray = tray.cut(cylz(2.2,-FLOOR-1,STAND+1,hx,hy))
        csk = cq.Workplane("XY").add(cq.Solid.makeCone(4.6,2.2,2.6,cq.Vector(hx,hy,-FLOOR-0.01)))
        tray = tray.cut(csk)
for yy in [cy-9, cy+7]:                                                  # cable channel ribs under the PSU
    tray = tray.union(box(PX0-4,PX0+PL+2,yy,yy+2,0,4))
for sx in [REAR/2+1, IX-FRONT/2]:                                        # zip tie slots in the floor
    for sy in [cy-11, cy+9]:
        tray = tray.cut(box(sx-2.2,sx+2.2,sy,sy+1.6,-FLOOR-1,1))
tray = tray.cut(cylx(5.25,-WALL-1,1,cy,8.0))                             # AC cord Ø10.5, rear wall
tray = tray.cut(cylx(4.0,IX-1,IX+WALL+1,cy,22.0))                        # DC lead Ø8, front wall
vents = None
for i in range(int((PL-10)//8)+1):                                       # side vents
    x = PX0+5+i*8.0
    for y0,y1 in [(-WALL-1,1),(IY-1,IY+WALL+1)]:
        b=box(x-1.5,x+1.5,y0,y1,STAND+2,STAND+PH-2); vents = b if vents is None else vents.union(b)
for dx in [-22,-14,14,22]:                                               # end wall vents
    for x0,x1 in [(-WALL-1,1),(IX-1,IX+WALL+1)]:
        vents = vents.union(box(x0,x1,cy+dx-1.5,cy+dx+1.5,STAND+2,STAND+PH-2))
tray = tray.cut(vents)
tray = tray.union(signature(cx, cy+20, 0))                               # the signature, raised on the floor under the PSU
# ---------- lid ----------
lid = oct_wp(OX,OY,CH, cq.Workplane("XY")).extrude(LIDT, taper=45).translate((cx,cy,IZ))   # 45 degree top bevel all round
lip = box(0.3,IX-0.3,0.3,IY-0.3,IZ-1.6,IZ).cut(box(2.3,IX-2.3,2.3,IY-2.3,IZ-2,IZ+1))
for bx,by in BOSS: lip = lip.cut(cylz(6,IZ-2,IZ+1,bx,by))
lid = lid.union(lip)
for bx,by in BOSS:
    lid = lid.cut(cylz(1.8,IZ-3,IZ+LIDT+1,bx,by)).cut(cylz(3.3,IZ+LIDT-1.8,IZ+LIDT+1,bx,by))
fx,fy=fan; grille=None
for i in range(-11,12):
    b=box(fx+i*6-1.5,fx+i*6+1.5,fy-FANR,fy+FANR,IZ-1,IZ+LIDT+1); grille = b if grille is None else grille.union(b)
grille = grille.intersect(cylz(FANR,IZ-1,IZ+LIDT+1,fx,fy)).cut(cylz(5,IZ-1,IZ+LIDT+1,fx,fy))
lid = lid.cut(grille)
# ---------- straps (TPU, 8 x 1.2, Ø3.5 holes, spacing = pi*(loom OD + 1.2) + 1.5) ----------
def strap(od):
    sp = math.pi*(od+1.2)+1.5; L = sp+18
    s = cq.Workplane("XY").slot2D(L,8).extrude(1.2).translate((L/2-4,0,0))
    return s.faces(">Z").workplane().pushPoints([(5,0),(5+sp,0)]).hole(3.5)
# ---------- export ----------
import os; os.makedirs('out',exist_ok=True)
parts={'psu_tray':tray,'psu_lid':lid,'tpu_loom_strap_10mm':strap(10),'tpu_loom_strap_13mm':strap(13)}
for n,p in parts.items():
    cq.exporters.export(p,f'out/{n}.step')
    sh=p.val(); vs,fs=sh.tessellate(0.02,0.2)
    m=trimesh.Trimesh([list(v.toTuple()) for v in vs],fs,process=True); m.merge_vertices(); trimesh.repair.fix_normals(m)
    if n=='psu_lid':   # print top face down
        m.apply_transform(trimesh.transformations.rotation_matrix(np.pi,[1,0,0]))
    m.apply_translation(-m.bounds[0]); m.export(f'out/{n}.stl')
    print(f"{n:22s} solids {len(sh.Solids()) if hasattr(sh,'Solids') else '?'} wt {m.is_watertight} vol {m.volume:9.1f} ext {m.extents.round(2)}")
