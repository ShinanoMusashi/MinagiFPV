import unreal as u
from pathlib import Path
base=Path(u.Paths.convert_relative_path_to_full(u.Paths.project_dir()))
with (base/'Proof/api.txt').open('w')as f:
 for k in ['CustomMaterialOutputType','BlendableLocation','MaterialExpressionSceneTexture','SceneTextureId','MaterialExpressionTextureSampleParameter2D','MaterialExpressionCustom','MaterialEditingLibrary','MaterialExpressionScreenPosition','MaterialExpressionTextureObjectParameter','MaterialExpressionCameraVectorWS','MaterialExpressionWorldPosition','CustomInput','MaterialExpressionVertexColor','MaterialExpressionTime','MaterialExpressionSceneTexelSize','MaterialExpressionTextureCoordinate','MaterialProperty','MaterialShadingModel','TextureFactory']:
    t=getattr(u,k,None)
    print(k,str(t),file=f)
    if t and 'Expression' not in k:print([s for s in dir(t)if s[0]!='_'],file=f)
 print('ready',file=f)
u.log('FPV API checked')
