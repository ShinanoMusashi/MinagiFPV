"""UE commandlet. Import only the three separately credited photographs in this release."""
import unreal as u
from pathlib import Path
root=Path(u.Paths.convert_relative_path_to_full(u.Paths.project_dir()))
lib=u.EditorAssetLibrary
at=u.AssetToolsHelpers.get_asset_tools()
for tag in ['Gaia','Luna','Squall']:
    name='T_'+tag
    target='/Game/Textures/'+name
    if not lib.does_asset_exist(target):
        task=u.AssetImportTask()
        for key,value in dict(filename=str(root/'Tools/Weather'/f'{tag}.png'),destination_path='/Game/Textures',destination_name=name,
            replace_existing=False,automated=True,save=True,factory=u.TextureFactory()).items():
            task.set_editor_property(key,value)
        at.import_asset_tasks([task])
    if not lib.does_asset_exist(target) and lib.does_asset_exist('/Game/Textures/'+tag):
        assert lib.rename_asset('/Game/Textures/'+tag,target)
    tex=u.load_asset(target)
    assert tex,name
    for prop,val in dict(srgb=True,max_texture_size=4096,never_stream=True,address_y=u.TextureAddress.TA_CLAMP).items():
        tex.set_editor_property(prop,val)
    assert lib.save_loaded_asset(tex,False),name
    u.log('WEATHER TEXTURE '+tex.get_path_name())
