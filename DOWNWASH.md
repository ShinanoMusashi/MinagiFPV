# 水凪駅 FPV 02.2 · 旋翼气流与机载声音

[试玩 60 FPS 版](Start60.command)　[试飞索引](Preview/Rotor/index.html)　[31 秒低飞](Preview/Rotor/Flight.mp4)　[8 秒同机位对照](Preview/Rotor/Wake.mp4)　[14 秒油门声](Preview/Rotor/Throttle.mp3)

## 试飞路线

1. 进入游戏，点一下画面。按 **6** 在轨旁悬停，等一秒后轻推 A 或 D。观察机身下方的草叶怎样分开、低头和回弹。按 **J** 停吹，再按一次开启。环境风一直保留。
2. 按 **7** 到鸟居前的水面上方约 63 厘米。保持俯视，缓慢向前或横移。看倒影怎样在机身下面碎开，再在原处逐渐恢复。用 **Space** 升到两米以上，等余波散开。**F** 和 **H** 可分别关掉图传滤镜、仪表。
3. 按 **T** 查看四路电机。试着悬停、上升、降落前松开 Ctrl，再按 W 和 Shift 加速后放开。能听到转速起落、止降时的短促补力和速度带来的风声。**V** 静音，**− / +** 每次调 10 个百分点。Tab 打开帮助时声音淡出，返回时恢复。

默认声音为 70%，可用 `./Start60.command -RotorGain=0.40` 低音量起飞。也可用 `-NoSound` 关闭本次音频，或用 `-MinagiStill` 令下洗初始关闭。**J** 不影响电机发声，**V** 不影响草和水。**R** 回到最近的起飞点，清掉之前的波纹和草叶形变。

## 草和水怎样响应

- 从四路电机电流、姿态、离地高度和水平速度估计气流落点。静止时向周围展开，前进时向机尾偏。越低，越能分辨四个旋翼各自的作用。高度增加后逐渐合并和减弱。这里借鉴了[多旋翼下洗实测的水面照片，图 13](https://www.mdpi.com/2073-4433/15/3/242)。尺寸和强度按本站小型穿越机的视觉尺度调整，不用于推算真实飞行载荷。
- **草丛**沿用场景几何。把宽草片分成数列，以根部位置为基准，共找到 118,151 组相连草叶，归入 42,378 个响应点，289,826 个根部顶点固定。只给近处和仍在回弹的草丛算阻尼与弯曲。原有树冠不会跟地面的草一起变形。影响在植株采样点以上约 1.9 米消退。参考 [Deegan Kosen 的互动草地](https://deegankosen.com/interactive-grass-shader)和 [UE 世界位置偏移](https://dev.epicgames.com/documentation/unreal-engine/world-position-offset-material-functions-in-unreal-engine?lang=en-US)。
- **湖面**在 160 × 160 个单元内计算局部受迫波，每格 4.25 厘米。网格按世界坐标整格平移，保留重叠区域的旧波。四处垂直采样估计站台和岸石的遮挡。高度超过湖面约 1.84 米后停止施加压力，已有扰动继续衰减。复用原有倒影相机，仅影响局部反射、法线和光泽。没有水花粒子或碰撞面抬升，远处湖面保持原样。
- [气流实现](Source/MinagiFPV/MinagiWash.cpp) · [旋翼与飞行输入](Source/MinagiFPV/MinagiPilot.cpp) · [草叶材质](Tools/surfaces.py) · [湖面材质](Tools/materials.py)。本版只改了草和湖水的动态表现，未重烘整站网格与光影。原 02.1 版本另存于本机 `Proof/Glide021`。

## 取声与实时混音

采用 DV8 Racing 的 GoPro Hero Session 5 机载录音 [The Sound of Drone Racing (LOUDNESS WARNING)](https://commons.wikimedia.org/wiki/File:The_Sound_of_Drone_Racing_%28LOUDNESS_WARNING%29.webm)，[原始视频](https://www.youtube.com/watch?v=See1PJCPW4k)按 [CC BY 3.0](https://creativecommons.org/licenses/by/3.0/) 署名。下次分享游戏、预览或带声音的录像，请随附[声音署名与处理说明](Content/Flight/RotorCredits.txt)。预览媒体的注释也写入了作者、链接、许可与修改信息。

[声音制作脚本](Tools/rotor_bank.py)从原声截取四段不同负载的桨声，做均衡、响度平衡和等功率交叉淡化。另从实录中提取宽带风噪特征，重建独立风声。声音库 `Content/Flight/Rotors.bin` 共 784,824 字节，无须联网。

飞行时用仪表同一组模拟电机数据驱动音高、各层比例和左右声道。下降减功率，止降补力，高速时风声增强。录音里已包含四个旋翼，主层按平均转速播放，附加层跟随电机对之间的差异。[UE 混音器](https://dev.epicgames.com/documentation/en-us/unreal-engine/audio-mixer-overview-in-unreal-engine)在独立音频线程运行[立体声发生器](Source/MinagiFPV/MinagiAudio.cpp)。[实时与导出共用的混音代码](Source/MinagiFPV/MinagiRotorDSP.h)让预览可按飞行时间逐帧合成。

14 秒试听用实际控制输入生成。0–2 秒悬停，2 秒上升，3.4 秒松杆，4.5 秒下降，6 秒止降，7.6 秒前飞，9.35 秒加速，11 秒松杆刹停。全段平均电机转速在 7,408–16,080 RPM 之间，模拟功率约为 109–504 W。可在[试听页](Preview/Rotor/index.html#audio)拖动转速曲线核对各个阶段。

## 验证记录

在本机 Apple Silicon、UE 5.9、Metal SM5 下跑同一条 31 秒测试航线，窗口 1440 × 810，内部渲染 90%，图传、仪表和声音均开启。测量时声量降到 4.5%，只切换下洗。限帧 60 FPS，预热后每组记录 1,860 帧，保留慢帧。两组通过相同的四个航点，全程零碰撞。

| 旋翼下洗 | 平均 FPS | 帧时中位 | P95 | P99 | 最慢帧 | 超过 33.4 毫秒 |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| [关](Preview/Rotor/StillRelease22.csv) | 60.0 | 16.67 | 16.72 | 16.80 | 20.62 | 0 |
| [开](Preview/Rotor/AirRelease22.csv) | 60.0 | 16.67 | 16.73 | 16.79 | 26.34 | 0 |

帧时单位为毫秒。此组比较反映这台机器在目标帧率下的表现，不能据此推算不限帧的成本。[性能和素材一致性记录](Preview/Rotor/profile.json)附有航点数据。正式场景与出片工程的 117 个资源和配置文件校验一致，飞行源码一致。

- [游戏内自检](Preview/Rotor/Checks.txt)通过 20 项，包括碰撞、升降、四路负载平衡、音量、低飞形变、切换出生点清空旧场和高空无新增水纹。开关下洗的固定机位对照保持相机和转速不变。草叶在关停后回弹，贴水扰动在关停约 1.25 秒后降至峰值的约 8%。
- [录制校验](Preview/Rotor/audit.json)覆盖两段 H.264 / AAC 视频和 MP3。图像由 UE 以每秒 60 步导出，音轨每帧计算 800 个双声道采样，混音与游戏共用代码。14 秒试听在主工程重跑的 672,000 对浮点采样及全段遥测与预览母带逐字节一致。视频用固定步长出片，性能另测。
- 实时声音经过 UE 主混音器。20 项自检中有 902 个 1,024 帧的双声道输出缓冲，787 个含信号，未检出非有限值。按 48 kHz 折合 19.243 秒，同段日志经过 19.238 秒。独立压力测试覆盖 44.1、48、96 kHz。Mac 默认输出设备报告 44.1 kHz，UE 启动日志出现一次采样率查询警告，混音仍按 48 kHz 运行。未改系统音量、设备或引擎安装，未通过外部扬声器验证听感。
- 预览文件已完整解码并抽帧、试听。内置浏览器的自动检查不允许直接打开本机文件，预览页的排版和点击效果尚未目测。可直接使用文首的 MP4 和 MP3。

## 复现

在 `FPV02` 目录运行。制作音库需要 Python、NumPy 和 FFmpeg，已随项目提供成品音库。重新录制请使用新的标签名。控制台自检的 `-MinagiAirCheck` 让测试画面单独保存，保留之前的审阅图。

```bash
./Tools/build.sh
./Start60.command -unattended -FullStdOutLogOutput -MinagiCheck -MinagiAirCheck -MinagiMeter -RotorGain=0.17 -Variant=CheckLocal
MINAGI_LISTEN=1 MINAGI_TEST_GAIN=0.045 MINAGI_TARGET=60 bash Tools/profile.sh StillLocal AirLocal
python3 -B Tools/summary.py AirLocal StillLocal
bash Tools/rotor_take.sh TakeSound tour throttle
bash Tools/rotor_take.sh TakeHold movie close
bash Tools/rotor_take.sh TakeFlight movie flight
```

录制结果在 `Proof/`，包括每段的 `flight.csv` 和 `mixer.f32`。FFmpeg 直接使用后者生成音频。若发布新预览，先核对三份媒体，再将新版放进对应预览目录。[校验脚本](Tools/rotor_verify.py)会读取预览媒体并刷新转速记录和校验摘要。旧版审阅材料应另存保留。

