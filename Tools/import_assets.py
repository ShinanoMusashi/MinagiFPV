"""Run with UE's Python commandlet. Only imports the textures owned by MinagiFPV."""
import unreal as u,json
from pathlib import Path
root=Path(u.Paths.convert_relative_path_to_full(u.Paths.project_dir()))
at=u.AssetToolsHelpers.get_asset_tools(); lib=u.EditorAssetLibrary
texdir='/Game/Textures'
items=[]
for path in sorted((root/'Tools/Textures').glob('*.png')):
    name='T_'+path.stem
    replace=('-redraw='+path.stem.lower()+' ') in (u.SystemLibrary.get_command_line().lower()+' ')
    if lib.does_asset_exist(texdir+'/'+name) and not replace: continue
    t=u.AssetImportTask()
    t.set_editor_property('automated',True);t.set_editor_property('save',True)
    t.set_editor_property('filename',str(path));t.set_editor_property('destination_path',texdir)
    t.set_editor_property('destination_name',name);t.set_editor_property('replace_existing',replace)
    t.set_editor_property('factory',u.TextureFactory())
    items.append(t)
if items: at.import_asset_tasks(items)
report={}
for path in sorted((root/'Tools/Textures').glob('*.png')):
    name='T_'+path.stem
    tex=u.load_asset(texdir+'/'+name)
    if not tex:
        tex=u.load_asset(texdir+'/'+path.stem)
        if tex: assert lib.rename_asset(texdir+'/'+path.stem,texdir+'/'+name)
    if not tex:raise RuntimeError(path.name)
    if path.stem.startswith(('Rid','Scan')) or path.stem=='Sand':
        tex.set_editor_property('address_x',u.TextureAddress.TA_CLAMP)
        tex.set_editor_property('address_y',u.TextureAddress.TA_CLAMP)
        tex.set_editor_property('never_stream',True)
        tex.set_editor_property('max_texture_size',8192)
    if path.stem=='ReliefRain':
        tex.set_editor_property('never_stream',True)
    if path.stem=='Sky':
        tex.set_editor_property('address_y',u.TextureAddress.TA_CLAMP)
        tex.set_editor_property('never_stream',True)
    if path.stem.startswith('Relief'):
        tex.set_editor_property('compression_settings',u.TextureCompressionSettings.TC_MASKS)
        tex.set_editor_property('srgb',False)
    else:
        if path.stem in ('Clump','Sprig','Crown','Ivy'):
            tex.set_editor_property('never_stream',True)
            tex.set_editor_property('address_x',u.TextureAddress.TA_CLAMP)
            tex.set_editor_property('address_y',u.TextureAddress.TA_CLAMP)
            tex.set_editor_property('do_scale_mips_for_alpha_coverage',True)
            tex.set_editor_property('alpha_coverage_thresholds',u.Vector4(0.,0.,0.,.35))
        tex.set_editor_property('srgb',True)
    lib.save_loaded_asset(tex)
    report[name]=tex.get_path_name()
(root/'Proof/import.json').write_text(json.dumps(report,indent=1))
u.log('Minagi imported '+str(len(report)))
