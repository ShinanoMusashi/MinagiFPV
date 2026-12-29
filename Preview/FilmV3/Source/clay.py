"""Build neutral UE study materials in /Game/Studies only.
Keep the underlying opacity masks and vertex animation of the actual vegetation.
"""
import unreal as u
from pathlib import Path
root=Path(u.Paths.convert_relative_path_to_full(u.Paths.project_dir()))
assert (root/'.minagi-assembly').is_file()
lib=u.EditorAssetLibrary
ed=u.MaterialEditingLibrary
at=u.AssetToolsHelpers.get_asset_tools()
def prop(node,k):
    assert ed.connect_material_property(node,'',getattr(u.MaterialProperty,'MP_'+k)),k
def node(k,x,y,**params):
    r=ed.create_material_expression(mat,getattr(u,'MaterialExpression'+k),x,y)
    for k,v in params.items():r.set_editor_property(k,v)
    return r
def c(rgb,y):
    return node('Constant3Vector',-390,y,constant=u.LinearColor(*rgb,1.))
def make(name,copy,lit):
    global mat
    dest='/Game/Studies/M_'+name
    if lib.does_asset_exist(dest):
        mat=lib.load_asset(dest)
        if not copy:ed.delete_all_material_expressions(mat)
    elif copy:mat=lib.duplicate_asset('/Game/Materials/M_'+name,dest)
    else:mat=at.create_asset('M_'+name,'/Game/Studies',u.Material,u.MaterialFactoryNew())
    assert mat, name
    mat.set_editor_property('two_sided',True)
    mat.set_editor_property('shading_model',u.MaterialShadingModel.MSM_DEFAULT_LIT if lit else u.MaterialShadingModel.MSM_UNLIT)
def save():
    assert lib.save_loaded_asset(mat,False)
    u.log('STUDY '+mat.get_path_name())
for name in ['Plaster','Leaf','Grove','Vine','Spray','Sward','Far','Range','ReflectionLeaf']:
    make(name,name not in ('Plaster','Leaf'),True)
    leaf=name not in ('Plaster','Range')
    # Model photography with a faint warm key and a cool fill. No colour texture.
    prop(c((.71,.702,.662) if not leaf else (.585,.607,.602),-212),'BASE_COLOR')
    prop(c((.059,.064,.071) if not leaf else (.048,.052,.055),-56),'EMISSIVE_COLOR')
    prop(node('Constant',-385,145,r=.82),'ROUGHNESS')
    prop(node('Constant',-385,225,r=.21),'SPECULAR')
    prop(c((0.,0.,1.),322),'NORMAL')
    save()
for name,rgb in [('Backdrop',(.95,1.01,1.08)),('Resin',(.46,.548,.594)),('WaterTint',(.056,.185,.199)),('Horizon',(.53,.72,.78))]:
    make(name,False,False)
    if name in ('Backdrop','Horizon'):mat.set_editor_property('is_sky',True)
    prop(c(rgb,-170),'EMISSIVE_COLOR')
    save()
make('Glaze',False,False)
mat.set_editor_property('blend_mode',u.BlendMode.BLEND_TRANSLUCENT)
prop(c((.40,.47,.48),-85),'EMISSIVE_COLOR')
prop(node('Constant',-250,145,r=.26),'OPACITY')
save()
