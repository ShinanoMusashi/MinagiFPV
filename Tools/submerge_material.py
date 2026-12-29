"""Build the freshwater optics and bottom from source. No video or capture plates."""
from pathlib import Path
import unreal as u

src = Path(u.Paths.convert_relative_path_to_full(u.Paths.project_dir())) / 'Tools' / 'Climate'
library = u.MaterialEditingLibrary

# Reuse the actual lake generator without touching unrelated assets.
gen = (src.parent / 'materials.py').read_text()
lake = gen[:gen.index('\nweather_extras()')] + '\n' + gen[gen.index("material('M_Lake',"):gen.index("material('M_Link',")]
exec(compile(lake,'materials.py','exec'),{'__name__':'minagi_lake_generator'})



def make(name):
    path = '/Game/Materials/' + name
    if u.EditorAssetLibrary.does_asset_exist(path):
        mat = u.load_asset(path)
    else:
        mat = u.AssetToolsHelpers.get_asset_tools().create_asset(
            name, '/Game/Materials', u.Material, u.MaterialFactoryNew())
    library.delete_all_material_expressions(mat)
    return mat


def node(kind, x, y, **attrs):
    n = library.create_material_expression(mat, getattr(u, 'MaterialExpression' + kind), x, y)
    for key, value in attrs.items():
        n.set_editor_property(key, value)
    return n


def save(shader_file, inputs, params):
    for i, name in enumerate(params):
        inputs[name] = node('VectorParameter', -1060, -100+i*200,
                            parameter_name=name, default_value=u.LinearColor(0, 0, 1, 0))
    pins = []
    for name in inputs:
        pin = u.CustomInput()
        pin.set_editor_property('input_name', name)
        pins.append(pin)
    shader = node('Custom', -420, 0, inputs=pins, code=(src / shader_file).read_text(),
                  output_type=u.CustomMaterialOutputType.CMOT_FLOAT3,
                  description='Minagi / ' + shader_file)
    for name, expr in inputs.items():
        assert library.connect_material_expressions(expr, '', shader, name)
    assert library.connect_material_property(shader, '', u.MaterialProperty.MP_EMISSIVE_COLOR)
    if '-nullrhi' not in u.SystemLibrary.get_command_line().lower():
        library.recompile_material(mat)
    assert u.EditorAssetLibrary.save_loaded_asset(mat, False)
    u.log('Minagi freshwater material saved ' + mat.get_name())


mat = make('M_Submerge')
mat.set_editor_property('material_domain', u.MaterialDomain.MD_POST_PROCESS)
mat.set_editor_property('blendable_location', u.BlendableLocation.BL_SCENE_COLOR_AFTER_TONEMAPPING)
# Depth and scene colour must sample the same rays, before the FPV link
# applies its independent barrel distortion and chroma subsampling.
mat.set_editor_property('blendable_priority', -10)
save('Submerge.ush', {
    'Image': node('SceneTexture', -1060, -500, scene_texture_id=u.SceneTextureId.PPI_POST_PROCESS_INPUT0),
    'ZBuffer': node('SceneTexture', -1060, -300, scene_texture_id=u.SceneTextureId.PPI_SCENE_DEPTH)
}, ('Dive', 'Pool', 'LensMetres', 'LookDir', 'RightDir', 'UpDir', 'Entry', 'TrailAxis'))

mat = make('M_Lakebed')
mat.set_editor_property('two_sided', True)
mat.set_editor_property('shading_model', u.MaterialShadingModel.MSM_UNLIT)
save('Lakebed.ush', {
    'Point': node('WorldPosition', -1060, -1170),
    'NormalWS': node('PixelNormalWS', -1060, -955),
    'Pigment': node('VertexColor', -1060, -730),
    'Gravel': node('TextureObject', -1060, -510, texture=u.load_asset('/Game/Textures/T_Stone')),
    'Mottle': node('TextureObject', -1060, -296, texture=u.load_asset('/Game/Textures/T_Wake'))
}, ('Hour', 'Season', 'Solar'))


# The air-side Snell approximation used to lift the *actual vertices* of
# shoreline stones even when viewed from below. Ease out before entry so
# underwater render positions match the surveyed CPU collision heights.
old = 'return float3(float2(drift*.51,wave*.86)*useWarp,depth*(1.-ratio));'
new = 'return smoothstep(3.,23.,Camera.z)*float3(float2(drift*.51,wave*.86)*useWarp,depth*(1.-ratio));'
for name in ('M_StoneBed', 'M_Shale', 'M_Bed', 'M_Reef', 'M_Stone'):
    mat = u.load_asset('/Game/Materials/' + name)
    candidates = [n for n in u.ObjectIterator(u.MaterialExpressionCustom)
                  if n.get_outer() == mat and 'ratio=.750' in n.get_editor_property('code')]
    assert len(candidates) == 1, (name, candidates)
    custom = candidates[0]
    code = custom.get_editor_property('code')
    if old in code:
        custom.set_editor_property('code', code.replace(old, new))
        if '-nullrhi' not in u.SystemLibrary.get_command_line().lower():
            library.recompile_material(mat)
        assert u.EditorAssetLibrary.save_loaded_asset(mat, False)
    assert new in custom.get_editor_property('code')
    u.log('Minagi freshwater refraction ' + name)
