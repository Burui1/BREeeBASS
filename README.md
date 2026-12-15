# Harmonic Bass Enhancer

一个面向 Windows x64 / FL Studio 的 C++17、JUCE、CMake VST3 低频谐波增强器。它通过低频波形整形生成谐波，让低音在小型扬声器上更容易被感知；不生成次谐波，也不包含 Waves 源码或声称复刻其未公开的 DSP。

## 当前版本

- 单声道与立体声处理；32–256 Hz 四阶 Linkwitz–Riley 平滑分频。
- 对分离出的低频执行非线性整形，并从整形结果中提取非线性谐波残差。
- Original Bass `IN` / `OUT` 只控制原始低频是否混回；输入的高频部分始终保留。
- Intensity 范围 -24 至 +24 dB，使用独立的非线性映射曲线。
- 输出 Gain 范围 -60 至 0 dB；-60 dB 对应静音，界面显示为 −∞。
- 频率、强度、增益、Original Bass 和旁通切换均做短时平滑，减少切换爆音。
- JUCE 参数树提供宿主自动化、工程状态保存和恢复。
- 左右声道独立峰值表、峰值保持和 Clip 指示。电平监测不会改变声音；当前没有限幅器或隐藏的输出保护。
- 定制 JUCE 界面，采用深石墨、蓝色、琥珀色和青绿色。

这是可继续调音的首版行为模型。需要用不同音高、乐器和播放系统做听感对照后，才能判断谐波平衡与强度曲线是否达到目标。

## Windows 构建

需要 Windows 10 或更新版本、CMake 3.22+，以及带有“使用 C++ 的桌面开发”工作负载的 Visual Studio 2019 或更新版本。首次配置时，CMake 默认会获取 JUCE 9.0.2；也可以用 `JUCE_DIR` 指向已有的 JUCE 源码目录或 CMake 包。JUCE 官方仓库说明了 CMake 接入方式及 Windows 构建要求：[JUCE 官方仓库](https://github.com/juce-framework/JUCE)。

在项目目录的 PowerShell 中运行：

```powershell
cmake -S . -B build -G "Visual Studio 17 2022" -A x64
cmake --build build --config Release --target HarmonicBassEnhancer_VST3
```

也可以将工程放入私有 GitHub 仓库。`.github/workflows/build-vst3.yml` 会在提交到 `main` / `master` 时构建 VST3，并把 `.vst3` bundle 作为 Actions artifact 保存；构建结束后，从该次运行的 Artifacts 下载即可。

生成的插件位于：

```text
build/HarmonicBassEnhancer_artefacts/Release/VST3/Harmonic Bass Enhancer.vst3
```

将 VST3 bundle 复制到 `C:\Program Files\Common Files\VST3`，然后在 FL Studio 中重新扫描插件。工程同时生成 Standalone 目标，方便本地试听。

如使用本地 JUCE 源码目录：

```powershell
cmake -S . -B build -G "Visual Studio 17 2022" -A x64 -DJUCE_DIR="C:/path/to/JUCE"
```

## DSP 结构

每个声道通过两组串联的二阶 Butterworth 低通和高通滤波器分频，形成 Linkwitz–Riley 四阶分支。低频分支进入奇对称波形整形器；线性分量在整形组合中抵消，保留非线性谐波残差。残差与高频分支混合；Original Bass 设为 `IN` 时再加回原始低频。输出级只有 Gain 与电平监测，不会限幅。

该处理链是基于公开行为描述构建的近似实现。Waves 没有公开 RBass 的完整源码和内部参数，因此本项目不声称使用或复刻原版算法。

## JUCE 许可

JUCE 模块采用 AGPLv3 与商业 JUCE 许可双重授权。[JUCE 许可说明](https://github.com/juce-framework/JUCE/blob/master/LICENSE.md)。请根据插件的源码公开与分发方式选用相应许可；闭源商业分发可能需要商业许可。构建时会获取 JUCE，本项目目录中不包含 JUCE 源码。
