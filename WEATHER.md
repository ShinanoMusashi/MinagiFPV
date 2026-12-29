# 水凪站 · 天气与时间 02.6

[从地面起飞](Start60.command)　·　[Zorro](StartRadio.command)　·　[看同机位与实拍](Preview/Weather/index.html)　·　[53 秒试飞](Preview/Weather/Weather.mp4)　·　[檐下雨声试听](Preview/Weather/UnderEaves.wav)　·　[帧时数据](Preview/Weather/timing.json)

## 先飞一趟

初次在 **晴天早晨** 打开，飞机停在候车室外、靠老电杆一侧的路面。机位编号为 **14**。视野里能看到左侧屋檐和右侧鸟居，地面待机时航程、飞行计时、旋翼和下洗都停止。ALT 约 1.7 米是相对湖面高度，REL 为零。

1. 用键鼠时按住 **Space** 从地面升起。用 Zorro 时按 **I** 检查四轴并接管。Normal 与 Sports 默认先收到底，其他轴回中。解锁后推油门，电机从地面开始提速。离地后参考 **HOVER** 微调。原有 CH5 加速、CH7 模式、CH8 复飞设置保留。02.7 默认松杆保留倾角。[固定翼与落水](Preview/Flight27/README.md) 也适用于各时段和天气。
2. 按 **Y** 换到雨天，沿门前路面低飞。再按 **2** 回到室内，听雨声变远，看残留水滴慢慢消退。按 **7** 看湖面雨圈和旋翼气流叠加。
3. 继续按 **Y** 到雪天。按 **3** 从水上看站房，按 **9** 看寺前，沿石阶慢慢抬升看屋檐。按 **O** 轮换时段。黄昏、夜晚会点亮两盏石灯。
4. 选晴夜，按 **8** 看老樟树周围的萤火，按 **2** 从门内看湖。**Home** 随时回到站台地面。**R** 返回当前选中的起点，**L** 直接进入湖上练习。

## 选择与保存

| 操作 | 结果 |
| --- | --- |
| **Y** | 晴天 → 雨天 → 雪天，时段不变 |
| **O**（字母） | 早晨 → 黄昏 → 夜晚，天气不变 |
| **Tab → 天气** 或 **反斜杠** | 点选九张实景缩略图之一，右侧可直接调滑杆 |
| **W / S、A / D** 或方向键 | 天气页中换行、改时间或调整当前参数 |
| **K** | 在菜单里保存天气、时段、细节和其他飞行偏好 |
| **H、F** | 分别开关仪表和图传滤镜。关闭图传后镜头雨滴与阳光眩光仍可独立工作 |
| **N、[、]** | 环境声开关与音量，涵盖雨声。天气页还有独立的雨声音量 |
| **Home** 或天气页「回到站台地面」 | 保留天色，重置到 14 号地面起点 |

雨雪密度、镜头雨滴、阳光眩光和萤火虫可调 0–150%，雨声音量可调 0–100%。前四项默认 100%，雨声默认 74%。把「雨雪密度」拉到零会停下落雨、雨圈和落雪，表面仍保留当前天气的湿润或覆雪。已有偏好文件可继续读取，新字段在手动保存后写入。不会替换你的手柄通道设置。风由「物理」页控制，选择天气不改变飞行器重量、推力或风力设定。

### 听雨声

[13 秒雨声试听](Preview/Weather/UnderEaves.wav)按游戏里同一段混音代码输出。开头在站台，约第 4 秒进入候车室，第 9 秒回到外面。只开雨声音轨，整段统一提升 7.3 dB 便于听出差别。游戏里会同时听到周围的环境声。

## 画面取舍与照片

- **雨天**　镜头有固定小水珠与顺重力滑动的水滴。折射在图传降质前完成，OSD 仍保持清晰。移动水滴按时间步积分，横滚、倒飞、加速不会把整层水滴重新定位。镜头进入候车室和寺庙的遮挡范围后水珠逐渐减少。地面与湖水共用一次反射采样，水洼依照坡度和高低分布。涟漪的叠加参考 [Sébastien Lagarde 的降雨材质研究](https://seblagarde.wordpress.com/2013/01/03/water-drop-2b-dynamic-rain-and-its-effects/)。雨声来自 [kvgarlic 的立体声实录](https://commons.wikimedia.org/wiki/File:Light_Rain_Distant_Thunder_July_5th_2016.wav)，循环约 41.3 秒。屋内听到的雨更轻、更闷，高度升高可听到地面雨声减弱。
- **雪天**　参考[雪景制作案例](https://80.lv/articles/creating-snowy-scenes-with-ue4-houdini)和[净琉璃寺雪中的石灯](https://commons.wikimedia.org/wiki/File:Joruri-ji_temple_stone_lantern_and_three-storied_pagoda_in_winter.jpg)。沿原网格上表面拟合两道鸟居横梁、屋顶、石灯、岩石和树杈的雪沿。石头和树杈只在朝上的表面承雪，边缘过渡到岩面或树皮的霜层。路面靠中间留出薄雪，木柱、檐底与门洞保留底色。镜头近处用较大的雪片，远处由树冠和山间雾层表现。降雪使用世界坐标和风场，随视角裁剪。
- **晴天**　延续清晨云天，按主光方向和视野换算太阳在镜头中的位置，多点采样判断树枝和屋檐遮挡，直视增强白光、星芒和镜片反光。参考 [Epic 泛光示例](https://dev.epicgames.com/documentation/unreal-engine/bloom-in-unreal-engine)。感到太亮时可调低「阳光眩光」。
- **黄昏**　对照[宫岛鸟居日落](https://commons.wikimedia.org/wiki/File:Itsukushima-jinja_torii_at_sunset,_Miyajima,_Japan,_20240816_1839_4178.jpg)，降低主光角度，增加阴影和暖色云层。云来自 [Sdkb 日落全景](https://commons.wikimedia.org/wiki/File:Ala_Moana_Beach_sunset_photosphere.jpg)的上半球。湖面反射天空、山和鸟居，亮斑由水面法线打散。雨雪黄昏会压低直射光。
- **夜晚**　月亮使用 [Crefollet 拍摄的月面](https://commons.wikimedia.org/wiki/File:Full_moon_on_night_sky.jpg)。月面纹理和边缘均取自原图，做曝光、取样和光晕处理。为方便 FPV 广角辨认，视直径做了艺术放大。夜空采用 [NASA / Goddard 的星图](https://svs.gsfc.nasa.gov/4851/)，加少量亮星。草丛萤火在晴夜较多，雨夜减少，雪天隐藏。暮色、夜间与雪天会减少或关闭夏季鸟蝉声。
- **灯火**　借鉴[《艾尔登法环》美术讲座](https://game.watch.impress.co.jp/docs/kikaku/1434499.html)中用天空和雾气区分空间层次的手法，以及 [Oni Shrine](https://80.lv/articles/001agt-environment-production-oni-shrine-breakdown)和[日式寺院昼夜布光](https://80.lv/articles/stylized-japanese-temple-environment-with-day-night-lighting-in-ue5)的局部照明。对照[奈良灯笼实拍](https://commons.wikimedia.org/wiki/File:Setsubun_Mantoro_Festival_20150203_11.jpg)做了灯芯、格栅和灯笠下的暖光。两盏局部光源加一盏很弱的门槛反弹光，主光负责场景投影。没有提取游戏模型或贴图。

[素材来源与许可](Content/Flight/WeatherCredits.txt)与工程一同保存。九张对照照片的作者、原始链接和授权在[对照页](Preview/Weather/index.html#photos)每张图下。游戏内画面都由这份 UE 工程渲染。

## 范围与性能

九种搭配即时切换。积雪和积水跟随天气预设，未模拟逐分钟堆积、融化、水流与车辙。积雪增加了可见厚度，碰撞仍跟随原建筑。遮雨使用站房和小寺的近似屋檐范围。路面水洼复用湖面反射，近景遮挡和灯光反弹是近似效果。镜头特效没有改变飞行操控。夜空构图按场景取景设定，未模拟真实日期和天文方位。

飞行中临时[重新采样天空光](https://dev.epicgames.com/documentation/en-us/unreal-engine/sky-lights-in-unreal-engine)会造成短暂停顿。场景在着色器就绪后预先采样九套天空光。每次切换只激活对应的一套。测试同时检查贴图、环境光亮度和冷暖，避免夜景沿用早晨的亮度。

<!-- measurements -->

本机 Apple M1 Max，UE 5.9 Mac Development / Metal，离屏输出 1440 × 810，内部渲染比例 90%，60 FPS 上限。飞行仪表、图传、真实混音器开启。帧率测试不读回截图，和 30 FPS 对照影片分开。

| 场景 | 帧数 | 平均 FPS | P95 帧时 | 最长一帧 | 超过 33.33 ms |
| --- | ---: | ---: | ---: | ---: | ---: |
| 全航线 | 3186 | 59.51 | 16.81 ms | 46.07 ms | 3 |
| 晴天 | 1212 | 59.82 | 16.75 ms | 25.24 ms | 0 |
| 雨天 | 1032 | 59.91 | 16.75 ms | 22.02 ms | 0 |
| 雪天 | 942 | 58.69 | 17.47 ms | 46.07 ms | 3 |
| 连续换景 | 396 | 58.58 | 17.53 ms | 41.73 ms | 1 |

航线涵盖 14 个镜头，跳过首段预热和每次切镜后的稳定帧。最后另用正常飞行输入低速飞过湖面，连续通过 Y、O 切换九种组合，计入每次操作后的全部 44 帧。该段检查航程计时和起点连续性，不做切镜。测试是脚本驱动的离屏测量，未覆盖所有临时负载、分辨率或手飞路线。

上表与对照页展示正式工程首轮。另将两次复测放在这里，便于判断帧时波动。

| 记录 | 航线平均 FPS | 航线 P95 | 最慢一帧 | 航线超过 33.33 ms | 连续切换平均 FPS | 切换超过 33.33 ms |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| 正式工程第二轮 | 59.95 | 16.73 ms | 23.30 ms | 0 | 59.94 | 0 |
| 工作副本 | 59.15 | 17.15 ms | 87.02 ms | 5 | 56.98 | 3 |

工作副本中，落日镜头内出现了连续四帧长耗时，最慢一帧约 87 ms。已保留每次记录，不能保证所有情况下都不掉帧。

天气、菜单和地面起飞 69 项，特技与碰撞 91 项，遥控器入口 3 项，遥控器模拟 73 项，既有飞行、气流和音频 28 项。Zorro 沿用上版真机映射，本轮未用实体遥控器试飞。44.1、48、96 kHz 的独立雨声测量中，遮雨处比露天低约 17 dB。视频已核对 1,593 帧、14 个章节、48 kHz 双声道和时长 53.1 秒。

## 复现与维护

- [天气与灯光](Source/MinagiFPV/MinagiWeather.cpp)　[菜单](Source/MinagiFPV/WeatherPanel.inl)　[材质](Tools/weather_graph.py)　[着色代码](Tools/Climate)　[地面起飞](Source/MinagiFPV/MinagiPilot.cpp)　[雨声混音](Source/MinagiFPV/MinagiFieldDSP.h)
- 保留原始 `Minagi.bin` 和 `Minagi.sun`。新的雪沿在 `Content/Flight/Snow.bin`，共 162,185 顶点、303,350 个三角面。新的立体声雨声在 `Content/Flight/Rain.bin`。已烘焙好的 .uasset 与音画数据随工程放好，正常运行不需要重做素材。
- 确需重建素材时，使用带 NumPy 的 Python 运行 `Tools/weather_snow.py` 与 `Tools/weather_audio.py`。后者依赖 ffmpeg 和本机 `SourceArt/Weather/Canopy.wav`。用 `bash Tools/weather_textures.sh` 导入图源，再通过 UE 运行 `Tools/materials.py`。导入和材质生成会写入资源，先在工作副本中处理。源照片和录音未纳入版本库，来源见署名。
- 在工程目录中执行以下命令。`bash Tools/weather_listen.sh` 可选，用同一段音频代码检查三种采样率，同时重新导出试听文件。每次指定新的输出名。游戏截图和记录写入 `Proof/输出名`，独立测试配置写入 `Saved/ProofWeather26.ini`，不会写入个人偏好。录制和生成对照页需要 ffmpeg、ffprobe、ImageMagick 和 Python 3。

```bash
bash Tools/build.sh
bash Tools/weather_take.sh LocalCheck check
bash Tools/weather_take.sh LocalViews views
bash Tools/weather_take.sh LocalBench bench
bash Tools/weather_take.sh LocalMovie movie
```

`check` 用模拟按键和模拟接收器数据测操作，`views` 生成 69 张 UE 截图，`bench` 在音频开启时按真实时钟计时，`movie` 输出固定步长的脚本航线。录像不代表用户手飞。开头保留仪表，后续切为干净镜头。为听清雨滴，影片调低电机声并关闭配乐，导出时统一提升 7.3 dB，游戏内保持原音量。
