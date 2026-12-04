"""cLOVER glue on decals: clover alone and the full lid mark. Flat pieces, 1.6 thick, 45 degree chamfer on the top edges
(built as 0.2 mm steps, which is what the printer makes of a 45 degree bevel anyway). Outputs STL, STEP, SVG."""
import re, numpy as np, trimesh, cadquery as cq
from shapely.geometry import Polygon, MultiPolygon
from shapely.ops import unary_union
S='/tmp/claude-0/-home-claude/2a383807-e5d2-5369-bf50-f07bd9e83a6b/scratchpad/'
def rings(path):
    out=[]; cur=[]
    for cmd,x,y in re.findall(r'([MLZ])\s*(-?[\d.]+)?\s*(-?[\d.]+)?', path):
        if cmd=='M':
            if len(cur)>2: out.append(cur)
            cur=[(float(x),-float(y))]
        elif cmd=='L': cur.append((float(x),-float(y)))
        elif cmd=='Z':
            if len(cur)>2: out.append(cur)
            cur=[]
    if len(cur)>2: out.append(cur)
    return out
def evenodd(rs):
    g=None
    for r in rs:
        p=Polygon(r).buffer(0)
        g=p if g is None else g.symmetric_difference(p)
    return g
clover=evenodd(rings(open(S+'logo_clover_path.txt').read()))
text=evenodd(rings(open(S+'logo_text_path.txt').read()))
full=unary_union([clover,text]).simplify(0.02).buffer(0)
clover=clover.simplify(0.02).buffer(0)
T,CH,STEP=1.6,0.6,0.2
def polys(g): return list(g.geoms) if isinstance(g,MultiPolygon) else [g]
def solid(g):
    parts=[]
    base=g
    for p in polys(base): parts.append(trimesh.creation.extrude_polygon(p, T-CH))
    z=T-CH; k=STEP
    while k<=CH+1e-9:
        inset=g.buffer(-k, join_style=2)
        if inset.is_empty: break
        for p in polys(inset):
            if p.area<0.05: continue
            m=trimesh.creation.extrude_polygon(p, STEP); m.apply_translation([0,0,z]); parts.append(m)
        z+=STEP; k+=STEP
    import manifold3d as M
    def tomf(m): return M.Manifold(M.Mesh(np.asarray(m.vertices,np.float32), np.asarray(m.faces,np.uint32)))
    acc=tomf(parts[0])
    for m in parts[1:]: acc=acc+tomf(m)
    mm=acc.to_mesh(); out=trimesh.Trimesh(mm.vert_properties[:,:3], mm.tri_verts); out.apply_translation(-out.bounds[0]); return out
def pts(coords):
    out=[]
    for x,y in coords:
        if not out or abs(out[-1][0]-x)>1e-6 or abs(out[-1][1]-y)>1e-6: out.append((x,y))
    if len(out)>1 and abs(out[0][0]-out[-1][0])<1e-6 and abs(out[0][1]-out[-1][1])<1e-6: out.pop()
    return out
def cq_solid(g):
    res=None
    def add(sh):
        nonlocal res; res=sh if res is None else res.union(sh)
    for p in polys(g):
        w=cq.Workplane("XY").polyline(pts(p.exterior.coords)).close()
        for h in p.interiors: w=w.polyline(pts(h.coords)).close()
        add(w.extrude(T-CH))
    z=T-CH; k=STEP
    while k<=CH+1e-9:
        inset=g.buffer(-k, join_style=2)
        for p in polys(inset):
            if p.area<0.05: continue
            w=cq.Workplane("XY").workplane(offset=z).polyline(pts(p.exterior.coords)).close()
            for h in p.interiors: w=w.polyline(pts(h.coords)).close()
            add(w.extrude(STEP))
        z+=STEP; k+=STEP
    return res
def svg(g,name):
    b=g.bounds; w=b[2]-b[0]; h=b[3]-b[1]
    d=''
    for p in polys(g):
        d+='M'+' L'.join(f'{x-b[0]:.2f} {b[3]-y:.2f}' for x,y in p.exterior.coords)+' Z '
        for hh in p.interiors: d+='M'+' L'.join(f'{x-b[0]:.2f} {b[3]-y:.2f}' for x,y in hh.coords)+' Z '
    open(name,'w').write(f'<svg xmlns="http://www.w3.org/2000/svg" width="{w:.1f}mm" height="{h:.1f}mm" viewBox="0 0 {w:.2f} {h:.2f}"><path d="{d}" fill="#000" fill-rule="evenodd"/></svg>')
for name,g in [('decal_clover',clover),('decal_cLOVER_full',full)]:
    m=solid(g); m.export(name+'.stl'); svg(g,name+'.svg')
    print(name,'size',m.extents.round(1),'wt',m.is_watertight,'vol',round(m.volume,1))
    try:
        s=cq_solid(g); cq.exporters.export(s,name+'.step'); print('  step ok, solids',len(s.val().Solids()) if hasattr(s.val(),'Solids') else 1)
    except Exception as e: print('  step failed:',str(e)[:120])
