# 水凪駅 · 02.8 试飞记录

[同步回看与逐帧检查](index.html)　·　[水下同帧对照](Optics/index.html)　·　[入水 MP4](Minagi-Water-028.mp4)　·　[四种固定翼 MP4](Minagi-Fleet-028.mp4)　·　[启动固定翼](../../StartWing.command)　·　[启动遥控器设置](../../StartRadio.command)

## 先飞一圈

**Tab → 飞行 → 机型** 可选四轴、教练、短距、滑翔和三角翼。**F2** 在四轴与最近使用的固定翼间切换。换机回到站台。**Tab → 物理 → 机体** 可分别设置每架固定翼的起飞重量、静推力、动力响应和阻力。风场、重力、电压下垂开关共用。**K** 保存。

| 目的 | 键鼠 | 美国手 Mode 2 |
|---|---|---|
| 起飞 | Space 手掷。起飞后按住 Space 回到配平油门 | 先收到底解锁，再推过 56% 手掷。离手后按空速减油 |
| 调整油门 | Shift 增加，Ctrl 减小 | 左杆上下，底部为零 |
| 控制俯仰 | W 低头，S 拉起 | 右杆前推低头，后拉抬头 |
| 建立坡度 | A / D 左右滚转，回正需要反打 | 右杆左右 |
| 方向舵 | Q / E | 左杆左右。三角翼无方向舵 |
| 调节舵量 | P 切 Normal / Sports | CH7 切换，CH5 加力 |
| 襟翼或扰流 | G 在 0%、50%、100% 间循环 | 可选空闲的三档比例通道，见下文 |
| 视角与复飞 | C 切尾随与机头，R 回起点 | 视角同左，CH8 复飞 |

第一次建议用教练机。手掷后等空速稳定，副翼建立约 20° 坡度，回中后略拉升降舵，出弯时反向压副翼。观察 **AIR** 与地速的区别。风大时用空速判断离失速还有多少余量。三角翼转弯半径更大，在开阔湖面练习更合适。

Zorro 沿用 AETR，CH1 横滚、CH2 俯仰、CH3 油门、CH4 偏航。切到短距或滑翔后，打开 **遥控器 → 通道映射 → 三档襟翼 / 三档扰流**。如果 CH6 已在发射机映射为三档轴并且未占用，可选 CH6 或反向 CH6。两机分开保存，未设置时继续用 G。换设备或撞上已有通道时会让出通道。本次使用软件模拟的 USB 数据包，实物拨杆方向仍需在自己的遥控器上确认。

## 连续入水

同一条轨迹先由外壳、轮子或翼尖触发断桨和水花，随后相机才跟着机体进入水里。每像素根据相机位姿、视锥和深度计算水线、折射、颜色衰减、气泡和水面上方的透光。镜头的前缘可能比相机中心早碰水几帧。声场随听音位置变闷。水下仍在计算惯性、阻力、柱脚碰撞和触底。约 3.9 秒渐黑，若打开自动复飞则约 4.6 秒复位。可提前按 **R / CH8**。

[20 秒原速录像](Minagi-Water-028.mp4) 的三个独立航段分别从 0、7、14 秒开始。下表时间是整部 MP4 的播放位置，湖面为零。以相机中心穿越零点为入水时刻。

| 航段 | 机身触水 | 镜头入水 | 镜头滞后 | 停稳时机体高度 |
|---|---:|---:|---:|---:|
| 四轴，鸟居前轻降 | 2.78 s | 3.00 s | 13 帧 | −3.22 m |
| 四轴，近岸浅滩 | 9.75 s | 9.97 s | 13 帧 | −0.79 m |
| 短距机，俯冲尾随 | 15.30 s | 15.65 s | 21 帧 | −3.68 m |

两次轻降触水前的垂直速度分别约为 0.30 和 0.31 m/s。固定翼触水时机体中心还在水面上 13 cm，镜头高 83 cm。第三段在渐黑后才到达湖底，仍可从回看页查看其深度。三个航段各自只有一次撞水，水线前后没有切镜、暂停、复制帧或插帧。开头只略过接管等待，各航段之间的音频做 40 ms 防爆音处理。视频内使用游戏混音，署名嵌入 MP4，未加配乐。

[同帧对照页](Optics/index.html)可拖动分界线，查看关闭水下与图传后处理后的场景几何。选择水线、柱脚、浅滩或尾随短距机，右侧可切晴晨、雨夜和暮雪。左侧远处的白边是关闭介质效果后露出的网格边界。

实现参考了 [Unreal 的水下后处理](https://dev.epicgames.com/documentation/unreal-engine/water-body-actors-in-unreal-engine) 和 [Crest 的水下渲染](https://crest.readthedocs.io/en/4.11/user/underwater.html)。沿用车站自己的湖面与反射。用原岸边石床的高度重建浅滩，远端湖床是程序生成的近似地形。折射、散射和反射使用实时屏幕空间近似。水下固体碰撞覆盖湖底、碎石和鸟居柱脚，机翼浸水后的运动没有求解每个翼段的浮力。

## 机体与飞行手感

[22.4 秒机队录像](Minagi-Fleet-028.mp4) 每 5.6 秒换一架。各机体有独立网格、舵面铰链、碰撞探针、翼载、惯性、动力和操控参数。规格参考同级航模，外观为项目原创。下表为软件模型的初值和静风测试值。

| 机型 | 翼展 / 重量 | 电池 | 翼载 g/dm² | 配平空速 | 平飞失速参考 | 配平油门 | 12 秒断油滑翔比 |
|---|---|---|---:|---:|---:|---:|---:|
| 湖岸教练机 | 1080 mm / 680 g | 3S 1300 mAh | 28.3 | 9.90 m/s | 6.00 m/s | 46% | 8.34∶1 |
| 短距高翼机 | 700 mm / 121 g | 2S 280 mAh | 15.7 | 6.83 m/s | 4.21 m/s | 40% | 6.75∶1 |
| 电动滑翔机 | 1800 mm / 1100 g | 3S 2200 mAh | 27.5 | 9.47 m/s | 5.82 m/s | 39% | 15.23∶1 |
| 后推三角翼 | 783 mm / 600 g | 3S 2600 mAh | 41.4 | 18.31 m/s | 7.87 m/s | 43% | 6.16∶1 |

- **教练机**保留上一版手感，副翼、升降舵与方向舵分开。适合熟悉转弯和低空通场。
- **短距机**参考 [E-flite UMX Timber 的尺寸、质量与襟翼](https://www.horizonhobby.com/on/demandware.static/Sites-horizon-us-Site/Sites-horizon-master/default/Manuals/EFLU3950-Manual-EN.pdf)。全襟翼时参考失速速度降到 3.65 m/s，同时阻力增加，突然放下会先抬升。
- **电动滑翔机**参考 [MULTIPLEX EasyGlider 4](https://www.multiplex-rc.de/userdata/filegallery/original/4934_214332-bedienungsanleitung-easyglider-4--de-en-fr-it-es.pdf) 的电动版质量、翼展、约 2∶1 差动副翼和两侧上抬的扰流方式。面积按手册 FAI 标称值近似。收油折桨，开扰流后沉降加快，参考失速速度升至 6.51 m/s。
- **后推三角翼**参考 [MULTIPLEX FunJet 2 标准版](https://www.multiplex-rc.de/userdata/filegallery/original/4441_1-00981-bedienungsanleitung-funjet-2-ultra--de-en-fr-it-es.pdf) 的双升降副翼混控和行程比例。满杆拉升时，横滚共用剩余舵面行程。垂尾固定，靠坡度和升降舵转弯。

参考 [Aerofly RC 10 的机型分类](https://www.aerofly.com/community/blog/index.php?entry%2F77-now-released-aerofly-rc-10-radio-control-flight-simulator%2F=) 和 [RealFlight 的机体编辑与翼载说明](https://forums.realflight.com/downloads/RealFlight%20G3.5%20Manual.pdf#page=135)，分别处理翼载、展弦比、相对气流、舵效、侧滑、逆偏航、螺旋桨尾流、失速和再附着。诱导阻力使用 [NASA 给出的升力系数、展弦比与效率关系](https://www1.grc.nasa.gov/beginners-guide-to-aeronautics/drag-coefficient/)。游戏采用整体升阻力曲线和简化力矩。气动系数、静推力、舵机响应与电池内阻为估值，未用真机飞行日志标定。

表中测试关闭风和压降，物理步长 1/240 秒，配平后关油 12 秒，以前进距离除以损失高度得到滑翔比。失速参考按平飞最大升力估算，急转、拉升或侧滑时失速点会变。Sports 下从配平状态横滚满杆 0.375 秒，四架依次达到约 243、200、103、406°/s。飞滑翔机时要提早压杆，三角翼用小杆量即可。

## 四轴复核

保留既有四轴默认调校。美国手使用角速率，松开右杆后抑制继续旋转，保留姿态和运动惯性。旧键鼠 Normal、主动选择的自稳或定高仍有辅助。若接管后松杆回平，先检查 **遥控器 → 通道映射 → 穿越机 Normal**，已保存的偏好优先。穿越机油门从最低位开始，水平悬停约在 31.8% 杆量，定高模式例外。

同级参照 [iFlight Nazgul Evoque F5 V2 6S](https://shop.iflight.com/iflight-quads-cat25/freestyle-quads-cat29/Nazgul-Evoque-F5-V2-6S-Pro1954?limit=100&order=ASC&sort=p.price) 的 Squashed X 版本，轴距 225 mm，6S 1400 mAh 电池时约 644 g。游戏中的 5 英寸 X 架按 82 mm 轴向力臂计算对角轴距约 232 mm，质量 680 g，电池 6S 1550 mAh。静推力设为 34 N，电机响应时间常数 31 ms。几何、电池和飞控有差异，保留现有机体设定。

输入曲线按 [Betaflight 的 applyActualRates](https://github.com/betaflight/betaflight/blob/master/src/main/fc/rc.c) 对照三轴共 6003 个点，最大差约 0.00012°/s。另测了杆量从零到满的瞬态。角速度由动力学计算，接近目标前后可能短暂超调。

| 档位与轴 | 指令上限 | 峰值 | 达到 90% | 回中后降至 5% 附近 |
|---|---:|---:|---:|---:|
| Normal 横滚 | 368.5°/s | 392.3°/s | 121 ms | 217 ms |
| Normal 俯仰 | 368.5°/s | 393.0°/s | 121 ms | 217 ms |
| Normal 偏航 | 305.5°/s | 323.8°/s | 142 ms | 233 ms |
| Sports 横滚 | 670°/s | 714.6°/s | 121 ms | 217 ms |
| Sports 俯仰 | 670°/s | 716.7°/s | 117 ms | 217 ms |
| Sports 偏航 | 470°/s | 488.6°/s | 188 ms | 183 ms |

用无风、无地效、配平油门做阶跃，0.7 秒松杆，稳定 1 秒后再看接下来 1 秒的姿态变化，三轴均小于 0.001°。表内时长只算 240 Hz 软件模型，不含发射机、USB、渲染或显示器延迟。Sports 横滚峰值超过目标约 6.7%，有短暂的回弹感。本次没有为追求更锐的响应修改四轴增益。

参照 [VelociDrone 的阻力、桨洗和电池选项](https://www.velocidrone.com/mobile_manual) 与 [Liftoff 的飞控、动力和空气阻力说明](https://www.liftoff-game.com/liftoff-simulations) 做了以下检查。

- 静风从悬停推满油 1 秒，模拟电压从 24.86 V 降至 22.84 V，电流 70.6 A，总推力约为重力的 4.29 倍。收油 1 秒后约 25.06 V，推力约为重力的 1.9%。
- 同一悬停油门，离地 10 cm 相对 2 m 的推力约高 10.8%。额外给 4.5 m/s 的向下初速，垂直下降的瞬时推力约低 11.2%，若同时有 7 m/s 前速则约高 4.1%。这几项用于核对变化方向，不能当成真实机器的实测数据。

## 验证与复现

[本轮核验数据](Verification.json) · [台架输出](Bench.txt) · [主工程入口](../../AGENTS.md)

两个工程各自的 2760 帧试飞通过 65 项检查。除墙钟间隔外，全部记录的运动与相机字段相同，未编码立体声混音也一致。另用 1680 帧操控回归检查了四轴松杆，横滚 15.88°、俯仰 −7.67° 在稳定后相隔 62 帧保持一致。实体 Zorro 的输入延迟和新增三档开关手感本轮未实测。

在项目根目录运行。`check`、`rain`、`snow`、`bare`、`timing` 和 `capture` 每次使用不同的标签。`capture` 需要 FFmpeg、ffprobe 与数 GB 临时空间。结果写到 `Proof/<标签>/`。副本的画报、场景二进制与演示航线要单独保留。

```bash
bash Tools/rc_check.sh
bash Tools/flight_check.sh logic
bash Tools/fleet_check.sh logic
bash Tools/flight_check.sh check Pilot01
bash Tools/fleet_check.sh check Fleet01
bash Tools/fleet_check.sh rain Rain01
bash Tools/fleet_check.sh snow Snow01
bash Tools/fleet_check.sh bare Bare01
bash Tools/fleet_check.sh timing FrameTime01
bash Tools/fleet_check.sh capture Film01
```

- [飞行器台架](../../Tools/airframe_test.cpp)统一使用同一份游戏动力学实现。包含失速和恢复、升降副翼限位、失速后再附着、三档开关冲突、侧滑以及不同风场、时间步和机体调校。
- [引擎试飞](../../Source/MinagiFPV/MinagiFleetTrial.cpp)通过游戏的键盘输入与模拟 AETR 数据包驱动。切段时重新放置机体。段内由物理引擎更新，不播放预录相机坐标。`bare` 关掉入水后处理以核对几何，`timing` 关闭截图读取。`fleet.csv` 的坐标单位是厘米，时间是秒，`ms` 是相邻游戏更新的实际墙钟间隔。
- [录像核验](../../Tools/fleet_verify.py)核对相机切换、触水顺序、位置连续、动力切断、触底高度、帧序号和立体声长度。[编码](../../Tools/fleet_media.py)输出 MP4 及与每帧对应的 `Telemetry.js`。
- 1440 × 810，Mac Metal 离屏，固定 60 Hz 仿真步长，无截图、无外放，统计机身触水前 2 帧至镜头入水后 9 帧。改动前首次峰值 47.8 ms。让湖床常驻、按玩家视角隐藏并预热光学着色器后，首次新材质运行仍看到 30.9 ms。随后三轮同路径，三个入水窗口的峰值依次为 9.1–9.3、15.7–16.4、9.6–10.8 ms。这是局部测量，整场仍有零星耗时尖峰，不代表整场锁 60 帧。
