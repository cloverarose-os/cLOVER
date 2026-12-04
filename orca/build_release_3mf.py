import trimesh, numpy as np, json, zipfile, os, shutil
from xml.sax.saxutils import escape
P='final/'; OUT='rel_build'; NAME='cLOVER release plates.3mf'
if os.path.exists(OUT): shutil.rmtree(OUT)
for d in ['3D/Objects','3D/_rels','Metadata','_rels']: os.makedirs(f'{OUT}/{d}')
BLACK,RED,TPU,LIGHT=1,2,3,4
Rz=lambda deg: trimesh.transformations.rotation_matrix(np.radians(deg),[0,0,1])
FLIPX=trimesh.transformations.rotation_matrix(np.pi,[1,0,0])
# plate, object name, parts [(file, extruder)], center (x,y), pre-transform
L=[
 (1,'Enclosure front',[('enclosure_front',BLACK)],(135,70),None),
 (1,'Side cover center, hole side',[('cover_center_holeside',BLACK)],(135,190),None),
 (2,'Enclosure rear',[('enclosure_rear',BLACK)],(135,70),None),
 (2,'Side cover center, plain side',[('cover_center_plainside',BLACK)],(135,190),None),
 (3,'Side cover rear, hole side',[('cover_rear_holeside',BLACK)],(60,75),Rz(90)),
 (3,'Side cover rear, plain side',[('cover_rear_plainside',BLACK)],(174,75),Rz(90)),
 (3,'Knuckle plate with lobes',[('knuckle_plate_with_lobes',BLACK)],(60,201),None),
 (3,'Hall sensor stand',[('hall_sensor_stand',BLACK)],(150,201),None),
 (4,'Side cover front, hole side',[('cover_front_holeside',BLACK)],(60,78),Rz(90)),
 (4,'Side cover front, plain side',[('cover_front_plainside',BLACK)],(174,78),Rz(90)),
 (5,'Tool head',[('tool_head',RED)],(55,55),None),
 (5,'Motor crown',[('motor_crown',RED)],(149,46),None),
 (5,'Motor carriage',[('motor_carriage',RED)],(227,43),None),
 (5,'Belt clamp cap',[('belt_clamp_cap',RED)],(30,125),None),
 (5,'Belt clamp bracket',[('belt_clamp_bracket',RED)],(80,122),None),
 (5,'Idler tire',[('idler_tire',RED)],(130,125),None),
 (5,'Rear bottom fork',[('fork_rear_bottom',RED)],(175,122),None),
 (5,'Front bottom fork',[('fork_front_bottom',RED)],(210,122),None),
 (5,'Pusher knob rear',[('pusher_knob_rear',RED)],(30,185),None),
 (5,'Pusher knob front',[('pusher_knob_front',RED)],(75,185),None),
 (6,'Base crossbar',[('base_crossbar',BLACK)],(30,100),None),
 (6,'Base rail L1',[('base_rail_L1',BLACK)],(162,25),None),
 (6,'Base rail R1',[('base_rail_R1',BLACK)],(162,70),None),
 (6,'Base rail L3',[('base_rail_L3',BLACK)],(162,115),None),
 (6,'Base rail R3',[('base_rail_R3',BLACK)],(162,160),None),
 (6,'Base rail L2',[('base_rail_L2',BLACK)],(162,222),None),
 (7,'Base rail R2',[('base_rail_R2',BLACK)],(110,42),None),
 (7,'Arm',[('arm',BLACK)],(130,130),None),
 (7,'Knob screw height',[('knob_screw_height',BLACK)],(40,230),None),
 (7,'Knob screw tilt (slim)',[('knob_screw_tilt',BLACK)],(100,230),None),
 (7,'Knuckle nut height',[('knuckle_nut_height',BLACK)],(160,230),None),
 (7,'Knuckle nut tilt',[('knuckle_nut_tilt',BLACK)],(215,230),None),
 (8,'Bay floor',[('bay_floor',BLACK)],(135,85),None),
 (8,'Bay rear panel',[('bay_rear_panel',BLACK)],(135,195),None),
 (9,'Bay lid (black body, translucent clover, red LOVER)',[('bay_lid_body_black',BLACK),('bay_lid_clover_translucent',LIGHT),('bay_lid_lettering_red',RED)],(135,105),None),
 (9,'Clover light box (black outer, white liner)',[('lightbox_black_outer',BLACK),('lightbox_white_liner',LIGHT)],(40,240),FLIPX),
 (10,'PSU tray',[('psu_tray',BLACK)],(135,67.5),None),
 (10,'PSU lid',[('psu_lid',BLACK)],(135,200),None),
 (11,'TPU loom strap 10 mm',[('tpu_loom_strap_10mm',TPU)],(40,30),None),
 (11,'TPU loom strap 13 mm',[('tpu_loom_strap_13mm',TPU)],(40,50),None),
 (11,'TPU mic boot',[('tpu_mic_boot',TPU)],(100,40),None),
 (12,'Decal, clover alone',[('decal_clover',BLACK)],(30,40),None),
 (12,'Decal, full cLOVER mark',[('decal_cLOVER_full',BLACK)],(135,110),None),
]
import math
NPLATES=max(e[0] for e in L); COLS=math.ceil(math.sqrt(NPLATES))   # Orca lays plates out ceil(sqrt(n)) across
def plate_origin(p):
    # Orca plate stride = printable width * 1.2 (LOGICAL_PART_PLATE_GAP), origin at the printable-area minimum (0.5, 1)
    col=(p-1)%COLS; row=(p-1)//COLS; return 0.5+col*324.0, 1.0-row*324.0
hdr='<?xml version="1.0" encoding="UTF-8"?>\n<model unit="millimeter" xml:lang="en-US" xmlns="http://schemas.microsoft.com/3dmanufacturing/core/2015/02" xmlns:BambuStudio="http://schemas.bambulab.com/package/2021" xmlns:p="http://schemas.microsoft.com/3dmanufacturing/production/2015/06" requiredextensions="p">\n'
main=[hdr,' <metadata name="Application">Snapmaker_Orca-01.10.01.50</metadata>\n <metadata name="BambuStudio:3mfVersion">1</metadata>\n <resources>\n']
items=[]; rels=[]; ms_objects=[]; plates={}; oid=1; grams={}
for (plate,name,parts,(cx,cy),T) in L:
    meshes=[trimesh.load(P+fn+'.stl') for fn,_ in parts]
    for m in meshes:
        if T is not None: m.apply_transform(T)
    lo=np.min([m.bounds[0] for m in meshes],axis=0); hi=np.max([m.bounds[1] for m in meshes],axis=0); ctr=(lo+hi)/2; h=hi[2]-lo[2]
    for m in meshes: m.apply_translation(-ctr)
    obj_id=oid; oid+=1; comps=[]; partxml=[]
    for (fn,ext),m in zip(parts,meshes):
        mesh_id=oid; oid+=1
        fname=f'3D/Objects/{fn}_{mesh_id}.model'
        with open(f'{OUT}/{fname}','w') as f:
            f.write(hdr+' <metadata name="BambuStudio:3mfVersion">1</metadata>\n <resources>\n')
            f.write(f'  <object id="{mesh_id}" p:UUID="{mesh_id:08x}-81cb-4c03-9d28-80fed5dfa1dc" type="model">\n   <mesh>\n    <vertices>\n')
            f.write(''.join(f'     <vertex x="{x:.6g}" y="{y:.6g}" z="{z:.6g}"/>\n' for x,y,z in m.vertices))
            f.write('    </vertices>\n    <triangles>\n')
            f.write(''.join(f'     <triangle v1="{a}" v2="{b}" v3="{c}"/>\n' for a,b,c in m.faces))
            f.write('    </triangles>\n   </mesh>\n  </object>\n </resources>\n <build/>\n</model>\n')
        comps.append(f'    <component p:path="/{fname}" objectid="{mesh_id}" p:UUID="{mesh_id:04x}0000-b206-40ff-9872-83e8017abed1" transform="1 0 0 0 1 0 0 0 1 0 0 0"/>\n')
        rels.append(f' <Relationship Target="/{fname}" Id="rel-{len(rels)+1}" Type="http://schemas.microsoft.com/3dmanufacturing/2013/01/3dmodel"/>\n')
        partxml.append(f'''    <part id="{mesh_id}" subtype="normal_part">
      <metadata key="name" value="{escape(fn)}"/>
      <metadata key="extruder" value="{ext}"/>
      <metadata key="matrix" value="1 0 0 0 0 1 0 0 0 0 1 0 0 0 0 1"/>
      <metadata key="source_file" value="{fn}.stl"/>
      <metadata key="source_object_id" value="0"/>
      <metadata key="source_volume_id" value="0"/>
      <metadata key="source_offset_x" value="0"/>
      <metadata key="source_offset_y" value="0"/>
      <metadata key="source_offset_z" value="0"/>
      <mesh_stat edges_fixed="0" degenerate_facets="0" facets_removed="0" facets_reversed="0" backwards_edges="0"/>
    </part>
''')
        grams[fn]=m.volume*1.27/1000*(0.5 if ext!=TPU else 1.0)  # rough solid-equivalent estimate, not used for the listing
    main.append(f'  <object id="{obj_id}" p:UUID="{obj_id:08x}-61cb-4c03-9d28-80fed5dfa1dc" type="model">\n   <components>\n'+''.join(comps)+'   </components>\n  </object>\n')
    ox,oy=plate_origin(plate); tx,ty,tz=ox+cx, oy+cy, h/2
    items.append(f'  <item objectid="{obj_id}" p:UUID="{obj_id:08x}-b1ec-4553-aec9-835e5b724bb4" transform="1 0 0 0 1 0 0 0 1 {tx:.6g} {ty:.6g} {tz:.6g}" printable="1"/>\n')
    ms_objects.append(f'  <object id="{obj_id}">\n    <metadata key="name" value="{escape(name)}"/>\n    <metadata key="extruder" value="{parts[0][1]}"/>\n'+''.join(partxml)+'  </object>\n')
    plates.setdefault(plate,[]).append(obj_id)
    size=hi-lo; print(f'P{plate:2d} {name:46s} {np.round(size,1)} at ({cx},{cy}) -> x {cx-size[0]/2:6.1f}..{cx+size[0]/2:6.1f} y {cy-size[1]/2:6.1f}..{cy+size[1]/2:6.1f}')
    assert cx-size[0]/2>=2 and cx+size[0]/2<=268 and cy-size[1]/2>=2 and cy+size[1]/2<=268, name
main.append(' </resources>\n <build p:UUID="2c7c17d8-22b5-4d84-8835-1976022ea369">\n'+''.join(items)+' </build>\n</model>\n')
open(OUT+'/3D/3dmodel.model','w').write(''.join(main))
open(OUT+'/3D/_rels/3dmodel.model.rels','w').write('<?xml version="1.0" encoding="UTF-8"?>\n<Relationships xmlns="http://schemas.openxmlformats.org/package/2006/relationships">\n'+''.join(rels)+'</Relationships>\n')
open(OUT+'/_rels/.rels','w').write('<?xml version="1.0" encoding="UTF-8"?>\n<Relationships xmlns="http://schemas.openxmlformats.org/package/2006/relationships">\n <Relationship Target="/3D/3dmodel.model" Id="rel-1" Type="http://schemas.microsoft.com/3dmanufacturing/2013/01/3dmodel"/>\n</Relationships>\n')
open(OUT+'/[Content_Types].xml','w').write('<?xml version="1.0" encoding="UTF-8"?>\n<Types xmlns="http://schemas.openxmlformats.org/package/2006/content-types">\n <Default Extension="rels" ContentType="application/vnd.openxmlformats-package.relationships+xml"/>\n <Default Extension="model" ContentType="application/vnd.ms-package.3dmanufacturing-3dmodel+xml"/>\n <Default Extension="png" ContentType="image/png"/>\n <Default Extension="gcode" ContentType="text/x.gcode"/>\n</Types>\n')
ms=['<?xml version="1.0" encoding="UTF-8"?>\n<config>\n']+ms_objects; ident=1000
for p in sorted(plates):
    ms.append(f'  <plate>\n    <metadata key="plater_id" value="{p}"/>\n    <metadata key="plater_name" value=""/>\n    <metadata key="locked" value="false"/>\n    <metadata key="filament_map_mode" value="Auto For Flush"/>\n    <metadata key="filament_maps" value="1 1 1 1"/>\n')
    for o in plates[p]:
        ident+=1; ms.append(f'    <model_instance>\n      <metadata key="object_id" value="{o}"/>\n      <metadata key="instance_id" value="0"/>\n      <metadata key="identify_id" value="{ident}"/>\n    </model_instance>\n')
    ms.append('  </plate>\n')
ms.append('  <assemble>\n')
for o in [int(x.split('id="')[1].split('"')[0]) for x in ms_objects]:
    ms.append(f'   <assemble_item object_id="{o}" instance_id="0" transform="1 0 0 0 1 0 0 0 1 0 0 0" offset="0 0 0" />\n')
ms.append('  </assemble>\n</config>\n'); open(OUT+'/Metadata/model_settings.config','w').write(''.join(ms))
d=json.load(open('../tmpl/Metadata/project_settings.config')); pick=[1,4,2,0]
for k,v in list(d.items()):
    if isinstance(v,list):
        if len(v) in (6,7): d[k]=[v[i] for i in pick]
        elif len(v)==36: d[k]=[v[r*6+c] for r in pick for c in pick]
        elif k=='different_settings_to_system': d[k]=[v[0]]+[v[1+i] for i in pick]+[v[7]] if len(v)==8 else v
d['filament_colour']=['#080A0D','#D23B4E','#2F2F2F','#F2F2F2']
d['filament_settings_id']=['Generic PETG','Generic PETG','Generic TPU','Generic PETG']
d['filament_type']=['PETG','PETG','TPU','PETG']
d['filament_ids']=['GFSG00_01','GFSG00_01','GFSU00_01','GFSG00_01']
d['flush_volumes_vector']=['140']*16
d['layer_height']='0.2'; d['print_settings_id']='0.20mm Standard @Snapmaker U1 (0.4 nozzle)'; d['version']='01.10.01.50'
d['different_settings_to_system'][0]='brim_type;enable_prime_tower;layer_height;sparse_infill_density;sparse_infill_pattern;top_shell_layers;wall_loops'
json.dump(d,open(OUT+'/Metadata/project_settings.config','w'),indent=4)
zf=zipfile.ZipFile(NAME,'w',zipfile.ZIP_DEFLATED)
for root,_,files in os.walk(OUT):
    for f in files:
        full=os.path.join(root,f); zf.write(full, os.path.relpath(full,OUT))
zf.close(); print('3mf MB', round(os.path.getsize(NAME)/1e6,1))
