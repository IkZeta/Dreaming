import bpy, bmesh, math, sys
from mathutils import Vector
bpy.ops.wm.read_factory_settings(use_empty=True)
S=bpy.context.scene
def mat(name,col,rough=0.6,emit=0):
    m=bpy.data.materials.new(name); m.use_nodes=True
    b=m.node_tree.nodes["Principled BSDF"]; b.inputs["Base Color"].default_value=(*col,1); b.inputs["Roughness"].default_value=rough
    if emit: b.inputs["Emission Color"].default_value=(*col,1); b.inputs["Emission Strength"].default_value=emit
    return m
def srgb(h):
    c=[int(h[i:i+2],16)/255 for i in (0,2,4)]
    return tuple(((x+0.055)/1.055)**2.4 if x>0.04045 else x/12.92 for x in c)
M_FRAME=mat("M_BedFrame",srgb("7a63c9"))
M_SLAT=mat("M_BedSlat",srgb("3d2f7a"))
M_WHITE=mat("M_BedWhite",srgb("f4f2ff"),0.8)
M_SHEET=mat("M_BedSheet",srgb("cfc8f0"),0.9)
M_BLANKET=mat("M_BedBlanket",srgb("4a5fd6"),0.85)
M_STAR=mat("M_BedStar",srgb("ffd84a"),0.5,0.15)
parts=[]
def box(name,size,loc,m,bev=0.03,seg=3):
    bpy.ops.mesh.primitive_cube_add(size=1,location=loc); o=bpy.context.object; o.name=name
    o.scale=size; bpy.ops.object.transform_apply(scale=True)
    if bev:
        md=o.modifiers.new("b","BEVEL"); md.width=bev; md.segments=seg; md.limit_method='NONE'
    o.data.materials.append(m); parts.append(o); return o
def cyl(name,r,h,loc,m,rot=(0,0,0)):
    bpy.ops.mesh.primitive_cylinder_add(radius=r,depth=h,location=loc,rotation=rot,vertices=16); o=bpy.context.object;o.name=name
    md=o.modifiers.new("b","BEVEL"); md.width=min(r*0.4,0.02); md.segments=2; md.limit_method='ANGLE'
    o.data.materials.append(m); parts.append(o); return o
def sph(name,r,loc,m):
    bpy.ops.mesh.primitive_uv_sphere_add(radius=r,location=loc,segments=24,ring_count=12); o=bpy.context.object;o.name=name
    o.data.materials.append(m); bpy.ops.object.shade_smooth(); parts.append(o); return o
W,L=1.1,2.0   # x width, y length (head at +y)
# legs/posts
for sx in (-1,1):
    cyl("PostHead",0.06,1.35,(sx*W/2,L/2,0.675),M_FRAME); sph("Ball",0.085,(sx*W/2,L/2,1.40),M_WHITE)
    cyl("PostFoot",0.06,0.55,(sx*W/2,-L/2,0.275),M_FRAME); sph("BallF",0.07,(sx*W/2,-L/2,0.60),M_WHITE)
# side rails / base
box("Base",(W,L,0.28),(0,0,0.30),M_FRAME,0.05)
# headboard: top rail, bottom rail, slats
box("HeadTop",(W,0.09,0.16),(0,L/2,1.22),M_FRAME,0.05)
box("HeadBot",(W,0.09,0.10),(0,L/2,0.62),M_FRAME,0.03)
box("HeadBack",(W-0.1,0.03,0.52),(0,L/2+0.03,0.92),M_SLAT,0.01,1)
n=7
for i in range(n):
    x=-W/2+0.12+i*(W-0.24)/(n-1); box("Slat",(0.06,0.07,0.5),(x,L/2,0.92),M_FRAME,0.025)
# footboard (low)
box("Foot",(W,0.08,0.22),(0,-L/2,0.44),M_FRAME,0.04)
# mattress + sheet
box("Mattress",(W-0.08,L-0.12,0.22),(0,0.0,0.55),M_SHEET,0.08,4)
# pillow
p=box("Pillow",(0.75,0.36,0.16),(0,L/2-0.30,0.74),M_WHITE,0.08,4)
# blanket: covers lower 2/3, drapes down sides
bl=box("Blanket",(W+0.04,L*0.66,0.08),(0,-L/2+L*0.33-0.01,0.68),M_BLANKET,0.04,3)
for sx in (-1,1):
    box("BlanketSide",(0.04,L*0.66,0.34),(sx*(W/2+0.02),-L/2+L*0.33-0.01,0.53),M_BLANKET,0.02,2)
box("BlanketFold",(W+0.05,0.10,0.10),(0,-L/2+L*0.66-0.02,0.70),M_SHEET,0.05,3)
# stars and moons on blanket top
def star(loc,r=0.085):
    bm=bmesh.new(); pts=[]
    for k in range(10):
        a=math.pi/2+k*math.pi/5; rr=r if k%2==0 else r*0.45
        pts.append(bm.verts.new((rr*math.cos(a),rr*math.sin(a),0)))
    f=bm.faces.new(pts)
    for v in bm.verts:
        if v.co.z==0 and False: pass
    me=bpy.data.meshes.new("star"); bm.to_mesh(me)
    o=bpy.data.objects.new("Star",me); bpy.context.collection.objects.link(o)
    sol=o.modifiers.new("s","SOLIDIFY"); sol.thickness=0.025
    o.location=loc; o.data.materials.append(M_STAR); parts.append(o)
def moon(loc,r=0.07,rot=0):
    import math
    bm=bmesh.new(); c=0.35*r; rad=0.82*r; pts=[]
    for k in range(15):
        a=math.radians(50+k*(260/14)); pts.append((r*math.cos(a),r*math.sin(a)))
    a2=math.atan2(-0.766*r,0.643*r-c); a1=math.atan2(0.766*r,0.643*r-c)
    # inner arc from P2 (bottom) through left back to P1 (top) - going clockwise via pi
    span=(a2%(2*math.pi))-a1
    for k in range(1,14):
        a=(a2%(2*math.pi))-k*span/14; pts.append((c+rad*math.cos(a),rad*math.sin(a)))
    vs=[bm.verts.new((x,y,0)) for x,y in pts]
    es=[bm.edges.new((vs[i],vs[(i+1)%len(vs)])) for i in range(len(vs))]
    bmesh.ops.triangle_fill(bm,use_beauty=True,use_dissolve=False,edges=es)
    me=bpy.data.meshes.new("moon"); bm.to_mesh(me)
    o=bpy.data.objects.new("Moon",me); bpy.context.collection.objects.link(o)
    sol=o.modifiers.new("s","SOLIDIFY"); sol.thickness=0.025
    o.location=loc; o.rotation_euler=(0,0,rot); o.data.materials.append(M_STAR); parts.append(o)
zt=0.725
for (x,y) in [(-0.35,-0.15),(0.05,-0.12),(-0.05,-0.6),(0.38,-0.75)]: star((x,y,zt))
for (x,y,r) in [(0.38,-0.2,0.5),(-0.38,-0.8,2.6)]: moon((x,y,zt),0.095,r)
# join
bpy.ops.object.select_all(action='DESELECT')
for o in parts: o.select_set(True)
bpy.context.view_layer.objects.active=parts[0]
bpy.ops.object.convert(target='MESH'); bpy.ops.object.join()
bed=bpy.context.object; bed.name="SM_BedBoss"
bpy.ops.object.origin_set(type='ORIGIN_CURSOR')
bpy.ops.wm.save_as_mainfile(filepath="/tmp/bed/bed.blend")
print("TRIS",sum(len(p.vertices)-2 for p in bed.data.polygons))
