# 水凪駅 · FPV 02.1 雨后低飞

[60 FPS 试飞](Start60.command)　·　[原启动方式](Start.command)　·　[同步分屏](Preview/Ground/Wipe.mp4)　·　[拖动对照](Preview/Ground/index.html)　·　[净画面](Preview/Ground/Pass.mp4)　·　[图传与仪表](Preview/Ground/Radio.mp4)　·　[评审所用初剪](Preview/Ground/FirstPass.mp4)

这一轮从两个低头视角开始。第一张在两把长椅之间，向下约 32°。第二张在东侧老樟树旁，向下约 31°。根据用户截图里的仪表读数和场景标志重建了机位。这两个机位近似原截图。所有新旧版对照则使用同一组相机坐标、视角和画幅。

[两处地面原图对照](Preview/Ground/BeforeAfter.jpg)　·　[开启图传与仪表的对照](Preview/Ground/BeforeAfterHUD.jpg)。两张图均为左侧 UE 02，右侧 UE 02.1。

## 先看这四处

| 机位 | 观察重点 |
| --- | --- |
| [候车室 · 301](Preview/Ground/index.html#301) | 拖到两端看原来横跨地面的三角块。再看椅脚、碎屑和几条分叉裂缝。 |
| [东站台 · 302](Preview/Ground/index.html#302) | 看绣球与轨道之间的大斜面有没有消失。树根附近仍有真实的上拱，树影的位置沿原来的太阳方向。 |
| [门外 · 324](Preview/Ground/index.html#324) | 贴地检查缺口、露出的砂砾和边石下的植物。选择 Blender 对比可看原场景。 |
| [湖面 · 322](Preview/Ground/index.html#322) | 第一轮回转时山脊下有一条透出天空的白线。对照远山和水中的山形。 |

对照页有 11 个机位。第一栏用不带仪表和图传的镜头检查地表，第二栏切换视频，第三栏显示实际游戏图传。新开的游戏窗口会加载本轮资源，旧窗口不会自动热更新。键位、起飞点、飞行手感和仪表布局保持原状。按 F 切图传，H 切仪表。

## 两位评审看了什么

先改完两处地板，再用 UE 游戏相机录制 31 秒的[第一轮修复录像](Preview/Ground/FirstPass.mp4)。两份独立评审使用同一个文件。没有把用户桌面、网页侧栏或账号信息交给外部审片工具。

* **只读子进程**使用 GPT-6.3 Astra，推理档位为 ultra。它核对了 20 张筛查图、旧版与 Blender 对照图，另外从 MP4 直接抽查了 45 个以上时刻。它判断两处原来的跨面明暗都通过了，但在穿门后找到了另外两块暗三角，回转时还看到了远山漏光。
* **Claude Code** 选择 Opus 和 max，实际返回模型为 `claude-opus-4-8`。它看到从上述 MP4 解码的 20 张图，包含 102 格、98 个不同帧位，只有网页搜索和读取权限。三次网页直连均遇到证书错误，公开作品对照依据搜索摘要。下文列出的制作文章由主进程另行核对。Claude 的意见用于判断材质观感，不能证明逐帧连续性、模型拓扑或飞行性能。

[抽帧清单和文件摘要](Preview/Ground/Data/Review/frames.json)　·　[门外第 413 帧](Preview/Ground/Data/Review/full_0413.jpg)　·　[树下第 591 帧](Preview/Ground/Data/Review/full_0591.jpg)　·　[近柱第 1368 帧](Preview/Ground/Data/Review/full_1368.jpg)

两份意见有两处分歧。Claude 没在抽帧里认出硬三角，子进程标记了第 413 帧的具体位置。回到这帧核对后，门外靠轨道的两块板确实需要修复。Claude 还把贴地叶片读成平面贴花，检查源网格发现已有弯曲的叶面。因此保留原有几何，检查叶尖离地距离和不同光照层的叠加。

## 逐段处理

| 初剪时间 | 评审看见的问题 | 复核与修改 |
| --- | --- | --- |
| 0–5.9 秒 | 两人都认为大枫叶太像秋天。Claude 指出落叶显平、椅脚缺少接触感。子进程还提到水泥上有云团般的斑块。 | 源文件中已有卷曲的叶面。保留散落位置，743 组中有 409 组换成折脊、短梗和虫蚀边的樟叶。按离地高度烘入近接暗部，减弱中等尺度色斑和橙红色。把近裁剪距离从 10 厘米缩到 3.5 厘米，避免 106° 广角下椅边被切开。 |
| 6.55–9.25 秒 | 子进程在门外两块铺板上发现三角暗斑，缝底像黑口，路边有尖锐绿片。 | 限制九块铺板简化时的几何误差，锁定边缘。按原板缺口生成小砂砾，用更亮的湿砂填底。保留攀缘植物和缝边小草的完整叶片。 |
| 9.5–13.5 秒 | 两人都把树下的孤立白斑读成了泼漆。 | 根据真实铺面高度，从边界向内计算低洼区，再限制积水范围。湿边变暗，中心细法线减弱，反光随视角和天光变化。保留破开的根部结构。 |
| 11.8–17.3 秒 | 花后过黑、绣球和长段轨顶太亮。 | 只在东侧近地灌木里提起部分背光叶，花球色调随位置变化。沿钢轨打断连续高光，让磨亮和暗锈交替。 |
| 18.5–23 秒 | 两柱水线规律，紧贴柱脚的水像静镜。 | 根据两根柱子在水面处的真实截面加入水线深浅和局部小波。离柱中心约 1.24 米后这一项归零，湖上仍保留远山与鸟居倒影。 |
| 24.95–31 秒 | 山脊下的亮线随回转移动，水里也看得见。原片结尾的横梁压住了候车室。 | 南北两组山体采样密度不同，修正六条边界，让细边和粗边共享世界坐标。飞过鸟居后提前转向，向侧面爬升。终版两段片共用一条航线，初剪只在穿过鸟居前适合按秒对照。 |

## 第二轮检查

同一个只读子进程复核了[中间版本](Proof/PaveClean.mp4)和该文件的 20 张抽帧图，还直接从视频抽看了回转等片段。候车室、东站台、正门外铺板都通过了。花后的叶层重新可辨，回望时站房和鸟居已经分开，山脊的亮线没有再出现。后续调整又检查了下列细节。

| 位置 | 从画面追到的原因和处理 |
| --- | --- |
| 约 0.4 秒，右下侧的卷叶 | 旧叶的阴影留在光照图上，叠上新叶的近接暗部，形成一团黑晕。重烘时去掉两组旧地面落叶。新叶降低卷曲幅度，接触只取最贴地的几毫米。椅面和窗沿上的叶子保留原有高度。 |
| 约 9 秒，站前转弯 | 旧一米网格上的草从九块新板的中央穿了出来。按实际缝底重放 147 片草叶，实测有 105 片移动超过 10 厘米。同时移除另一批重复导出的草、碎石和苔斑，共 42,268 个三角面。修正了裂纹两层细条朝下的法线，并区分湿边与缝芯。 |
| 约 10–14 秒，树根外沿 | 上轮的白斑已经消失，但积水和树影容易混在一起。保留两处低洼，增加湿暗边缘和低视角天光的反差。 |
| 约 22 秒，柱脚 | 保留向阴一侧较厚的苔层，削薄迎水侧几段。调整颜色、浸痕与贴近柱子的水光。两根木柱的主体保持原位。 |

局部对照可直接放大查看[椅旁卷叶](Preview/Ground/Leaves.jpg)、[树荫里的积水](Preview/Ground/Puddle.jpg)和[鸟居水线](Preview/Ground/Waterline.jpg)。第一张左边为上轮，右边为本轮，另两张上方为上轮，下方为本轮。[板缝位置检查](Preview/Ground/Data/joints.json)记录了草叶移回缝底后的结果。

**交付复核**　同一只读评审重新看了[净画面](Preview/Ground/Pass.mp4)的 20 张筛查图，另从 MP4 补看了 14 个时刻。两张截图和门外新发现的折面均未复现。8.8 至 9.35 秒的三簇草回到了缝里，落叶下的黑晕已消退。树下的湿亮区、柱脚的浸痕和回转时的山脊都通过了这条航线的复核。该结论只覆盖这次录制能看到的区域。

## 地面与镜头

旧版为了控制面数大幅简化地表。坑边和顶面共享平滑法线，原本局限于小缺口的明暗变化被插值到很长的三角形上。树下的裂缝、翘边和潮湿属性也没有分别传给 UE。修复保留所有可通行区域的原始轮廓，独立计算朝上的铺面和陡直断面。门前有单独的边界约束，倒影和太阳阴影使用便宜的简化外形。

| 部位 | 实机可见网格 | 材质来源与控制 |
| --- | ---: | --- |
| 候车室砂浆地面 | 12,858 个三角面 | 原场景第 66 帧的表面光色、石灰细孔、磨损与门边的潮印 |
| 樟树下东侧铺面 | 70,512 个三角面 | 原有裂口沉积、翘边、湿度三个通道，加上低洼积水和根部接触 |
| 正门外九块铺板 | 99,842 个三角面 | 独立的光色图，保留板边破损。另有约 8,500 粒局部碎石，只在近距离绘制 |

光色图分别为 4096 × 2048、4096 × 2048、4096 × 1024。材质用独立的法线与粗糙度贴图补足近景颗粒，第二层改变方向与尺度。地表局部受光来自固定的初夏午后，移动相机会改变倒影和高光。若将来要换太阳方向、挪动长椅或大幅改动树冠，需重烘相关区域。站台积水用高度、遮罩及天光近似，湖面才使用实时镜面相机。

图传滤镜在色调映射后处理，保留轻微镜头畸变、暗角和信号噪点。横向混合邻近像素的色度，中心区域尽量保留亮度细节。仪表在这之后绘制。地面检查和图传录像都来自同一 UE 关卡，视频没有补帧、替换天空或后期修图。

## 画面和性能各自怎么检查

这次录制的游戏窗口为 1440 × 810，每段 31 秒。引擎按 1/60 秒推进一次，导出 1,860 个画面，再用 H.264 编码。这个方法在显卡忙于写帧时也能保留精确的航线。实际游玩帧率单独测量。

* [原版](Preview/Ground/Original.mp4)、[净画面](Preview/Ground/Pass.mp4)和[图传](Preview/Ground/Radio.mp4)的 32 个采样位置与航向逐项相同，全程无碰撞。分屏在两段净画面间移动分界线，左边始终为原版，右边为返修后。初剪仅用来核实两位评审提出的问题。
* 五个文件都检查了时间戳与解码图像。全部 9,300 帧都在正确时间点，相邻画面没有出现亮度缩略图完全相同的情况。用[分屏两侧的抽查](Preview/Ground/Data/wipe_check.json)对齐首帧、末帧及中间 18 帧，避开文字和分界线。两侧与各自原片逐像素对比，单侧最大平均亮度误差为 0.91 级以内，量程 0 到 255。
* [版本记录](Preview/Ground/Data/versions.json)保存两套资产、配置、几何和光照图的摘要。[操作与碰撞自检](Preview/Ground/Data/verification.txt)通过 12 项。自检中的 60.67 米穿越段没有碰撞，另有故意撞向月台和鸟居的单项检查。
* 场景主视角可见部分共 8,466,505 个三角面。把分布过宽的树干、藤叶、碎石等按空间分组，便于镜头只朝一侧时跳过画外物体，再重排三角面和顶点，提高显存读取效率。保留原材质边界、细节距离和 2048 阴影分辨率上限。测试过 1536，三条路线的 P95 帧时改善均不足 0.2 毫秒，选择保留细枝阴影。
* [网格检查](Preview/Ground/Data/geometry.json)在这次重排前后逐三角面对比坐标、朝向、法线、纹理坐标、顶点颜色和光照。连同阴影及镜面简模，9,493,073 个三角面全部匹配。独立检查的六条山脊交界线坐标误差均为零。

### 帧时间怎么读

[试飞页](Preview/Ground/index.html)下方的「飞行实测」可切换常规与 60 FPS 上限两组。常规表下的曲线有两种看法。选择「最慢帧」再按「在图传录像中查看」，会停在这一秒里返修版最慢的那一步。选择「P95 帧时」会停在这一秒的中间。每段按相同的 60 个飞行控制步骤分组，录制和测量在不同进程中分别完成。P95 表示 95% 的帧都能在该时长以内完成，数值越小越好。

* Apple M1 Max、UE 5.9 的 Metal SM5 游戏窗口，1440 × 810，内部渲染 90%，图传和仪表均开启。两版使用同一套飞行输入。每次启动预热 240 帧，随后按游戏线程连续两次计时的差值记录全帧耗时。测速时不截图、不编码。平均帧率按总帧数除以总耗时。所有长帧都计入。
* 常规组实际读回的 `t.MaxFPS` 和 `r.VSync` 都是 0。仍可看到帧间隔接近 16.67 毫秒的阶段。核对本机 UE 5.9 的 `MetalViewport.cpp` 及 Apple 的 [displaySyncEnabled](https://developer.apple.com/documentation/quartzcore/cametallayer/displaysyncenabled?language=objc)，窗口显示还会受到系统刷新节奏影响。这里计的是引擎处理帧的速度，不能据此推断显示器实际呈现了相同数量的不同画面。[Epic 的性能分析说明](https://dev.epicgames.com/documentation/unreal-engine/introduction-to-performance-profiling-and-configuration-in-unreal-engine)也区分了渲染和显示瓶颈。
* 测试开始时原试玩窗口仍在运行。[双窗口贴地测试](Preview/Ground/Data/simultaneous.json)每版 1,860 帧，原版平均 61.6 FPS、P95 24.18 毫秒，返修后 65.0 FPS、P95 23.07 毫秒。原窗口于 21:52:35 UTC 开始退出，第一场单窗口实测于 21:52:45 UTC 开始采样，双窗口结果与下方单窗口结果分开统计。

### 单窗口三轮实测

常规组交替测试两版，合计 33,480 个帧时间。每行每版均含 5,580 帧。[每轮明细](Preview/Ground/Data/timing.json)保留了 GPU 与游戏线程两种计时。[地面分段曲线数据](Preview/Ground/Data/ground_timing.json)以每 60 步为一段，每版每段共 180 帧。

| 路线 | 平均 FPS，02 → 02.1 | P95 毫秒，02 → 02.1 | 返修版 P99 毫秒 | 返修版最慢帧，毫秒 | 返修版超过 33.4 毫秒 |
| --- | ---: | ---: | ---: | ---: | ---: |
| 贴地与树根 | 70.4 → 70.6 | 16.88 → 16.91 | 17.46 | 50.87 | 2 |
| 穿门与湖岸 | 83.2 → 63.4 | 16.77 → 17.11 | 17.56 | 1,011.54 | 1 |
| 山路与树冠 | 73.0 → 70.6 | 16.88 → 16.89 | 17.38 | 1,020.49 | 2 |

贴地画面增加了细节，常规组两版的帧率与慢帧数接近。穿门的平均值差距最大。原版前两轮为 96.5、96.6 FPS，后一轮 65.1。返修版第一轮 71.5 FPS，后两轮均为 60.0。原版和返修版处于接近 60 Hz 的时间比例很不一样，因此不能直接把平均值差额都算作新增地面细节的成本。

常规组中原版和返修版各有两次约一秒的停顿，均出现在穿门和山路。四次发生的位置不同，前 60 帧的中位耗时都在 16.7 毫秒附近，后 60 帧在 10 至 13 毫秒之间。游戏线程和 GPU 采样不同步，现有数据无法确认是哪一步导致了等待。[长帧前后的记录](Preview/Ground/Data/frame_events.json)保留了所有超过或等于 100 毫秒的样本。

### 同一帧率上限下的对照

额外用同一 60 FPS 上限测每条路线各一次，游戏读回值为 60。画质设置、渲染比例和按键不变。每条路线每版 1,860 帧。[本组全部数据](Preview/Ground/Data/paced.json)与常规组分开保存。

| 路线 | 平均 FPS，02 → 02.1 | P95 毫秒，02 → 02.1 | 最慢帧毫秒，02 → 02.1 |
| --- | ---: | ---: | ---: |
| 贴地与树根 | 60.0 → 60.0 | 16.72 → 16.72 | 17.34 → 18.59 |
| 穿门与湖岸 | 60.0 → 60.0 | 16.72 → 16.73 | 22.09 → 19.30 |
| 山路与树冠 | 60.0 → 60.0 | 16.73 → 16.70 | 24.46 → 16.80 |

这组测试中，三条航线都没有超过 33.4 毫秒的帧。两版得到接近的帧时间，说明此机器在本轮设置下有能力实时飞完这些区域。推荐用 [Start60.command](Start60.command) 在 60 Hz 屏幕上检查，额外参数只作用于本次进程，原版启动脚本、系统刷新率和画面质量不变。

### 连续五圈的检查

专门复测常规组中发生过长帧的穿门与湖岸路线。每次只启动一次 UE，连续跑五圈，按固定飞行输入计时。每组 9,300 帧、20 个位置检查点，路径匹配且无碰撞。第二组从新启动脚本启动，UE 读回的上限为 60。

| 入口 | 平均 FPS | P95 毫秒 | P99 毫秒 | 最慢帧，毫秒 | 超过 33.4 毫秒 |
| --- | ---: | ---: | ---: | ---: | ---: |
| [常规](Preview/Ground/Data/continuity.json) | 59.7 | 17.47 | 17.91 | 1,019.55 | 8 |
| [60 FPS](Preview/Ground/Data/continuity60.json) | 59.9 | 16.73 | 16.82 | 31.14 | 0 |

常规组首次出现长帧的位置为第 917 步。五圈复测的这个位置均没有复现，另在第五圈第 864 步出现过一次长帧。第二组全程没有约一秒的停顿。[常规逐帧数据](Preview/Ground/Data/LineLong.csv)与[限制 60 FPS 的逐帧数据](Preview/Ground/Data/LineSteady.csv)都从 0 编号。两组测量反映本机当时的状态，无法保证每次都能保持相同的帧时间。

另用独立副本[检查窗口可见性的影响](Preview/Ground/Data/window_test.json)。隐藏测试窗口后帧间隔从约 16.7 毫秒降到约 12 毫秒，但最慢一帧只有 26.24 毫秒。再短暂遮挡测试窗口四次，最慢一帧为 24.76 毫秒。两次实验都没能复现一秒停顿，因此无法仅凭窗口可见性作出归因。正式游戏没有加入测试窗口逻辑，也没有开启跳过画面提交的选项。

## 公开作品与技术核对

* 以 [Lorenzo Drago《越中大門駅》](https://subjectn.artstation.com/projects/3qBzaY) 和[作者的制作分解](https://gamesartist.co.uk/etchu-daimon-station/)核对近距离站台。这里把水泥损伤、颗粒、湿边和反光分开控制，避免一张噪声图同时决定所有层。
* [Kaizoe 公开的木站画面](https://x.com/CG_kaizoe/status/1951607014662291504)和[嵌有原帖的 80 Level 文章](https://80.lv/articles/step-inside-this-blender-made-japanese-countryside-wooden-train-station)用于核对盛夏的木墙、透光和室内外色差。[Kyle Chansler《下灘駅》](https://chanse.artstation.com/projects/QnEbDE)用于对照临水站台、钢轨和草丛的尺度。
* [Tony Kelly 的日本雨景制作](https://80.lv/articles/making-a-rainy-japanese-environment-in-unreal-engine-5)提供了湿润材质和积水分开控制的思路。[Artem Ostapchuk 的林间神龛](https://80.lv/articles/breakdown-tranquil-forest-shrine-environment-inspired-by-ghost-of-tsushima)用于检查暗处植被与旧漆。[Candy Yi 的 Mountain Sanctuary](https://80.lv/articles/this-breathtaking-scene-with-traditional-japanese-buildings-was-created-using-custom-pcg-tools)补充了 2026 年 12 月的林地、藤蔓和落叶分布案例。只参考作品和作者的工艺说明，模型和纹理沿用本项目资源。
* 镜头对照看了 [Hubert Mika 的 UE5 实时摄影机效果](https://80.lv/articles/imperfecter-ue5-s-post-process-toolkit-is-out-now)。本项目沿用自己的图传材质，减少画边的红蓝分离，把引擎的色差强度从 0.78 降至 0.43。可以用钢轨边缘和门框检查效果，仪表文字仍保持清晰。无需安装第三方滤镜。
* 材质与性能分别参考 Epic 的[近景细节纹理](https://dev.epicgames.com/documentation/en-us/unreal-engine/adding-detail-textures-to-unreal-engine-materials)、[后处理材质](https://dev.epicgames.com/documentation/en-us/unreal-engine/post-process-materials-in-unreal-engine)、[可见性与剔除](https://dev.epicgames.com/documentation/en-us/unreal-engine/visibility-and-occlusion-culling-in-unreal-engine)和 [meshoptimizer 的处理顺序](https://github.com/zeux/meshoptimizer#core-pipeline)。

## 在本机复查

直接试飞只需要 [Start.command](Start.command) 和本机的 UE 环境。对照页可离线打开。返修前的工程留在本机 [Proof/Threshold02](Proof/Threshold02/Start.command)。如果原窗口一直开着，请另开一次新版查看变化。

下列命令在 FPV02 目录下运行。每次录制用新的名字。完整录制会写入 1,860 张无损临时帧，每条航线需预留约 3 GB。

```sh
bash Tools/paving_views.sh ReviewClear
bash Tools/paving_views.sh ReviewLink link
bash Tools/paving_film.sh movie ReviewPass
bash Tools/paving_film.sh movie ReviewFPV link
bash Tools/profile.sh PaveCheck LineCheck GroveCheck
python3 -B Tools/summary.py PaveCheck LineCheck GroveCheck
MINAGI_LAPS=5 bash Tools/profile.sh LineRepeat
MINAGI_TARGET=60 bash Tools/profile.sh Pave60 Line60 Grove60
```

要改场景时，在保留中间数据的工作副本内按以下顺序处理。第 15 版的 Blender 原件、`Bake/` 下的原始网格、`Proof/` 下的调查记录和 `Tools/Textures/` 等源数据只保存在本机。运行游戏无需重新烘焙。

1. 在 Blender 后台以第 15 版为输入运行 [support.py](Tools/support.py)，并用 [cement_bake.py](Tools/cement_bake.py) 单独烘焙三段地表。原件无须保存。只改一处时可在 `--` 后指定 `Indoor`、`Court` 或 `Apron`。
2. 用本机 Blender 内置的 Python 依次运行 [paving_textures.py](Tools/paving_textures.py)、[foot.py](Tools/foot.py) 和 [assemble.py](Tools/assemble.py)。组装时根据板缝重放草、碎砂并修剪柱脚。用 [runoff.py](Tools/runoff.py) 更新积水和接触遮罩。
3. `bash Tools/bake-light.sh 56 7` 用 Embree 计算每顶点可见度，最后 [realtime.py](Tools/realtime.py) 写出配对的 `Minagi.bin` 与 `Minagi.sun`。二者必须一起更新。用 `--reference` 另存重排前的版本，再用 [ground_checks.py](Tools/ground_checks.py) 比较两个目录下的三角面与顶点属性。
4. 通过 UE 的 Python 命令行运行 [art.py](Tools/art.py)。用 `-surfaces=` 指定逗号分隔的材质名，省略 `M_` 前缀。对已经导入、需要刷新的纹理，逐个添加 `-redraw=ScanIndoor` 等参数。保留已编译的 UE 材质资产供直接运行。
