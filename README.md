# Lucid Dream Chorus

Melancholy Dolphin · Windows x64 · VST3 · v0.1.0

[下载 Windows VST3 安装包](https://github.com/SadBigDolphin/LucidDreamChorus/releases/tag/v0.1.0) · [使用说明与构建步骤](effect_plugins/LucidDreamChorus/README.md)

这款立体声合唱效果器提供六种合唱算法和八个工厂预设。拖动月亮调节 DREAM，改变音高漂移和立体声宽度。切换到三频段模式后，可以拖动湖面上的分频点，为低、中、高频分别选择算法和声部数。

## 从源码构建

将 JUCE 放在本仓库根目录的 `JUCE/` 中，确保存在 `JUCE/CMakeLists.txt`。本版本使用 JUCE 9.0.7、Visual Studio 2026 x64 和 CMake 构建。打开 PowerShell 并在仓库根目录运行以下命令。

```powershell
./Enter-DevShell.ps1
$b = "effect_plugins/LucidDreamChorus/build"
cmake -S . -B $b -G "Visual Studio 18 2026" -A x64
cmake --build $b --config Release --target LucidDreamChorus_VST3 --parallel 1 -- /nr:false
```

按照使用说明中的测试步骤，可以生成干湿声对比音频及单频段、三频段界面预览。
