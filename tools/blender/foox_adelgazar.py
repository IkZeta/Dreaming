import bpy, numpy as np, math, sys
SX,SZ,STR=[float(a) for a in sys.argv[sys.argv.index('--')+1:]]
bpy.ops.wm.read_factory_settings(use_empty=True)
bpy.ops.import_scene.fbx(filepath="/tmp/foox/foox_v3.fbx")
o=[o for o in bpy.data.objects if o.type=='MESH'][0]
bpy.context.view_layer.objects.active=o; o.select_set(True)
bpy.ops.object.transform_apply(location=True,rotation=True,scale=True)
me=o.data; n=len(me.vertices)
co=np.empty(n*3); me.vertices.foreach_get("co",co); co=co.reshape(-1,3)
y=co[:,1]
# body window: smooth bump from -0.22 to 0.22 peaking at 0
def bump(y,a,b):
    t=np.clip((y-a)/(b-a),0,1); return np.sin(np.pi*t)**2
w=bump(y,-0.36,0.22)
hd=np.sqrt((co[:,1]+0.30)**2+(co[:,2]-0.40)**2)
w*=np.clip((hd-0.14)/0.10,0,1)
ear=(co[:,1]<-0.05)&(co[:,2]>0.42)
w[ear]*=np.clip((0.50-co[ear,2])/0.08,0,1)
zc=0.20
co[:,0]*=1-(1-SX)*w
co[:,2]=zc+(co[:,2]-zc)*(1-(1-SZ)*w)
# keep belly off ground: then lift min to 0 later
# stretch body along y
yy=y.copy(); a,b=-0.18,0.22
ext=np.clip((yy-a)/(b-a),0,1)*(b-a)*STR
co[:,1]=yy+ext
co[:,2]-=co[:,2].min()
me.vertices.foreach_set("co",co.ravel()); me.update()
o.name="SK_Foox_mesh"
bpy.ops.wm.save_as_mainfile(filepath="/tmp/foox/foox_slim.blend")
print("dims",[round(d,3) for d in o.dimensions])
