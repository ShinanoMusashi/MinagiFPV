# 水凪站拍摄文件

`Live.csv` 是 114 秒实飞的 6,840 行目标与操作指令，不含片头和菜单。每个航段的第一行把模式数加 10。字段顺序见 `WeatherTrip.inl`。Normal 目标使用厘米、角度，Sports 首行是起点姿态，此后使用度每秒的角速度指令和归一化杆量。模式 2 取自工程自带的模拟遥控器包。路线源数据在 `paths.py`。

**只看游戏内回放**可直接运行上一级的 `Replay.command`。回放在 `Proof/FilmPlayer026` 中运行。默认给回放的每个模拟步至少 1/60 秒。用 `Replay.command --check` 可在不显示窗口的情况下加速检查，输出该副本的 `Proof/LiveTour/flight.csv`。该命令没有开启播放设备。

**仅重新剪辑**时，现有的 17 段录制母版在 `Proof/Film026/Proof/F_*`，包含十个航段、三个介绍镜头及四个转场补拍。每段有 60 fps 的压缩图像、48 kHz 双声道原声、飞行输入和遥测。复制到单独的 FPV02 工作副本后，从下方的 `edit.py` 开始执行即可。剪辑缓存写入 `Proof/Film026/Cut`。修改某段后重新剪辑时，先将该段的旧缓存移出该目录。

**重新拍摄**需要 macOS、项目同版 UE、Python 3.12（NumPy、Pillow）、FFmpeg/ffprobe（含 libx264）。请在新的 FPV02 工作副本操作，开始时建议留出 12 GiB，每个镜头起拍前会检查剩余 8 GiB。以下命令以 FPV02 为工作目录。重新拍摄要使用空白的 `Proof/Film026`，不要覆盖现有母版。正式版的 WeatherTrip.inl 保持原样。开始前请确保目标副本中没有要保留的影片，同名剪辑成片会被替换。

```bash
set -eu
p=Preview/Film/Source
d=Proof/Film026
mkdir -p Proof
mkdir "$d" "$d/Tools"
cp -cR Config Content Source MinagiFPV.uproject "$d/"
cp Tools/{build,ue}.sh "$d/Tools/"
cp "$p/WeatherTrip.inl" "$d/Source/MinagiFPV/"
sed -i '' 's/r.ScreenPercentage=90/r.ScreenPercentage=100/' "$d/Config/DefaultEngine.ini"
"$d/Tools/build.sh"
python3.12 -B "$p/score.py"
Preview/Film/Replay.command --check
python3.12 -B "$p/take.py" F 1 title rail desk platform rain acro punch strike radio cedar gold moon lamp rainpre cedarpre moonpre lamppre --width 1920
python3.12 -B "$p/edit.py"
python3.12 -B "$p/finish.py"
python3.12 -B "$p/trace.py"
python3.12 -B "$p/verify.py"
```

每次试拍另取新标签，例如 `python3.12 -B Preview/Film/Source/take.py Scout 30 rain`，每 30 帧保留一张抽帧，`check.py Scout_rain` 可生成接触表。高清录制以命名管道传出 BGRA 帧，FFmpeg 同步压缩为中间视频。本版最初的片头单独通过 PNG 无损帧转码。影片有四条用于天气转场的相同轨迹补拍。每次改动轨迹后，需在新的播放副本里同步生成的 Live.csv，重新检查对应航段。

`verify.py` 的正式工程哈希检查需要原工作区的 `Proof/Weather026Audit/Files.json`。本片的核验结果在 [Verification.json](../Verification.json)。运行时雪花分布和现场混音可能随引擎环境不同。
