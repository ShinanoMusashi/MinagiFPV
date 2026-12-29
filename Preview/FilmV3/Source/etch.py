"""The drawing & plaster study are produced in the Unreal camera, from its G-buffer."""
import unreal as u
from pathlib import Path
root=Path(u.Paths.convert_relative_path_to_full(u.Paths.project_dir()))
assert (root/'.minagi-assembly').is_file()
code=(root/'../../Preview/FilmV3/Source/Etch.ush').read_text()
edit=u.MaterialEditingLibrary;lib=u.EditorAssetLibrary
path='/Game/Studies/M_Etch'
mat=lib.load_asset(path) if lib.does_asset_exist(path) else u.AssetToolsHelpers.get_asset_tools().create_asset('M_Etch','/Game/Studies',u.Material,u.MaterialFactoryNew())
edit.delete_all_material_expressions(mat)
mat.set_editor_property('material_domain',u.MaterialDomain.MD_POST_PROCESS)
mat.set_editor_property('blendable_location',u.BlendableLocation.BL_SCENE_COLOR_AFTER_TONEMAPPING)
def props(v,**kwargs):
    for k,x in kwargs.items():v.set_editor_property(k,x)
    return v
def node(name,x,y,**options):
    return props(edit.create_material_expression(mat,getattr(u,'MaterialExpression'+name),x,y),**options)
inputs={k:node('SceneTexture',-1340,row*235,scene_texture_id=getattr(u.SceneTextureId,'PPI_'+s)) for row,(k,s) in enumerate([('Tone','POST_PROCESS_INPUT0'),('ZIn','SCENE_DEPTH'),('NIn','WORLD_NORMAL'),('BaseIn','BASE_COLOR')])}
inputs['Nib']=node('ScalarParameter',-1120,-286,parameter_name='Nib',default_value=0.)
q=node('Custom',-470,112,description='Minagi / Depth drawing',code=code,inputs=[props(u.CustomInput(),input_name=k) for k in inputs],output_type=u.CustomMaterialOutputType.CMOT_FLOAT3)
for key,p in inputs.items():assert edit.connect_material_expressions(p,'',q,key)
assert edit.connect_material_property(q,'',u.MaterialProperty.MP_EMISSIVE_COLOR)
assert lib.save_loaded_asset(mat,False)
u.log('STUDY '+mat.get_path_name())
