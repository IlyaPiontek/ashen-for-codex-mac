"""ASHEN Studio hook, executed offline in the existing Blender worker only."""
import bpy, hashlib, math
import numpy as np
from mathutils import Vector

def load(s,root,actors,fps):
    # glTF uses metres, Y up. The glTF importer performs the only basis change.
    s.render.fps=fps
    for i,a in enumerate(actors):
        path=root/f'actor{i}.glb'
        if hashlib.sha256(path.read_bytes()).hexdigest()!=a['rigHash']:
            raise ValueError('Actor snapshot differs from the verified rig')
        before=set(s.objects)
        bpy.ops.import_scene.gltf(filepath=str(path),import_pack_images=True,disable_bone_shape=True)
        new=set(s.objects)-before
        if not any(o.type=='ARMATURE' for o in new):
            raise ValueError('No armature after import')
        for o in new:
            if o.type not in ('ARMATURE','EMPTY','MESH'): raise ValueError('Unexpected actor object')
            o['actorIndex']=i
            if o.type=='MESH':
                if not o.data.polygons: raise ValueError('Empty actor surface')
                for t in o.data.loop_triangles:
                    if not math.isfinite(t.area): raise ValueError('Invalid actor surface')
        bpy.context.view_layer.update()

def animate(scene,actors):
    for i,a in enumerate(actors):
        items=[o for o in scene.objects if o.get('actorIndex')==i]
        # One parent for the whole imported hierarchy, including meshes at scene level.
        pivot=bpy.data.objects.new('placement_'+a['id'],None)
        scene.collection.objects.link(pivot)
        pivot.location=Vector(a['at'])*.001
        pivot.rotation_euler.z=math.radians(a.get('yaw',0))
        changed=set(); found=set()
        for o in items:
            if not o.parent:o.parent=pivot
            keys=getattr(o.data,'shape_keys',None)
            for owner in [o,keys]:
                ad=getattr(owner,'animation_data',None)
                if ad is None or not ad.action or ad.action in changed:continue
                action=ad.action; changed.add(action)
                # Source seconds start at zero. Studio's first exposed frame is 1.
                delta=1.-a.get('start',0)*scene.render.fps
                for layer in action.layers:
                    for strip in layer.strips:
                        for bag in strip.channelbags:
                            for fc in bag.fcurves:
                                for k in fc.keyframe_points:
                                    k.co.x+=delta
                                    k.handle_left.x+=delta
                                    k.handle_right.x+=delta
                                fc.update()
            if keys:
                for name,points in a.get('controls',{}).items():
                    key=keys.key_blocks.get(name)
                    if key is None:continue
                    found.add(name)
                    for frame,value in points:
                        key.value=value
                        key.keyframe_insert('value',frame=frame+1)
                    ad=keys.animation_data
                    path=key.path_from_id('value')
                    for layer in ad.action.layers:
                        for strip in layer.strips:
                            for bag in strip.channelbags:
                                for fc in bag.fcurves:
                                    if fc.data_path==path:
                                        for point in fc.keyframe_points:point.interpolation='LINEAR'
                                        fc.update()
        if found!=set(a.get('controls',{})):raise ValueError('Facial control missing after import')
        if not changed:raise ValueError('No animation after import')

def sample(scene,dg,actors,frame):
    results=[]
    for i,a in enumerate(actors):
        lo=[math.inf]*3;hi=[-math.inf]*3
        bones={}; weights={};contacts={}
        for ob in scene.objects:
            if ob.get('actorIndex')!=i:continue
            o=ob.evaluated_get(dg)
            if o.type=='ARMATURE':
                for role,bone in a['jointMap'].items():
                    b=o.pose.bones.get(bone)
                    if b:
                        m=o.matrix_world@b.matrix
                        bones[role]=[list(m.translation),list(m.to_quaternion())]
                continue
            if o.type!='MESH' or ob.hide_render or all(c.hide_render for c in ob.users_collection):continue
            if ob.data.shape_keys:
                for key in ob.data.shape_keys.key_blocks[1:]:
                    weights[key.name]=key.value
            # Exclude importer bone widgets. Measure deformed vertices, not
            # the rigid bounding box of an unposed garment.
            coords=np.empty(len(o.data.vertices)*3,dtype=np.float32)
            o.data.vertices.foreach_get('co',coords)
            mat=np.array(o.matrix_world,dtype=np.float32)
            vertices=coords.reshape(-1,3)@mat[:3,:3].T+mat[:3,3]
            if not np.isfinite(vertices).all():raise ValueError('Non-finite skinned vertex')
            lo=np.minimum(lo,vertices.min(0)).tolist()
            hi=np.maximum(hi,vertices.max(0)).tolist()
        if 'head' not in bones or not all(math.isfinite(x) for x in lo+hi+list(weights.values())):
            raise ValueError(f'Frame {frame-1} has invalid bounds or missing head')
        for item in a.get('plants',[]):
            if item['first']<=frame-1<=item['last']:
                bone=bones[item['joint']]
                drift=(Vector(bone[0])-Vector(item['target'])).length
                contacts[item['joint']]=drift
                if drift>item['tolerance']:raise ValueError(f'Planted foot drift at {frame-1}: {drift} m')
        results.append(dict(id=a['id'],bounds=[lo,hi],bones=bones,morphs=weights,contactError=contacts))
    return results
