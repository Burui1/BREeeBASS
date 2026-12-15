# BREee PhantomBass

Psychoacoustic harmonic bass enhancer VST3/Standalone plugin (RBass-style) built with JUCE & CMake.

## Improvements in this version
- **Envelope-Normalized Harmonic Multiplier**: Normalizes the low-band signal before recursive harmonic multiplication and restores the original envelope afterwards, preserving rich upper harmonics (2f-7f+) at `0 dB` Intensity.
- **2nd-Order Output HPF + Protective LPF**: Prevents 24 dB/oct attenuation of 2nd/3rd harmonics near the crossover while taming extreme high-frequency aliasing.
- **Cached Crossover Coefficients**: Eliminates per-sample trigonometric recalculation when `Frequency` is steady.
- **UI & Encoding Fixes**: Cleanly separated `ACTIVE` LED and `BYPASS` button, anodized dark chassis styling, and MSVC `/utf-8` support.

