import unreal, json
A='/Game/StoneGolem/Animations/'; L=unreal.EditorAssetLibrary; out={}
opt=unreal.AnimPoseEvaluationOptions(); mesh=unreal.load_asset('/Game/StoneGolem/Mesh/SKM_StoneGolem'); opt.set_editor_property('optional_skeletal_mesh',mesh)
b=mesh.get_bounds(); unreal.log('EM golem bounds %s %s'%(b.origin,b.box_extent))
E=unreal.AnimPoseExtensions; W=unreal.AnimPoseSpaces.WORLD
for p in L.list_assets(A):
    s=unreal.load_asset(p.split('.')[0])
    if not isinstance(s,unreal.AnimSequence): continue
    n=s.get_name().replace('AS_StoneGolem_',''); d=s.get_play_length(); N=int(d*30)+1; r=[];t=[]
    for i in range(N):
        po=E.get_anim_pose_at_time(s,min(i/30,d),opt); names=[str(x) for x in E.get_bone_names(po)] if i==0 else names
        if i==0 and n=='idle1': unreal.log('EM bones '+' '.join(names))
        a=E.get_bone_pose(po,names[0],W).translation; w=E.get_bone_pose(po,'Weapon_r',W); q=w.rotation; k=w.translation
        v=lambda ax:[round(c,3) for c in q.rotate_vector(ax).to_tuple()]
        r.append([round(a.x,1),round(a.y,1),round(a.z,1)]); t.append([round(k.x,1),round(k.y,1),round(k.z,1)]+v(unreal.Vector(0,0,1))+v(unreal.Vector(0,1,0))+v(unreal.Vector(1,0,0)))
    out[n]={'d':d,'root':r,'w':t}
hm=unreal.load_asset('/Game/StoneGolem/Mesh/SM_StoneGolem_Hammer').get_bounds(); unreal.log('EM hammer %s %s'%(hm.origin,hm.box_extent))
json.dump(out,open('D:/fable-effect/maximum-quality/unreal/Export/data/golem_probe.json','w'))
for q in ['Basic/NS_SlashTrail_Basic','Basic/NS_SlashTrail_Basic_Loop','Fire/NS_SlashTrail_Fire','Basic/NS_Hit_Basic_Once']:
    ns=unreal.load_asset('/Game/SlashTrail_SoftTofu/Niagara/'+q); b=ns.get_editor_property('fixed_bounds'); unreal.log('EM ns %s %s'%(q,b))
    try:
        for x in unreal.NiagaraFunctionLibrary.get_all_user_parameters(ns): unreal.log('EM   '+str(x))
    except Exception as e: unreal.log('EM  noparam %s'%e)
unreal.log('EM done')
