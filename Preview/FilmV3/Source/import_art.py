"""Run by Unreal Python in the video copy after artwork.py and panels.py."""
from pathlib import Path
import unreal as u
root=Path(u.Paths.convert_relative_path_to_full(u.Paths.project_dir()))
assert (root/'.minagi-assembly').is_file()
at=u.AssetToolsHelpers.get_asset_tools()
lib=u.EditorAssetLibrary
for src in sorted((root/'Art').glob('Aki*.png')):
    key='T_'+src.stem
    path='/Game/Textures/'+key
    if not lib.does_asset_exist(path):
        task=u.AssetImportTask()
        for k,v in dict(filename=str(src),destination_path='/Game/Textures',destination_name=key,automated=True,save=True,replace_existing=False,factory=u.TextureFactory()).items():
            task.set_editor_property(k,v)
        at.import_asset_tasks([task])
        if not lib.does_asset_exist(path):
            assert lib.rename_asset('/Game/Textures/'+src.stem,path)
    tex=lib.load_asset(path)
    for k,v in dict(address_x=u.TextureAddress.TA_CLAMP,address_y=u.TextureAddress.TA_CLAMP,srgb=True,never_stream=True).items():
        tex.set_editor_property(k,v)
    assert lib.save_loaded_asset(tex,False)
    u.log('Minagi R6 print '+tex.get_path_name())
