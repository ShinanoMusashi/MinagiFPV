# 水凪駅 · 雨后听湖

[启动试飞](Start60.command) · [离线分段试听](Preview/Sound/index.html) · [54 秒完整混音](Preview/Sound/Flight.mp4) · [同航线纯环境声](Preview/Sound/Nature.mp3) · [配乐 WAV](Preview/Sound/AfterRain.wav) · [配乐 MP3](Preview/Sound/AfterRain.mp3)

## 02.7 入水和固定翼

[听本次试飞](Preview/Flight27/Minagi-Flight-027.mp4)。约 7.35 秒轻触湖面，13.5 秒切入固定翼手掷。预览关闭配乐以便听清声音。

- 入水时停桨，触发一次立体声落水采样，冲击越强声音越响。水下的环境声和配乐经过逐渐收窄的低通滤波并淡出。Tab 暂停采样游标，静音时仍按时间推进，复飞后恢复干声。落水声跟随电机推子与总音量。
- 固定翼用单电机转速驱动桨叶通过声和谐波，滑翔时保留随空速变化的风声。按 T 查看转速、电流和功率。
- Plunge.bin 来自 OpenAI Sound 为本项目生成的原创落水和气泡音效。[处理脚本](Tools/plunge_audio.py) 裁切、变速、滤波、整理尾音并写入 24 kHz 双声道 PCM。运行只需要成品音库。原有环境录音和配乐署名保持不变。

## 试飞时听什么

**9** 是寺前林道。悬停十几秒，听树冠的动静和林间的叫声。**8** 到老樟树下，原地转半圈，树叶声会换到另一侧。**6** 靠近碎石岸。**7** 到鸟居前的水面，这里水流轻得多。按住空格爬升，近岸的水声会退远。**2** 进候车室，转向半开的门，室外的高频会柔和一些。

| 声部 | 开关 | 减小 / 增大 | 默认增益 |
| --- | --- | --- | --- |
| 电机与飞行风噪 | V | − / + 或等号 | 30% |
| 水、树叶、鸟和蝉 | N | 左 / 右方括号 | 65% |
| 钢琴配乐 | B | 逗号 / 句号 | 40% |
| 全部 | 0 | 可用启动参数设置总增益 | 100% |

电机每次调 10 个百分点，另两路每次调 5 个百分点。三个数字是各自的增益，不能直接换算为听感响度。调节某路音量也会重新启用这一路。按 **0** 或 **Tab** 时全声场淡出，恢复时沿用原来的分路设置。仅 **Tab** 会暂停飞行。重新启动恢复默认值。

为留出小音量细节，电机增益从 02.2 的 70% 降到了 30%。如需按以往的音量飞行，可在工程目录运行以下命令。

```sh
./Start60.command -RotorGain=0.70 -NatureGain=0 -MusicGain=0
```

每次启动均可单独指定 `-MasterGain=`、`-RotorGain=`、`-NatureGain=`、`-MusicGain=`。范围是 0 到 1。总增益只影响本次游戏，不改 macOS 设备或音量。

## 航线与混音

[试听页](Preview/Sound/index.html)的前两项共用时间轴，切换时保留航段。环境声这一路保留游戏内的实际增益，最后升高时会接近安静。右侧四条相对电平来自按航线重放的独立声部，每 100 毫秒采样一次。配乐页使用独立母带，播放前请留意它比游戏里的伴奏更响。

| 时间 | 渲染位置 | 建议听点 |
| --- | --- | --- |
| 00–09 秒 | 小寺石阶 | 左右枝叶、树莺和淡入的暮蝉 |
| 09–16 秒 | 候车室外 | 林声向身后退，开始接近水声 |
| 16–26 秒 | 老樟树下 | 绕树时方向改变，鸟声留在树上 |
| 26–36 秒 | 近岸石滩 | 拍岸声从左侧逐渐移向右侧 |
| 36–44 秒 | 湖上鸟居 | 剩下轻微水面声和逐渐变远的碎浪 |
| 44–54 秒 | 爬升回望 | 机身升到湖面上约 18 米，林声和水声淡去 |

### 实现

- [MinagiFieldDSP.h](Source/MinagiFPV/MinagiFieldDSP.h)用 UE 坐标，单位米。真实岸线布了 15 个点，另有两层贴水的轻声。20 处树冠同时有近处的细响和较远的风声。素材起点、速度和循环长度错开。树莺长句、短答与暮蝉各自择时，声音发出后固定在那棵树上。飞得太远不会触发新叫声。
- 使用三维距离、机头水平朝向、前后方和候车室体积计算立体声增益及高频衰减。门窗留有柔和过渡，飞越屋顶不会触发室内效果。空间处理是简化的双声道近似，没有逐墙声学追踪。位置只影响环境声，配乐不随转向左右移动。
- 《雨後の水凪》是用 OpenAI Sound 为场景创作的 132 秒原创器乐。用稀疏的琴音、温暖的长音和停顿给湖声留位置。游戏开始约 2.35 秒后开始计时播放，结束后随机留出 62–115 秒的空白。B 可暂停与恢复。空白期关掉再打开能提前进入下一轮。
- 独立母带为 48 kHz 双声道 WAV，另附 MP3。运行时读取本地 `Content/Flight/Field.bin` 中的 18 段环境声和 1 首立体声配乐。音库为 24 kHz、16 位 PCM，共 21,427,364 字节。配乐在入库时预先压低个别重音。游戏线程只读入一次，UE 音频线程做重采样、平滑和叠加。录制时共用同一混音实现，每个 60 Hz 模拟帧输出 800 个立体声采样帧。
- [素材与许可](Content/Flight/FieldCredits.txt)含安大略湖岸、林风、Gravity Sound 树叶、奈良树莺、川崎暮蝉的原始链接、作者和处理方式。电机素材沿用[原署名](Content/Flight/RotorCredits.txt)。视频和纯环境声的文件元数据也写入了署名。分享时请附上相应记录。

## 验证

- [游戏键位与输出](Preview/Sound/Checks.txt)共 28 项通过。包括门洞、起飞点安全距离、响应按键、分路开关与电平恢复。为减少打扰，自动监听把本次游戏的总输出临时设为 6%。本机 UE 的 AudioUnit 初始化仍有设备采样率查询警告，主混音器以 48 kHz 双声道实际输出了信号。未改系统音量或设备设置。
- [独立音频测试](Preview/Sound/DSP.txt)覆盖 44.1、48、96 kHz，检查了空白音段、暂停恢复和第二轮进入。在同一高度取样，岸边水声比离岸约 20 米时强 9.5 dB。机头转过 180°，水声的右声道相对左声道由 −3.60 dB 变为 +3.69 dB。
- [录制与解码核对](Preview/Sound/audit.json)涵盖 54 秒、3,240 帧、每声道 2,592,000 个采样。主工程纯环境声和完整混音两次记录的飞行数据逐字节相同，均无碰撞。湖面以上约 0.84–18.29 米。视频为 1440 × 810、60 fps、AAC 双声道。游戏默认混音峰值约 −13.3 dBFS，音轨只在录像结尾加 1.8 秒淡出。试飞录像为固定步长输出，关闭了仪表和图传滤镜，正常启动时均开启。

- [实测帧时](Preview/Sound/profile.json)使用相同的 31 秒基准路线，1440 × 810、内部渲染 90%、60 FPS 上限，气流、图传和仪表开启。两组都开着实时音频设备，游戏内总监听设为 5.5%，保留分路比例。每组 1,860 帧，单次对照结果见下表。
- 试听页在本机回环地址通过浏览器播放测试，六段均可跳转，26 秒的岸边和 16 秒的老樟树位置均能用当前时间切换音轨。配乐以暂停状态进入，保留原来的播放位置。所有媒体均为相对路径，无需常驻服务器。

| 实时对照 | 平均 FPS | P95 帧时 | 最长一帧 | 超过 33.4 ms |
| --- | ---: | ---: | ---: | ---: |
| [完整混音](Preview/Sound/AirSound23.csv) | 59.9 | 16.72 ms | 26.34 ms | 0 |
| [仅电机](Preview/Sound/QuietSound23.csv) | 59.9 | 16.72 ms | 25.72 ms | 0 |

### 本机复测

可执行文件使用 UE 5.9 的本机游戏模式。保留 02.2 于 `Proof/Glide022/Start60.command`。测试工具依赖 Apple Clang、Python 3、NumPy 和 FFmpeg。请在工程目录运行，录制时使用未占用的名称。连续录制 3,240 张图前请为中间文件预留约 6 GB 的空间。

```sh
./Tools/build.sh
./Start60.command -unattended -FullStdOutLogOutput -MinagiCheck -MinagiAirCheck -MinagiSoundCheck -MinagiMeter -MasterGain=0.06 -Variant=LocalCheck
bash Tools/rotor_take.sh ListenMovie movie listen -MinagiClean
bash Tools/rotor_take.sh ListenNature tour listen -MinagiClean -RotorGain=0 -MusicGain=0
MINAGI_LISTEN=1 MINAGI_MONITOR_LEVEL=0.055 MINAGI_TARGET=60 bash Tools/profile.sh AirLocal QuietLocal
python3 -B Tools/summary.py AirLocal QuietLocal
```

使用新目录做音频复核。以下步骤不会更换正式试听文件。读取同一份音库时，`field_test` 单独输出每一路的波形。`field_verify.py` 核对时长、声道、采样峰值、爬升衰减、四路求和与纯环境重放，同时输出试听页所用的电平和航高。

```sh
mkdir -p Proof/FieldLocal/Buses
xcrun clang++ -O3 -std=c++20 Tools/field_test.cpp -o Proof/FieldLocal/check
Proof/FieldLocal/check Content/Flight/Field.bin
Proof/FieldLocal/check Content/Flight/Field.bin Proof/FieldLocal/Buses Proof/ListenNature/flight.csv
cp Proof/ListenMovie.mp4 Proof/FieldLocal/Flight.mp4
cp Preview/Sound/AfterRain.{wav,mp3} Proof/FieldLocal/
ffmpeg -n -v error -f f32le -ar 48000 -ac 2 -i Proof/ListenNature/mixer.f32 \
  -af "afade=t=out:st=52.2:d=1.8" -c:a libmp3lame -q:a 1 \
  -metadata comment="$(cat Content/Flight/FieldCredits.txt)" Proof/FieldLocal/Nature.mp3
python3 -B Tools/field_verify.py --nature Proof/ListenNature --buses Proof/FieldLocal/Buses \
  --flight Proof/ListenMovie --out Proof/FieldLocal
```

只需游戏文件就能运行。若要重建音库，可将署名表中的五份原始录音按顺序命名为 `Ontario.ogg`、`Canopy.ogg`、`Rustle.wav`、`Nara.ogg`、`Evening.ogg`，在本机放入 `Proof/Field23` 后运行以下命令。当前工程已保留所用原录音。音库构建使用已校正的独立 WAV 母带。

```sh
python3 -B Tools/field_bank.py Proof/Field23 Preview/Sound/AfterRain.wav --out Proof/Field23/Local.bin
cmp Content/Flight/Field.bin Proof/Field23/Local.bin
```

