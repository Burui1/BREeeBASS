# Harmonic Bass Enhancer

一个面向 Windows x64 / FL Studio 的 C++17、JUCE、CMake VST3 低频谐波增强器。它以 Waves 公开的 RBass/MaxxBass 行为说明和专利中披露的谐波生成架构为参考，生成与低频相关的上方谐波；不生成次谐波，也不包含 Waves 源码或声称复刻其未公开的 DSP。

## 当前版本

- 单声道与立体声处理；32–256 Hz 四阶 Linkwitz–Riley 分频。
- 低频分支进入递归反馈谐波生成器：低频与延迟的反馈信号相乘，逐级生成相关谐波；反馈和输出高通抑制直流、低频泄漏与无用的互调成分。
- 平滑的输出包络控制反馈深度，限制不同输入电平下谐波量的过度变化。
- Original Bass `IN` / `OUT` 只控制原始低频是否混回；输入的高频部分始终保留。
- Intensity 范围 -24 至 +24 dB，控制生成谐波的输出电平。
- 输出 Gain 范围 -60 至 0 dB；-60 dB 对应静音，界面显示为 −∞。
- 频率、强度、增益、Original Bass 和旁通切换均做短时平滑，减少切换爆音。
- JUCE 参数树提供宿主自动化、工程状态保存和恢复。
- 左右声道独立峰值表、峰值保持和 Clip 指示。电平监测不会改变声音；当前没有限幅器或隐藏的输出保护。
- 仿照 RBass 信号流布局的定制界面：原低音表、中央强度推杆、谐波表、增益旋钮、立体声输出表，以及底部频率滑杆。

当前递归生成器参考的是公开专利中的 MaxxBass 技术架构描述；RBass 的实际 DSP 参数和后续改进没有公开。它仍是独立的近似实现，尚未经过与 RBass 的同素材响度匹配听感对照，不能据此声称音色已经复刻。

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

## DSP 依据与结构

每个声道通过两组串联的二阶 Butterworth 低通和高通滤波器分频，形成 Linkwitz–Riley 四阶分支。低频分支与一采样延迟的反馈信号相乘，再经低频反馈高通和受包络控制的增益回送，形成逐级谐波；单独的输出高通抑制设定频率以下的内容。生成谐波与高频分支混合；Original Bass 设为 `IN` 时再混回原始低频。输出级只有 Gain 与电平监测，不会限幅。

Waves 的用户指南说明 RBass 使用 MaxxBass 专利技术，并解释 Freq、Intensity 和 Original Bass 的行为。相关专利公开了递归谐波反馈、输出高通和包络控制等一种实现路径；该专利不是 RBass 当前产品的完整源码或内部参数。参考资料：[RBass 用户指南](https://assets.wavescdn.com/pdf/plugins/renaissance-bass.pdf)、[Waves 对 RBass 与 MaxxBass 的说明](https://www.waves.com/bass-plugins-and-sub-enhancers-compared)、[US5930373A 专利](https://patents.google.com/patent/US5930373A/en)。

## JUCE 许可

JUCE 模块采用 AGPLv3 与商业 JUCE 许可双重授权。[JUCE 许可说明](https://github.com/juce-framework/JUCE/blob/master/LICENSE.md)。请根据插件的源码公开与分发方式选用相应许可；闭源商业分发可能需要商业许可。构建时会获取 JUCE，本项目目录中不包含 JUCE 源码。

