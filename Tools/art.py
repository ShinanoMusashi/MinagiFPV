from pathlib import Path
import unreal as u
folder=Path(u.Paths.convert_relative_path_to_full(u.Paths.project_dir()))/'Tools'
for module in ('import_assets','materials'):
    exec(compile((folder/(module+'.py')).read_text(),module+'.py','exec'),{})
