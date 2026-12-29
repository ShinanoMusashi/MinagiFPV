"""Import the nine in-engine preview frames used on the weather page."""
import unreal as u
from pathlib import Path
root=Path(u.Paths.convert_relative_path_to_full(u.Paths.project_dir()))
name='T_WeatherViews'
asset='/Game/Textures/'+name
job=u.AssetImportTask()
for key,value in dict(filename=str(root/'Tools/Weather'/f'{name}.png'),destination_path='/Game/Textures',
    destination_name=name,automated=True,replace_existing=True,save=True,factory=u.TextureFactory()).items():
    job.set_editor_property(key,value)
u.AssetToolsHelpers.get_asset_tools().import_asset_tasks([job])
tex=u.load_asset(asset)
assert tex
for key,value in dict(srgb=True,never_stream=True,mip_gen_settings=u.TextureMipGenSettings.TMGS_NO_MIPMAPS,
    compression_settings=u.TextureCompressionSettings.TC_EDITOR_ICON).items():
    tex.set_editor_property(key,value)
assert u.EditorAssetLibrary.save_loaded_asset(tex,False)
u.log('WEATHER ATLAS '+tex.get_path_name())

