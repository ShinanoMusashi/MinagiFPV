# 水凪駅 · Minagi FPV 02.8

水凪駅是一座虚构的日式湖畔无人站。玩家从站台地面起飞，穿过候车室，沿铁轨和岸边低飞，或越过老樟树去山寺。场景以初夏雨后的安静氛围为基准。飞行模拟包含图传与遥测、旋翼下洗、天气、昼夜、碰撞复飞、环境声音和遥控器输入。

[中文](README.md) · [English](README.en.md) · [日本語](README.ja.md) · [初版演示](Preview/Film/Minagi-FPV.mp4) · [第三版审片](Preview/FilmV3/index.html) · [视频封面](Preview/FilmV3/Minagi-FPV-Cover.png) · [全部操作](GUIDE.md#四操作按键)

## 先选入口

下文相对路径从仓库根目录算起。本机对应 `/Users/user/Documents/ChatGPT/UTM/Minagi/FPV02`。版本库为私有仓库 [ShinanoMusashi/MinagiFPV](https://github.com/ShinanoMusashi/MinagiFPV)，分支为 `master`。

| 用途 | 入口 | 说明 |
|---|---|---|
| 只看成片 | [完整演示 02:28](Preview/FilmV3/Minagi-FPV-V3.mp4) | 直接本地播放，不需要安装 UE。02:12 开始场景分解 |
| 看飞行或制作过程 | [飞行原声 01:54](Preview/FilmV3/Minagi-Flight-V3.mp4) · [五阶段 00:16](Preview/FilmV3/Minagi-Breakdown.mp4) | 游戏内脚本航线。分解从线稿、白模、贴图、晨光渲染到黄昏成片 |
| 正式游戏 | [Start60.command](Start60.command) · [Start.command](Start.command) | 前者本次限 60 FPS，后者沿用工程设置。默认 1440 × 810 窗口 |
| 固定翼与落水 | [StartWing.command](StartWing.command) · [逐帧试飞](Preview/Flight28/index.html) · [机型、操控与实测](Preview/Flight28/README.md) | 站台手掷，C 切换跟随与机头视角 |
| 专项练习 | [StartSports.command](StartSports.command) · [StartRadio.command](StartRadio.command) | 分别进入特技练习和遥控器设置 |
| 看修复后的画报 | [Play.command](Preview/FilmV3/Play.command) | V3 自由试飞，按 2 去候车室。画报修复仅在影片副本，正式版原材质保留 |
| 复现飞行 | [Replay.command](Preview/FilmV3/Replay.command) | 114 秒游戏回放。左右键换航段，Esc 结束。字幕、转场和片尾分解见 MP4 |

## 安装与启动

已用环境为 Apple Silicon Mac、UE 5.9、Xcode、Metal 工具链和 Git LFS。运行依赖本机 UnrealEditor 的游戏模式。已有工程直接进入目录，首次克隆可执行下面的命令。

```bash
git lfs install
git clone https://github.com/ShinanoMusashi/MinagiFPV.git
cd MinagiFPV
git lfs pull
git lfs fsck
xcrun --sdk macosx --find metal
./Start60.command
```

- 默认引擎目录为 `/Users/Shared/Epic Games/UE_5.9/Engine`。安装在别处时先执行 `export MINAGI_UE_ROOT="/实际路径/UE_5.9/Engine"`。首次缺少动态库会自动编译并准备着色器。改过 C++ 后主动执行 `./Tools/build.sh`。
- 点击窗口捕获鼠标。无画面先查 `Saved/LastFlight.log`、引擎路径、Metal 和 LFS。若场景文件只有几行指针文本，先补拉大文件。工程使用引擎 Entry 地图并在运行时装载场景，检查效果请用游戏入口。
- V3 另需支持写时复制的 macOS 卷和装有 NumPy 的 `/opt/homebrew/bin/python3.12`。执行 `./Preview/FilmV3/Replay.command --build` 首次生成 `Proof/FlightCut3`，配置独立。更新正式工程后如需重建，先移存已有副本及母版。保留脚本的目录保护。
- 本机设置在 `Saved/MinagiPilot.ini` 和 `Saved/MinagiRadio/`。退出用菜单确认。换电脑后重新检查输入、映射及死区。

## 飞一圈

1. 默认在候车室前的 14 号起点，电机停止。按住 Space 离地，松开后朝鸟居轻推 W。仪表 ALT 以湖面为零。WASD 平移，鼠标或方向键转向，Ctrl 下降，Shift 加速，M 切水平或沿视线飞行。
2. 按 1–5 到西端、室内、湖面、东端和高处。6–9 看轨边草、水面、樟树和寺前。贴近草或湖面观察下洗，J 切换效果。碰撞可触发翻滚坠落，R 回当前起点，Home 回地面，L 去湖上练习。
3. P 切 Normal / Sports。键鼠 Sports 用 Q/E 连滚，Z 整滚，X 倒飞，G 后空翻，Shift + Space 拔升，C 回正。遥控 Acro 用杆量控制角速率，松杆保持姿态。倒飞时推力朝下。
4. Tab 或 Esc 进设置，菜单内 K 保存。Y 循环晴雨雪，O 循环早晨、黄昏和夜晚。天气页可选九种组合和雨雪量、水滴、眩光、萤火虫、雨声音量。门内看雨滴衰减，湖上看日落反射，寺前看夜灯。
5. H 仪表，T 电机数据，F 图传。V 电机声，N 环境声，B 配乐，0 总静音。音量依次用减号和加号、左右方括号、逗号和句号调节。岸浪、风叶、鸟蝉声随位置和高度变化。

6. Tab → 飞行 → 机型可选四轴、教练、短距、滑翔、三角翼。F2 在四轴和上次选中的固定翼间切换，换机回站台。Space 手掷，A/D 滚转，W/S 俯仰，Q/E 方向舵，Shift/Ctrl 增减油门，C 切视角。三角翼无方向舵。G 切换短距机襟翼或滑翔机扰流，也可在遥控器 → 通道映射绑定空闲三档通道。Zorro 解锁后推到 56% 投掷。K 保存机型、视角、调校与通道。
7. 机壳或翼尖碰水就停桨下沉。先碰岸石或站台按固体处理。穿过水面后，同一镜头可看到湖床、石块和鸟居柱脚。画面约 3.9 秒变黑，R / CH8 随时复飞。自动复飞开启时落水 4.6 秒或陆地停稳 2.5 秒后重置。

### 美国手 Mode 2

Zorro 接数据线选 USB Joystick，按 I。内置 macOS HID 接收器，无需另装 DJI 补丁。先监看，左杆到底，其他轴回中，校准行程和方向。检查映射、死区、灵敏度，Enter 应用，K 保存，选「飞行输入」接管。U 交还键鼠。

| 左杆 | 右杆 | 拨杆 |
|---|---|---|
| CH3 油门、CH4 偏航 | CH2 俯仰、CH1 横滚 | CH5 加速、CH7 模式、CH8 复飞 |

Zorro 的 Normal 默认柔和角速率，Sports / Acro 使用完整角速率。右杆回中保留倾角，反打回平。CH3 从底部给油。接管和复飞时油门放到底，其余三轴回中约 0.24 秒。站台慢推，HOVER 为参考悬停量，默认五寸机满电水平约 32%。空中起点需接近悬停量才交接。直接油门两档切换不冻结。可在 I → 通道映射 → 穿越机 Normal 中另选自稳 + 直推或自稳 + 定高。保留已保存的定高偏好。切入或退出定高需要重新归位。详见 [接入步骤](REMOTE.md) 与 [物理调校](RADIO.md)。

## 代码、资产和验证

| 路径 | 维护内容 |
|---|---|
| [工程](MinagiFPV.uproject) · [Config](Config) · [Tools](Tools) | 编译、UE 启动、导出、材质、天气、检查与性能测试脚本 |
| [Source/MinagiFPV](Source/MinagiFPV) | MinagiScene 场景，Pilot / Dynamics / Sport / Hull 飞行与碰撞，Basin 湖床与柱脚，Wing / Airframe / Variants 固定翼，MacHID / Radio 输入，OSD / Panel 界面，Wash / Weather / Audio 环境 |
| [Content/Flight](Content/Flight) | Minagi.bin 与 Minagi.sun 为场景和光照数据。Rotors、Field、Plunge、Rain 和 Snow 等运行资源随版本保存。保留同目录署名 |
| [材质](Content/Materials) · [贴图](Content/Textures) · [气候着色代码](Tools/Climate) | 修改源代码后核对 UE 中已导入的资源。检查镜头水滴、积水、雪层、月光、湖面和植被 |
| [画面对比](Preview/index.html) · [地面](PAVING.md) · [飞行](FLIGHT.md) | 地板、接缝、近地速度感、远景层次和帧时 |
| [下洗](DOWNWASH.md) · [声音](SOUNDS.md) · [特技](SPORTS.md) · [天气](WEATHER.md) | 功能说明、参考来源、历史测试和局限 |
| [初版](Preview/Film) · [二版](Preview/FilmV2) · [三版](Preview/FilmV3) | 保留历版影片和审片页。V3 含稳定起镜、画报修复、分解片及独立封面 |

- 02.8 用 `bash Tools/fleet_check.sh logic` 检查四轴和固定翼，`bash Tools/fleet_check.sh check FleetSample` 编译并在游戏中复测。每次使用新标签。`timing` 关闭截图，`rain` / `snow` 复查雨夜与暮雪，`bare` 去掉光学层检查水下几何，`capture` 输出七段逐帧数据及两部带章节的 MP4。详见[复现说明](Preview/Flight28/README.md)。
- 旧版回归用 `bash Tools/flight_check.sh logic` 测气动与混音，`bash Tools/flight_check.sh check Take01` 编译并离屏验证两种机型。把 check 换成 capture 可生成录像。每次选新标签。修改 F2 时保留 Config/DefaultInput.ini 对引擎无光照调试按键的排除。
- 轻量检查可运行 `bash Tools/rc_check.sh` 和 `node Preview/FilmV3/Source/test_page.cjs`。前者需要 C++20 编译器，后者模拟播放器时钟。两者都不能替代实际试飞。
- UE 验证可在测试副本执行 `bash Tools/check.sh`，会写入 Proof 和预览截图。性能对比用 `bash Tools/profile.sh PaveLocal LineLocal GroveLocal`。同机位、同分辨率和同帧率上限下比较帧时。
- [V3 重录与复剪](Preview/FilmV3/Source/README.md) · [影片核验](Preview/FilmV3/Verification.json) · [署名](Preview/FilmV3/Credits.txt)。成片为 1080p60。回放可自行组装，直接复剪还需要本地 Proof 中的飞行母版和初版菜单素材。重录前选新标签，避免覆盖交付版。

## 本机制作目录与协作

本机美术根目录为上述仓库的上一级 Minagi，详细历程在该层 AGENTS.md。下列路径为工作站档案，新克隆只包含 FPV02 范围。

- Concepts、V2、S01、S02 和 S02_Tripo 保存概念、布局与早期方案。Nakai 至 Nakai_R6 保存候车室迭代，V3 画报来自 Nakai_R6/Minagi_Stillness_Station.blend。
- S03 系列依次加入站台设施、长椅、樟树、绣球、草地、铁轨、岸石、鸟居、小寺、远山、湖面、光照和电线杆。S03_Patina 保存做旧阶段。美术主场景为 S03_15/Minagi_Wires.blend，FPV 为旧版试验。
- Blender 以米为单位，+X 东，+Y 山林，+Z 向上。UE 对接核对厘米、轴向、枢轴和碰撞。鸟居保持对齐候车室正门。检查站台两端、门内、水面、后山和俯视机位，共用同套几何。
- 先查实拍并记录来源，确认多视图后再按需用 Tripo。记录任务和用量，复用已有结果。每完成一处大场景或建筑，提供源文件和多角度预览，记录验证及待确认项，停下等使用者审阅。只读协作者限调查与复核。
- 保留 Git LFS 与现有忽略规则。Binaries、Intermediate、DerivedDataCache、Saved、Bake、Proof、SourceArt 和 Tools/Textures 留在本机。完整美术重烘焙需另备源素材。不要提交账户凭证、个人配置、无再分发授权的参考原件或其他项目。更新时同步维护本文和相关入口。
