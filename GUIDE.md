# 水凪站 · FPV 02.8

[使用与维护指南](AGENTS.md) · [第三版审片页](Preview/FilmV3/index.html) · [完整演示](Preview/FilmV3/Minagi-FPV-V3.mp4) · [飞行原声](Preview/FilmV3/Minagi-Flight-V3.mp4) · [五阶段分解](Preview/FilmV3/Minagi-Breakdown.mp4)

![水凪駅 · 黄昏](Preview/FilmV3/Minagi-FPV-Cover.png)

[带画报修复的自由试飞](Preview/FilmV3/Play.command) 和 [自动回放](Preview/FilmV3/Replay.command) 使用独立 V3 副本。只看影片可在 Git LFS 拉取完成后直接播放本地 MP4。

[启动试飞](Start60.command)　·　[四个机位的九种天色](Preview/Weather/index.html)　·　[53 秒游戏内航线](Preview/Weather/Weather.mp4)　·　[天气说明、实拍与测试](WEATHER.md)

- 默认停在候车室外的 **14 号站台路面起点**。按住 **Space** 离地，松开后照常飞行。**Home** 回路面，**R** 回当前起点，**L** 去湖上练习。启动时电机关闭，屏幕显示的 ALT 从湖面算起。
- **Y** 切换晴、雨、雪，**O** 切换早晨、黄昏和夜晚。按 **Tab → 天气** 或 **反斜杠** 直接选九宫格，右侧单独调整雨雪密度、镜头雨滴、阳光眩光、萤火虫和雨声音量。菜单内按 **K** 保存。
- **H** 隐藏仪表、**F** 切换图传滤镜。雨滴和眩光可独立于图传使用。雨声跟随环境音开关。菜单中的缩略图来自同一份游戏场景。

## 02.8　穿过水面与四架固定翼

[同步试飞与轨迹回看](Preview/Flight28/index.html) · [水下同帧对照](Preview/Flight28/Optics/index.html) · [连续入水 20 秒](Preview/Flight28/Minagi-Water-028.mp4) · [四种固定翼试飞](Preview/Flight28/Minagi-Fleet-028.mp4) · [操控、规格和验证](Preview/Flight28/README.md)

- 从 [StartWing.command](StartWing.command) 进入，按 **Tab → 飞行 → 机型** 选教练、短距、滑翔或三角翼。**F2** 在四轴与上一次的固定翼间切换。机体参数可分别调节，**K** 保存。
- **G** 切换短距机三档襟翼或滑翔机三档扰流，可给两架机分别绑定空闲通道。后推三角翼使用升降副翼，转弯先滚转再拉升降舵，Q/E 无效。
- 水线跟随实际视角和波动。先触水断桨，再随相机位置穿越水面。湖底与鸟居柱脚在同一空间，浅水先触底。可按 **R / CH8** 重置。

## 02.7　松杆、落水和固定翼

[28 秒游戏内试飞](Preview/Flight27/Minagi-Flight-027.mp4) · [固定翼快捷启动](StartWing.command) · [两种机型对照与复测](Preview/Flight27/README.md)

- 遥控穿越机默认按角速率飞行。右杆回中后停止继续翻转，保留倾角和惯性，反打才回平。Normal 杆量柔和，Sports 保留完整速率。直接油门下切档无须收油，原版键鼠 Normal 仍辅助悬停。
- F2 或 Tab → 飞行 → 机型切到固定翼，切换时回站台。Space 手掷，A / D 滚转，W / S 俯仰，Q / E 方向舵，Shift / Ctrl 加减油门，C 切换跟随和机头视角。Zorro 收到底解锁，推到 56% 后投掷。
- 两种机型轻碰水面都会停桨、下沉，画面在约 4 秒内渐黑。按 R 或 CH8 复飞。可开启自动复飞，入水后约 4.6 秒返回起点。

## 02.5　遥控器与物理

[遥控器版启动](StartRadio.command)　·　[Zorro 快速接入](REMOTE.md)　·　[试飞与真机记录](Preview/Radio/index.html)　·　[42 秒演示](Preview/Radio/Flight.mp4)　·　[物理和测试](RADIO.md)

接上 RadioMaster Zorro，选 **USB Joystick**。双击 **StartRadio.command**，核对双杆方向，把「飞行输入」从「原版键鼠」切到「遥控器」，按 **Tab** 继续。**Normal 和 Sports 默认都从最低位给油**。左杆收到底、其余三轴回中，停约四分之一秒再慢推。地面 THR 显示当前油门，HOVER 是参考悬停量，默认五寸机满电约 32%。实际悬停量会随重量、电压和倾角变化。

- **I** 进入遥控器，校准四轴、反向或改绑通道、调整灵敏度。**K** 保存，**U** 交还原版键鼠。按 **P** 或拨动 CH7 切模式。CH5 加速，CH8 拨到高位复飞。
- 「物理」可改重力、风向、阵风、重量、推力、电机响应、镜头等。固定翼与遥控穿越机默认受风，键鼠穿越机默认不受风。收油会掉高。想用原来的中位定高，可在「遥控器 → 通道映射 → 穿越机 Normal → 自稳 + 定高」切换，按 K 保存并重新接管。
- 录像采用脚本输入。回放页下方单独展示 Zorro 的实测右杆轨迹和接入时的游戏截图。游戏启动时只读取设备，直到选择接管。

## 02.4　原版键鼠与特技

[特技模式](StartSports.command) · [常规 60 FPS 入口](Start60.command) · [慢放与逐帧回放](Preview/Sport/index.html) · [31 秒试飞录像](Preview/Sport/Flight.mp4) · [飞行菜单](Preview/Sport/Sports.png) · [操控与撞击说明](SPORTS.md)

双击 **StartSports.command**。按 **L** 进入湖面上空的练习点。按 **Z** 整圈滚转，**X** 半滚倒飞，保持 **W** 掠过鸟居，再按 **X** 翻回。**G** 后空翻，**Q / E** 手动滚转，**Shift + Space** 拔升。慌了按 **C** 回正刹停，坠机按 **R** 复飞。

**P** 原地切换 Normal 和 Sports。**Tab / Esc** 暂停并打开菜单，**Q / E** 翻页。选「练习」可直接飞向树干或电杆。「飞行」页可切换练习滑行和自动复飞。在菜单中按 **K** 保存本次偏好。初次从常规入口起飞时采用 Normal，支持保存下次启动的模式。

## 02.3　环境声与配乐

**雨后听湖**　[启动 60 FPS 版](Start60.command) · [分段试听](Preview/Sound/index.html) · [54 秒声景试飞](Preview/Sound/Flight.mp4) · [同航线纯环境声](Preview/Sound/Nature.mp3) · [《雨後の水凪》原曲](Preview/Sound/AfterRain.wav) · [声音设计与验证](SOUNDS.md)

先按 **9** 在寺前听风和鸟，沿石阶往站台飞。按 **8** 到老樟树下，**6** 靠近碎石岸，**7** 在水面悬停。转动机头或爬升，听拍岸声如何改变方位和远近。按 **V** 可关掉电机声，再按 **B** 就只剩环境声。**0** 总静音。

## 02.2　旋翼气流与电机声

**低空试飞**　[启动 60 FPS 版](Start60.command) · [视频、气流对照和功率试听](Preview/Rotor/index.html) · [31 秒带仪表试飞](Preview/Rotor/Flight.mp4) · [8 秒悬停对照](Preview/Rotor/Wake.mp4) · [14 秒电机声](Preview/Rotor/Throttle.mp3) · [实现、验证和声音署名](DOWNWASH.md)

按 **6** 跳到湖侧草带，按 **7** 跳到水中鸟居前。保持低头视角，按 **J** 对比开关下洗。**V** 开关电机声，**− / +** 调整电机音量。按 **T** 对照四路电机，尝试升降、收油和刹停。点击预览页的「电机试听」可以单独比较各个动作的声音。

## 02.1　地面与光影

**雨后低飞**　[60 FPS 试飞](Start60.command) · [原启动方式](Start.command) · [同步分屏](Preview/Ground/Wipe.mp4) · [返修对照与试飞](Preview/Ground/index.html) · [无仪表录像](Preview/Ground/Pass.mp4) · [图传录像](Preview/Ground/Radio.mp4) · [两份评审与实测](PAVING.md)

本轮修复候车室、门外铺板和东站台树下的地面，保留原有飞行操作。下方的 02 版预览作为历史记录。

本机 60 Hz 屏幕建议先用 `Start60.command`。它只给这次启动附加 60 FPS 上限，使用相同的游戏、画质和键位。希望自行控制帧率时可直接用 `Start.command`。

一个基于 Unreal Engine 5.9 的小型第一人称（FPV）无人机飞行程序。场景取自「水凪站」湖畔车站，在候车室、站台、湖面与鸟居之间自由穿飞，带图传风格后期与一套模拟飞行仪表（OSD）。

![候车室](Preview/02-Door.png)

| [西站台](Preview/01-West.png) | [湖面](Preview/03-Lake.png) | [东站台](Preview/04-East.png) | [高处俯瞰](Preview/05-Overlook.png) | [鸟居](Preview/07-Gate.png) |
| --- | --- | --- | --- | --- |

[26 组同机位对照与帧时](Preview/index.html) · [新旧版同步试飞](Preview/Compare.mp4) · [31 秒穿林到浅滩](Preview/UnderLeaves.mp4) · [13 秒图传穿门](Preview/Minagi.mp4) · [首版同航线](Preview/Old/Minagi.mp4) · [第二版试飞记录](FLIGHT.md)

---

## 一、运行环境

- **macOS + Apple Silicon**，使用 Metal 渲染。
- **本机安装 Unreal Engine 5.9**。工程默认到 UE 5.9 的标准安装位置查找引擎；装在别处可用环境变量 `MINAGI_UE_ROOT` 指定 Engine 目录。
- 本工程**基于本机 UE 编辑器运行**，尚未打包成可脱离 UE 的独立应用。
- 本仓库使用 **Git LFS** 存放大体积资源（场景数据、贴图、预览图/视频），克隆前务必先装好 LFS，否则拉下来的是占位指针而非真实文件。

## 二、克隆（务必走 Git LFS）

```bash
# 只需执行一次：为当前用户启用 LFS
git lfs install

# 克隆（LFS 文件会随克隆一起拉取）
git clone https://github.com/ShinanoMusashi/MinagiFPV.git
cd MinagiFPV

# 若克隆时跳过了大文件，可手动补齐
git lfs pull
```

## 三、起飞

在 Finder 中双击 [`Start.command`](Start.command)，它会用本机 UE 5.9 的游戏模式打开一个独立窗口。首次加载需要等待 Metal 生成着色器（可能几分钟）。窗口出现后，**点一下画面**即可捕获鼠标。

> 如果本地还没有编译产物，`Start.command` 会先调用 [`Tools/build.sh`](Tools/build.sh) 自动编译（本仓库不含 `Binaries/`，首次运行会自动生成）。

也可以在终端里运行：

```bash
./Start.command
# 或单独重新编译
./Tools/build.sh
```

**首飞建议**　按住 **Space** 从站台路面升到目视能越过轨道的高度，松开后转向鸟居，轻推 **W**。要试以前的穿门路线，按 **2** 切到候车室机位。

## 四、操作按键

以下为穿越机键鼠操作。[固定翼按键对照](Preview/Flight28/README.md)。遥控接管时，运动交给两个摇杆，暂停、模式切换、机位与音画快捷键仍然可用。[遥控器模式下的全部按键和拨杆](REMOTE.md)。

| 按键 | 动作 |
| --- | --- |
| F2 | 切换穿越机与上次选择的固定翼，回到站台 |
| W / S · A / D | 前后飞、左右平移，松手减速悬停 |
| 鼠标 · 方向键 | 转向、抬头、低头 |
| Space / Ctrl | 从路面起飞或上升、下降 |
| Home · Y / O | 返回 14 号地面起点、换天气 / 换时间 |
| 反斜杠 | 打开天气菜单，K 保存 |
| Shift | 按住加速。Normal 平飞约 30 / 75 km/h，Sports 约 62 / 115 km/h |
| P / L | 切换 Normal、Sports / 去湖面起点 10 |
| Shift + Space | Sports 快速拔升，松开后惯性减速 |
| Q / E | Sports 持续左滚 / 右滚，松开后保留姿态 |
| Z / X / G | Sports 整圈滚转 / 半圈滚转 / 后空翻。按住 A 再按 Z 或 X 可向左滚 |
| C | Sports 打断特技，刹停回正 |
| M | 在 **LEVEL**（水平飞行）与 **DIVE**（沿视线爬升/俯冲）之间切换 |
| 1 / 2 / 3 / 4 / 5 | 西站台 / 候车室 / 湖面 / 东站台 / 高处，作为可选练习点 |
| 6 / 7 | 轨旁草带 / 水上悬停，自动低头 |
| 8 / 9 | 老樟树下 / 寺前石阶 |
| J | 开关下洗，停吹后草叶自然回弹、水纹渐散 |
| V / − / + | 开关电机声 / 降低 / 提高。支持等号键与小键盘加号 |
| N / [ / ] | 开关环境声 / 降低 / 提高 |
| B / , / . | 暂停或继续配乐 / 降低 / 提高 |
| 0 | 全部静音或恢复，保留各路开关 |
| R | 回到当前起点，重置航程与电池估算。失控和坠地后同样有效 |
| F / H / T | 切换图传后期 / 显隐仪表 / 展开四路电机估算 |
| Tab / Esc | 打开菜单或继续。菜单可点击、拖动滑杆，退出游戏须再点一次确认 |
| 菜单内 Q / E · W / S · A / D | 翻页、选行、改值。可用方向键，Enter 确认，K 保存偏好 |

## 五、仪表（OSD）怎么读

- **顶部**：起飞点编号、飞行模式、航向，以及相对起点的方向与水平距离。车站背山一侧定义为**北**。右上角为飞行时间与估算电压。
- **中央**：左侧水平速度，右侧垂直速度绝对值与升降箭头；中间两条短线跟随机身姿态。下沿显示俯仰 **PIT**、横滚 **ROL** 与累计航程 **TRIP**。
- **高度**：**ALT** 以湖面为 0 米，**REL** 以本次起飞点为 0 米。车站没有真实地理海拔标定。
- 画面中的电池、电流、功率、转速、信号格均为**模拟显示**，电量耗尽不会中断飞行。
- **F** 切换广角边缘形变、柔化、色偏、量化、噪点、暗角与运动模糊；仪表始终保持输出分辨率。新版带有电机、撞击、环境与音乐四类声音。早期视频保留原样。

## 六、工程说明

场景取自 S03 第 15 版 Blender 文件的第 66 帧，为只读提取（原文件保留）。以米转厘米，Blender 的 Y 翻向 UE 的 Y。主视图场景在裁剪前约有 800 万个三角面。树冠近处保留独立叶片，林带分组裁剪。远山通过 Cycles 的颜色和深度重建，湖面使用动态倒影。早晨沿用原有车站的光照基础。黄昏与夜晚会切换主光方向、反射、填充、雾和灯光。局部遮挡和远山底图仍使用原烘焙数据。推荐在车站与鸟居之间飞行，近看林缘、坡脚与两端远处会看到减面与简化。游戏采用键鼠辅助倒飞和刚体撞击近似。遥控飞行使用独立的四电机和刚体近似，保留原场景碰撞。未制作时间穿越。

源码位于 [`Source/MinagiFPV`](Source/MinagiFPV)：

- **MinagiScene.cpp** — 开始游戏时读取场景数据 [`Content/Flight/Minagi.bin`](Content/Flight/Minagi.bin)，构建网格、蓝天、雾、太阳、动态湖面倒影与浅水。UE 编辑器打开时入口地图为空，点击 **Play** 后生成。
- **MinagiFieldDSP.h** 依据世界坐标和机头朝向混合湖水、树风、树莺与暮蝉，配乐单独计时。[环境录音和配乐署名](Content/Flight/FieldCredits.txt)随 `Field.bin` 保存。
- **MinagiWash.cpp** 根据四个旋翼的投影计算草叶回弹和湖面波动。**MinagiAudio.cpp / MinagiRotorDSP.h** 把同一组电机数据送入 UE 混音器。[声音署名与处理记录](Content/Flight/RotorCredits.txt)随 `Rotors.bin` 一起发布。
- **MinagiWing.h / MinagiWing.cpp / MinagiAirframe.cpp** 计算固定翼气动力，生成机体、舵面和跟随视角。**MinagiSport.cpp / MinagiHull.h** 处理接触与入水，[Submerge.ush](Tools/Climate/Submerge.ush) 和 [Plunge.bin](Content/Flight/Plunge.bin) 提供水下画面与声音。
- **MinagiPilot.cpp / MinagiPilot.h** 接入键鼠与遥控飞行，保留辅助模式、限高和游戏生命周期。
- **MinagiMacHID.cpp / MinagiRemote.h / MinagiRadioCore.h** 负责只读接收、物理通道映射、行程、死区和曲线。
- **MinagiRadio.cpp / RadioPanel.inl / MinagiDynamics.h** 负责设备选择、菜单、输入保护、设置存取、风场和四电机飞行。
- **MinagiFlight.h / MinagiSport.cpp** 处理姿态、连续翻转、辅助升力、撞击、失控和落地。**MinagiPanel.cpp** 绘制并处理设置、动作提示和复飞。
- **MinagiHull.h** 用半径 11 cm 的机身沿路径分段检测双面三角形。主要建筑、树干与部分粗枝、四根电线杆和沿站台的架空线、鸟居、站台与地形有碰撞。枝叶、草和远景等可穿过。飞行区域沿铁轨正负约 104 m，山侧约 51 m，湖侧约 122 m，正常飞行高度为湖面以上 0.23 至 70 m。
- **MinagiOSD.cpp** — 绘制仪表。UE 材质位于 [`Content/Materials`](Content/Materials)，可用 [`Tools/materials.py`](Tools/materials.py) 在 UE 中重建材质图。
- **MinagiSurvey.cpp（+ BlenderViews.inl / FlightViews.inl）** — 一套固定机位的自动出图（Plates）工具，用于生成验证/对照画面，非交互飞行所需。

## 七、验证与出图工具（可选）

- [天气录制与校验](Tools/weather_take.sh)支持地面起飞检查、四个机位的九种天色、带声录像和独立帧时测试。用法和统计口径见 [WEATHER.md](WEATHER.md)。

- [运动模式实机检查](Tools/stunt_take.sh)支持键鼠回归、固定步长录制和实时计时。[验片脚本](Tools/stunt_verify.py)核对姿态、撞击帧、数据完整性、音画长度及署名。命令见 [SPORTS.md](SPORTS.md)。

- [声景录制与复核](SOUNDS.md)包括独立声音测试、同一轨迹两种混音、位置和高度变化、帧时与试听页。
- [低空互动录制](Tools/rotor_take.sh)可单独录制近草、贴水和电机变速。用 `Air` 与 `Still` 前缀测试同一航线开关下洗的差异，见[录制与验证说明](DOWNWASH.md)。
- [`Tools/profile.sh`](Tools/profile.sh) 也支持此前的三条航线。用 `bash Tools/profile.sh PaveLocal LineLocal GroveLocal` 分别测试地面、湖岸与穿林，结果写入 `Proof/`。查阅[本轮性能和逐帧记录](PAVING.md)时，请与[02 版历史数据](FLIGHT.md)区分开。
- [`Tools/paving_views.sh`](Tools/paving_views.sh) 导出 24 个地面检查机位。[低飞录制脚本](Tools/paving_film.sh) 使用游戏内的飞行与碰撞逻辑，输出每秒 60 帧的连续录像。用新的文件名保留上次检查结果。
- [`Tools/paving_compare.sh`](Tools/paving_compare.sh) 比较两次录制的航线记录，制作同机位移动分屏。[分屏检查脚本](Tools/check_wipe.py) 对照导出的两段原片核验分界线左右的画面。

- [`Tools/check.sh`](Tools/check.sh) 用引擎键鼠事件检查常用操作、穿门过鸟居、站台、横梁与水面最低高度。它会重新写入 `Preview/` 中的 11 张历史截图。本轮在独立副本运行，保留了[检查结果](Preview/Ground/Data/verification.txt)。
- [`Tools/take.sh`](Tools/take.sh)：按固定步长用相同飞行计算录制帧，再用 ffmpeg 编码成 30 fps 视频（录制帧率不代表交互帧率）。

> 注：验证产物目录 `Proof/`、源素材 `SourceArt/`、以及 `Bake/`、`Intermediate/` 等可重新生成/烘焙的内容未纳入本仓库，以控制体积。重烘焙与直接复剪需另备本机源素材和母版，详见 [AGENTS.md](AGENTS.md)。

## 八、素材与授权

02.6 新增的[月面照片、云图、星图与雨声署名](Content/Flight/WeatherCredits.txt)随资源保存。实拍对照的原作者和授权链接见[对照页](Preview/Weather/index.html#photos)。

项目仅供本地场景试飞与评审。场景贴图与署名记录沿用原工程，**尚未重新核查外部分发授权**。请勿将本仓库内资源用于本用途之外的再分发。
