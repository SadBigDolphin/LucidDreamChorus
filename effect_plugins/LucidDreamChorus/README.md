# Lucid Dream Chorus 0.1.0

Melancholy Dolphin · Windows x64 · VST3 · JUCE 9

## 安装与试听

将整个 `Lucid Dream Chorus.vst3` 文件夹复制到 `C:\Program Files\Common Files\VST3\`，在宿主中重新扫描插件并将它插入音频轨道。请保留文件夹内的 Contents 目录。插件支持单声道和立体声输入输出。

`Audition` 中是同一段电钢琴和弦的三次渲染。连续对比文件依次播放干声、Moonlit Glass 和 Northern Lights，每段 9 秒，按双声道 RMS 匹配至 −23 dBFS。三个独立 WAV 保留原始电平。

## 使用

- 先听 01 Moonlit Glass。拖动月亮控制 DREAM，改变深度、漂移、延迟分散、宽度与音色。归零可听到旋钮原本的设置。
- 选择 02 Northern Lights 进入三频段模式。拖动湖面上的分频点或频率标签。点击 LOW、MID、HIGH 按钮编辑对应频段，S、M、B 分别为独听、静音、旁通。
- 六个算法按钮会同时载入建议声部数。Analog 采用滤波、三角波混合调制和饱和模拟 BBD 的音色特点。Organic 使用各声部独立的随机漂移。
- Band Mix 控制选中频段的干湿比。Global Mix 控制整条效果链。三频段以相位匹配的分频重合信号为干声，Global Mix 归零时仍有分频相移。使用右上角 ON/OFF 进行原始信号旁通。
- Advanced 提供漂移、左右相位、声部分散、交叉反馈、饱和、波形与节拍同步。Sync 启用后替代手动 Rate，按四拍一小节换算，未收到宿主速度时使用 120 BPM。
- 双击旋钮恢复默认值。Link bands 可将拖动设置应用到三段。Copy 和 Paste 复制所选频段的音色参数。A/B 对比和剪贴板仅在当前编辑器窗口内有效。工程保存当前活动参数。
- Single 和 Multiband 分别保留参数。切换工厂预设会重置两套音色设置，保留输入、输出和电源状态。大幅增加反馈或增益时请留出电平余量。

## 重新构建

在工作区根目录的同一个 PowerShell 会话执行以下命令。

```powershell
./Enter-DevShell.ps1
$b = 'effect_plugins/LucidDreamChorus/build'
cmake -S . -B $b -G "Visual Studio 18 2026" -A x64 -DLDC_BUILD_TESTS=ON
cmake --build $b --config Release --target LucidDreamChorus_VST3 LucidDreamChecks LucidDreamPreview --parallel 1 -- /nr:false
$r = "$b/effect_plugins/LucidDreamChorus"
$a = 'effect_plugins/LucidDreamChorus/Audition'
& "$r/LucidDreamChecks_artefacts/Release/LucidDreamChecks.exe" "$r/LucidDreamChorus_artefacts/Release/VST3/Lucid Dream Chorus.vst3" $a
& "$r/Release/LucidDreamPreview.exe" $a
python effect_plugins/LucidDreamChorus/Tests/compare.py
```

LucidDreamChecks 从磁盘扫描并加载 VST3，验证身份、单声道与立体声、状态恢复、六种算法、分频响应、旁通和自动化，导出 48 kHz / 24 bit WAV。LucidDreamPreview 使用同一份编辑器代码离屏渲染两个界面。背景全部由 JUCE 绘图代码生成。
