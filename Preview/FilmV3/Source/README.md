# 水凪駅 III · 录制与合成

当前成片已在上一级目录。以下命令从 `Minagi/FPV02` 执行。本机使用 macOS、UE 5.9、Xcode 和 Metal 工具链、Blender、Python 3.12、NumPy、Pillow、FFmpeg 与 ffprobe、Node.js。影片里的中文和拉丁字体来自本机系统字体。

## 画报和起镜

候车室墙面上的三个薄玻璃面在游戏网格中使用了不透明的青绿色材质。贴图加载完成后它仍然挡住纸面。为避免另加透明面带来排序或闪烁，游戏副本把纸面和图文合成在这六个三角形上。游戏近景使用了烘焙结果，画框玻璃没有独立的折射或动态反光。原 Blender 站房中的玻璃和图文仍是分层的。

1. [artwork.py](artwork.py) 从 `../Nakai_R6/Minagi_Stillness_Station.blend` 里读取三个画框的局部坐标。用正交相机分别烘焙文字、图案、旧纸和污斑，按玻璃尺寸设置像素宽高比。[原图与坐标](Assets/Art/)和[已导入的 UE 贴图](Assets/Textures/)都在这里。UE 纹理导入脚本为 [import_art.py](import_art.py)。
2. [panels.py](panels.py) 从正式工程只读加载 Minagi.bin 和 Minagi.sun，单独分配三幅图的 UV 和材质。保留原顶点位置、法线、三角形顺序中的绕向、遮蔽数据和碰撞标记。新流只写入 `Proof/FlightCut3/Content/Flight`。面数仍为 9,493,073。画报所在分组从原 512 个中拆出 3 组。
3. [paths.py](paths.py) 把原有入镜轨迹沿初始切线向前延长 120 个模拟步，等速度与姿态稳定后再开始取片。[edit.py](edit.py) 和 [finish.py](finish.py) 分别剔除头 120 帧和每声道头 96,000 个样点。标题固定位置淡入。第一秒每帧最大横滚变化从 1.322° 降至 0.015°，最大俯仰变化从 0.762° 降至 0.006°。
4. [steady.py](steady.py) 在最终 MP4 的第 9–60 帧估算鸟居横梁红色区域的质心，做独立的画面检查。淡入期间测量受曝光和编码影响，以遥测为准。第二、三版从站台起飞到寺灯的两趟飞行共 6,840 帧，位置、朝向、速度、天气和碰撞一致。

## 片尾的五次拍摄

[WeatherTrip.inl](WeatherTrip.inl) 中单独保留机位类型 7。它只用于片尾，禁用飞行仪表、旋翼和气流。五层按完全相同的 60 Hz 样条位置、旋转和视场录制，源画面 3840 × 2160。录制时在管道里做 Lanczos 缩小并保存 1920 × 1080、4:4:4 中间片，减少细线闪烁和磁盘占用。

| 机位 | 录制帧区间，右端不含 | 渲染方式 |
| --- | --- | --- |
| ink | 0–195 | [Etch.ush](Etch.ush) 计算相邻深度、法线转折和遮蔽，用纸色和深青线条显示实际几何。 |
| clay | 114–360 | [Study.inl](Study.inl) 替换为白模材质，保留叶片镂空和枝叶运动。画面按局部深度补接触阴影。 |
| color | 240–540 | 取 UE 材质底色，保留无光照代理和透明对象的显示。底色中含少量来自原材质的烘焙明暗。 |
| lit | 420–705 | 恢复晴天早晨的光照、树影和湖面反射。 |
| finish | 585–960 | 同机位的黄昏环境，轻调暗部。最后让标记退出画面。 |

[clay.py](clay.py) 与 [etch.py](etch.py) 生成的材质已经存在 [Assets/Studies](Assets/Studies/) 中。[assembly.py](assembly.py) 校验重叠区间的相机，按同帧号合成，不对静帧做缩放或移动来模拟退镜。[soundscape.py](soundscape.py) 将 OpenAI Sound 生成的铅笔拟音混入此机位的湖水、风和鸟鸣。正片沿用原有的 132 秒项目配乐。详见[署名](../Credits.txt)。

## 重飞与校验

```sh
Preview/FilmV3/Replay.command --build
Preview/FilmV3/Replay.command --check
cd Preview/FilmV3/Source
python3.12 -B verify.py
```

播放副本缺失时，启动脚本会在 `Proof/FlightCut3` 用 APFS 克隆正式工程并安装三版画报、分解材质和回放分支。游戏内重飞使用 [Live.csv](Live.csv)，只包含 53 秒和 61 秒两趟飞行。脚本左、右键切换两趟，Esc 退出。没有用真实遥控器手飞。可用 [Play.command](../Play.command) 在同一副本里自己操作。

[verify.py](verify.py) 检查旧影片哈希、正式工程 247 个文件、两个版本的飞行状态、五个机位、各片完整解码、时间戳、音量、可选字幕、章节、画报和页面交互逻辑。成片和独立分解段以 320 × 180 的亮度帧摘要逐帧对照。页面测试用 Node.js 模拟播放时钟。复核依赖原有的第二版工程与本版留存的录制数据，结果在 [Verification.json](../Verification.json)。

## 重新剪辑

本次保留了 `Proof/FlightCut3/Proof/F_*` 里的压缩源片和遥测。6 秒菜单沿用 `Proof/Film026/Proof/F_desk`。其余剪辑缓存可以重建。在本机的 `FPV02` 根目录执行以下命令将重新导出第三版，若想保留当前第三版，请先复制到别处。

```sh
cd Preview/FilmV3/Source
python3.12 -B score.py
python3.12 -B edit.py
python3.12 -B assembly.py
python3.12 -B finish.py
python3.12 -B prints.py
python3.12 -B trace.py
python3.12 -B verify.py
```

若要从引擎重录，先运行 `Replay.command --build`。在 Source 中用不重复的标签，例如 `python3.12 -B -u take.py New 1 open run runalt home homealt --width 1920` 和 `python3.12 -B -u take.py New 1 ink clay color lit finish --width 3840`。录制器拒绝覆盖同名目录。默认剪辑读取 F 标签。切换到另一批素材时需要在 score.py 的 take 函数中选对应标签，并使用干净的剪辑缓存。原有的 V2、正式游戏与 Blender 工程独立保留。
