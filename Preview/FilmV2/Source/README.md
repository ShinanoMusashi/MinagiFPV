# 第二版的录制、剪辑和复核

这些文件只服务于演示影片。正式版的游戏代码、内容、飞控参数、天气和用户设置均由原工程管理。以下命令以 `Minagi/FPV02` 为工作目录。本机依赖包括 UE 5.9、Xcode 和 Metal 工具链、Python 3.12、NumPy、Pillow、FFmpeg/ffprobe（含 libx264）、macOS 字体及 Node.js。

## 日常重飞

双击上层 [Replay.command](../Replay.command)。首次建立独立副本时会用 APFS 克隆项目的 Config、Content、Source 和工程描述文件，放入拍摄专用的 [WeatherTrip.inl](WeatherTrip.inl) 与 [Live.csv](Live.csv)，再编译。左右键在两趟起点之间切换，Esc 退出。`Replay.command --check` 使用离屏窗口，不用耳机、扬声器或实体遥控器，检查数据写到 `Proof/FlightCut2/Proof/LiveTour/flight.csv`。

## 录制设计

- [paths.py](paths.py) 中的位置单位为米、角度为度，时刻为完整影片秒数。目标点之间的三次曲线共享速度和加速度。法向加速度控制入弯前的横滚，动作前后保留飞行惯性。
- [WeatherTrip.inl](WeatherTrip.inl) 读取目标，利用当前误差计算输入，经原游戏的 Fly、碰撞、风和旋翼逻辑运行。每个模拟步为 1/60 秒。只在每趟开始指定起点。Sports 使用游戏的辅助控制，摄影脚本不能代表人手遥控或真实机型性能。复飞先运行模拟遥控器的解锁与起转过程，进入可见段后保留 150 帧模拟美国手输入，随后将原有速度交给辅助控制。薄雾仅作用在拍摄副本内，反射也使用该环境。
- 输入 20 列依次是控制方式、天气、时段、仪表、图传、位置 XYZ、偏航、俯仰、视场角、加速、三轴目标速度、侧倾、动作、镜头雨滴、风、录制标志。位置与目标速度使用厘米和厘米每秒。遥控模式第 13 列是输入序号。首列加 10 表示一趟的第一帧。天气补拍中，末列 1 记录画面、0 预热时域历史、负数仅推进模拟和音频。
- 第一趟 3,180 帧，第二趟 3,660 帧。按帧比对同位置的天气补拍，合成时让光线沿转弯或迎光方向移动。分界落在撞杆后的短暂断讯，不对飞行段变速。菜单使用第一版的 UE 录制，重新取样成三个停留更久的页面。
- 母版在 `Proof/FlightCut2/Proof/F_*`，另需第一版 `Proof/Film026/Proof/F_desk`。每段包含压缩的 4:4:4 画面、48 kHz 双声道浮点混音、60 Hz 输入和游戏记录。音频按每步 800 个采样点输出。正片沿用本项目 `Preview/Sound/AfterRain.wav`。署名来自 `Content/Flight/*Credits.txt`，同时写入三部电影的元数据。

## 重剪

请在工作副本运行。脚本会替换工作副本里的同名影片和复盘数据。需要保留第一版原声 MP4、第一版 `Proof/FilmPlayer026/Proof/LiveTour`、第一版核验文件和 `Proof/Weather026Audit/Files.json`。中间文件写在 `Proof/FlightCut2/Cut`，已有的分段 MP4 会直接复用。修改某段代码后，将该段旧缓存移到别处再运行。

```bash
set -eu
p=Preview/FilmV2/Source
python3.12 -B "$p/score.py"
python3.12 -B "$p/edit.py"
python3.12 -B "$p/finish.py"
python3.12 -B "$p/trace.py"
python3.12 -B "$p/compare.py"
python3.12 -B "$p/verify.py"
```

## 重拍

另开一个保留上述依赖的 FPV02 工作副本，开始时让 `Proof/FlightCut2` 不存在，以便启动脚本建立隔离副本。每段开始录制前会检查剩余磁盘空间至少 8 GiB。录制脚本拒绝覆盖已有的同名母版。以下步骤完成后执行上面的重剪命令。

```bash
set -eu
p=Preview/FilmV2/Source
mkdir -p Proof
Preview/FilmV2/Replay.command --build
python3.12 -B "$p/score.py"
cp "$p/Live.csv" Proof/FlightCut2/Live.csv
Preview/FilmV2/Replay.command --check
python3.12 -B "$p/take.py" F 1 open run runalt home homealt --width 1920
```

试拍可用新的标签，例如 `python3.12 -B Preview/FilmV2/Source/take.py Scout 15 run --width 960`。每 15 帧采一张，用 `check.py Scout_run` 生成接触表。稀疏试拍不适合评估真实运动模糊。若修改了拍摄控制代码，记得在新副本中重编译。若改了航线，要同时重录对应的天气补拍、重新导出 Live.csv 和复核游戏重飞。

[verify.py](verify.py) 核对输入、位置、姿态、碰撞、季节、影片帧时间戳、完整音视频解码、响度、章节、字幕、地图、第一版 MP4 哈希和正式工程文件。运行 `node Preview/FilmV2/Source/test_page.cjs` 可单独做复盘页的离线时间映射检查。系统播放器的字幕默认值、实时雪花粒子和现场混音可能因设备而异。
