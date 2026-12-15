#pragma once

#include <algorithm>
#include <array>
#include <cmath>

namespace breee
{

constexpr float kPi = 3.14159265358979323846f;

struct Biquad
{
    float b0 = 1.0f, b1 = 0.0f, b2 = 0.0f;
    float a1 = 0.0f, a2 = 0.0f;
    float z1 = 0.0f, z2 = 0.0f;

    void setLowPass(float frequency, float sampleRate, float q = 0.70710678f) noexcept
    {
        const float clampedFreq = std::clamp(frequency, 10.0f, sampleRate * 0.45f);
        const float omega = 2.0f * kPi * clampedFreq / sampleRate;
        const float cosine = std::cos(omega);
        const float alpha = std::sin(omega) / (2.0f * q);
        const float a0 = 1.0f + alpha;
        b0 = ((1.0f - cosine) * 0.5f) / a0;
        b1 = (1.0f - cosine) / a0;
        b2 = b0;
        a1 = (-2.0f * cosine) / a0;
        a2 = (1.0f - alpha) / a0;
    }

    void setHighPass(float frequency, float sampleRate, float q = 0.70710678f) noexcept
    {
        const float clampedFreq = std::clamp(frequency, 10.0f, sampleRate * 0.45f);
        const float omega = 2.0f * kPi * clampedFreq / sampleRate;
        const float cosine = std::cos(omega);
        const float alpha = std::sin(omega) / (2.0f * q);
        const float a0 = 1.0f + alpha;
        b0 = ((1.0f + cosine) * 0.5f) / a0;
        b1 = -(1.0f + cosine) / a0;
        b2 = b0;
        a1 = (-2.0f * cosine) / a0;
        a2 = (1.0f - alpha) / a0;
    }

    inline float process(float input) noexcept
    {
        const float output = b0 * input + z1;
        z1 = b1 * input - a1 * output + z2;
        z2 = b2 * input - a2 * output;
        return output;
    }

    void reset() noexcept { z1 = z2 = 0.0f; }
};

class PhantomBassDSP
{
public:
    struct ProcessParams
    {
        float frequencyHz = 80.0f;
        float intensityGain = 1.0f;
        float originalBassMix = 1.0f;
        float outputGain = 1.0f;
        float bypassMix = 0.0f;
        int oversampleFactor = 2;
        bool safetyLimiterOn = true;
        bool bypassOutputLowPass = false;
    };

    struct FrameMetrics
    {
        std::array<float, 2> preLimiterPeak { 0.0f, 0.0f };
        std::array<float, 2> postLimiterPeak { 0.0f, 0.0f };
        float minLimiterGain = 1.0f; // <= 1.0f, for Gain Reduction display
        double originalBassEnergy = 0.0;
        double createdHarmonicsEnergy = 0.0;
    };

    void prepare(double sampleRate) noexcept
    {
        fs = std::max(22050.0, sampleRate);
        const float baseFs = static_cast<float>(fs);

        envAtkCoeff = std::exp(-1.0f / (baseFs * 0.002f));
        envRelCoeff = std::exp(-1.0f / (baseFs * 0.050f));
        limAtkCoeff = std::exp(-1.0f / (baseFs * 0.0005f)); // 0.5 ms transparent attack
        limRelCoeff = std::exp(-1.0f / (baseFs * 0.080f));  // 80 ms smooth release

        lastCutoff = -1.0f;
        lastOversample = -1;
        crossoverCountdown = 0;
        stereoLimiterEnv = 0.0f;

        for (auto& ch : channels)
        {
            ch.lowPassA.reset();
            ch.lowPassB.reset();
            ch.highPassA.reset();
            ch.highPassB.reset();
            ch.feedbackHighPass.reset();
            ch.outputHighPass.reset();
            ch.outputLowPass.reset();
            ch.upFilterA.reset();
            ch.upFilterB.reset();
            ch.upFilterC.reset();
            ch.downFilterA.reset();
            ch.downFilterB.reset();
            ch.downFilterC.reset();
            ch.delayedLoop = 0.0f;
            ch.lowEnvelope = 0.0f;
        }

        updateCoefficients(80.0f, 2, true);
    }

    void reset() noexcept
    {
        prepare(fs);
    }

    void updateCoefficients(float cutoffHz, int osFactor, bool force = false) noexcept
    {
        const float baseFs = static_cast<float>(fs);
        const float clampedCutoff = std::clamp(cutoffHz, 32.0f, std::min(256.0f, baseFs * 0.20f));
        const int clampedOs = (osFactor == 4) ? 4 : (osFactor == 1 ? 1 : 2);

        if (!force && clampedOs == lastOversample)
        {
            if (std::abs(clampedCutoff - lastCutoff) < 0.05f)
                return;
            if (crossoverCountdown > 0)
            {
                --crossoverCountdown;
                return;
            }
        }

        lastCutoff = clampedCutoff;
        lastOversample = clampedOs;
        crossoverCountdown = 32;

        const float osFs = baseFs * static_cast<float>(clampedOs);
        const float feedbackFloor = std::min(24.0f, baseFs * 0.01f);
        const float harmonicHpFreq = std::max(28.0f, clampedCutoff * 0.60f);
        const float harmonicLpFreq = std::clamp(clampedCutoff * 5.0f, 360.0f, 1100.0f);
        const float antiAliasFreq = baseFs * 0.38f;

        for (auto& ch : channels)
        {
            ch.lowPassA.setLowPass(clampedCutoff, baseFs);
            ch.lowPassB.setLowPass(clampedCutoff, baseFs);
            ch.highPassA.setHighPass(clampedCutoff, baseFs);
            ch.highPassB.setHighPass(clampedCutoff, baseFs);

            ch.feedbackHighPass.setHighPass(feedbackFloor, osFs);
            ch.outputHighPass.setHighPass(harmonicHpFreq, osFs);
            ch.outputLowPass.setLowPass(harmonicLpFreq, osFs);

            ch.upFilterA.setLowPass(antiAliasFreq, osFs, 0.5176381f);
            ch.upFilterB.setLowPass(antiAliasFreq, osFs, 0.7071068f);
            ch.upFilterC.setLowPass(antiAliasFreq, osFs, 1.9318517f);

            ch.downFilterA.setLowPass(antiAliasFreq, osFs, 0.5176381f);
            ch.downFilterB.setLowPass(antiAliasFreq, osFs, 0.7071068f);
            ch.downFilterC.setLowPass(antiAliasFreq, osFs, 1.9318517f);
        }
    }

    static inline float softClipGuard(float x) noexcept
    {
        const float absX = std::abs(x);
        constexpr float kneeStart = 0.96605f; // -0.3 dBFS
        constexpr float headroom  = 0.02245f; // asymptotic ceiling ~0.9885 (-0.1 dBFS)
        if (absX <= kneeStart)
            return x;
        const float excess = (absX - kneeStart) / headroom;
        const float limited = kneeStart + headroom * std::tanh(excess);
        return (x >= 0.0f) ? limited : -limited;
    }

    float testDownsampleFilterOnly(int chIndex, float oversampledInput) noexcept
    {
        auto& ch = channels[static_cast<size_t>(chIndex)];
        return ch.downFilterC.process(ch.downFilterB.process(ch.downFilterA.process(oversampledInput)));
    }

    // Isolated nonlinear harmonic core with 1x/2x/4x oversampling for aliasing tests
    float testNonlinearCoreOnly(int chIndex, float normInput, int osFactor) noexcept
    {
        auto& ch = channels[static_cast<size_t>(chIndex)];
        const int os = (osFactor == 4) ? 4 : (osFactor == 1 ? 1 : 2);

        if (os == 1)
        {
            const float product = normInput * ch.delayedLoop;
            const float feedback = ch.feedbackHighPass.process(product);
            constexpr float feedbackGain = 0.65f;
            const float loop = std::clamp(normInput + feedbackGain * feedback, -1.5f, 1.5f);
            ch.delayedLoop = loop;
            return feedbackGain * feedback;
        }

        const float osGain = static_cast<float>(os);
        float decimated = 0.0f;
        for (int k = 0; k < os; ++k)
        {
            const float zeroStuffed = (k == 0) ? (normInput * osGain) : 0.0f;
            const float upSample = ch.upFilterC.process(ch.upFilterB.process(ch.upFilterA.process(zeroStuffed)));

            const float product = upSample * ch.delayedLoop;
            const float feedback = ch.feedbackHighPass.process(product);
            constexpr float feedbackGain = 0.65f;
            const float loop = std::clamp(upSample + feedbackGain * feedback, -1.5f, 1.5f);
            ch.delayedLoop = loop;

            const float pureHarmonics = feedbackGain * feedback;
            const float antiAliased = ch.downFilterC.process(ch.downFilterB.process(ch.downFilterA.process(pureHarmonics)));
            if (k == 0)
                decimated = antiAliased;
        }
        return decimated;
    }

    // Stereo-linked frame processing so the safety limiter preserves stereo imaging
    void processStereoSample(int numChannels, float inL, float inR, const ProcessParams& p,
                             FrameMetrics& metrics, float& outL, float& outR) noexcept
    {
        const int chCount = (numChannels >= 2) ? 2 : 1;
        std::array<float, 2> rawIn { inL, inR };
        std::array<float, 2> lowArr { 0.0f, 0.0f };
        std::array<float, 2> highArr { 0.0f, 0.0f };
        std::array<float, 2> createdArr { 0.0f, 0.0f };
        std::array<float, 2> preOutArr { 0.0f, 0.0f };

        const int os = (p.oversampleFactor == 4) ? 4 : (p.oversampleFactor == 1 ? 1 : 2);
        const float osGain = static_cast<float>(os);

        for (int chIndex = 0; chIndex < chCount; ++chIndex)
        {
            const float finiteInput = std::isfinite(rawIn[static_cast<size_t>(chIndex)]) ? rawIn[static_cast<size_t>(chIndex)] : 0.0f;
            rawIn[static_cast<size_t>(chIndex)] = finiteInput;
            const float clampedInput = std::clamp(finiteInput, -16.0f, 16.0f);
            auto& ch = channels[static_cast<size_t>(chIndex)];

            const float low = ch.lowPassB.process(ch.lowPassA.process(clampedInput));
            const float high = ch.highPassB.process(ch.highPassA.process(clampedInput));
            lowArr[static_cast<size_t>(chIndex)] = low;
            highArr[static_cast<size_t>(chIndex)] = high;

            const float absLow = std::abs(low);
            const float envAlpha = (absLow > ch.lowEnvelope) ? envAtkCoeff : envRelCoeff;
            ch.lowEnvelope = envAlpha * ch.lowEnvelope + (1.0f - envAlpha) * absLow;

            const float rawRatio = low / std::max(ch.lowEnvelope, 0.015f);
            const float normLow = std::tanh(rawRatio * 0.85f);

            float harmonic = 0.0f;
            if (os == 1)
            {
                const float product = normLow * ch.delayedLoop;
                const float feedback = ch.feedbackHighPass.process(product);
                constexpr float feedbackGain = 0.65f;
                const float loop = std::clamp(normLow + feedbackGain * feedback, -1.5f, 1.5f);
                ch.delayedLoop = loop;

                // Subtract normLow (fundamental) so Original Bass OUT does not leak boosted fundamental
                const float pureHarmonics = feedbackGain * feedback;
                const float hpOut = ch.outputHighPass.process(pureHarmonics);
                const float shaped = p.bypassOutputLowPass ? hpOut : ch.outputLowPass.process(hpOut);
                harmonic = shaped * ch.lowEnvelope;
            }
            else
            {
                float decimated = 0.0f;
                for (int k = 0; k < os; ++k)
                {
                    const float zeroStuffed = (k == 0) ? (normLow * osGain) : 0.0f;
                    const float upSample = ch.upFilterC.process(ch.upFilterB.process(ch.upFilterA.process(zeroStuffed)));

                    const float product = upSample * ch.delayedLoop;
                    const float feedback = ch.feedbackHighPass.process(product);
                    constexpr float feedbackGain = 0.65f;
                    const float loop = std::clamp(upSample + feedbackGain * feedback, -1.5f, 1.5f);
                    ch.delayedLoop = loop;

                    const float pureHarmonics = feedbackGain * feedback;
                    const float hpOut = ch.outputHighPass.process(pureHarmonics);
                    const float shaped = p.bypassOutputLowPass ? hpOut : ch.outputLowPass.process(hpOut);
                    const float antiAliased = ch.downFilterC.process(ch.downFilterB.process(ch.downFilterA.process(shaped)));
                    if (k == 0)
                        decimated = antiAliased;
                }
                harmonic = decimated * ch.lowEnvelope;
            }

            const float enhancedHarmonics = p.intensityGain * harmonic;
            const float createdHarmonicsSignal = high + enhancedHarmonics;
            createdArr[static_cast<size_t>(chIndex)] = createdHarmonicsSignal;
            preOutArr[static_cast<size_t>(chIndex)] = (createdHarmonicsSignal + p.originalBassMix * low) * p.outputGain;
        }

        // Stereo-linked safety limiter preserves L/R panning & stereo image
        float envGain = 1.0f;
        if (p.safetyLimiterOn)
        {
            const float stereoAbs = (chCount == 2)
                                        ? std::max(std::abs(preOutArr[0]), std::abs(preOutArr[1]))
                                        : std::abs(preOutArr[0]);
            const float limAlpha = (stereoAbs > stereoLimiterEnv) ? limAtkCoeff : limRelCoeff;
            stereoLimiterEnv = limAlpha * stereoLimiterEnv + (1.0f - limAlpha) * stereoAbs;

            constexpr float limThresh = 0.94406f; // -0.5 dBFS
            if (stereoLimiterEnv > limThresh)
                envGain = limThresh / stereoLimiterEnv;

            metrics.minLimiterGain = std::min(metrics.minLimiterGain, envGain);
        }

        for (int chIndex = 0; chIndex < chCount; ++chIndex)
        {
            const size_t idx = static_cast<size_t>(chIndex);
            const float activeOut = p.safetyLimiterOn ? softClipGuard(preOutArr[idx] * envGain) : preOutArr[idx];
            const float finalOut = activeOut * (1.0f - p.bypassMix) + rawIn[idx] * p.bypassMix;

            metrics.preLimiterPeak[idx] = std::max(metrics.preLimiterPeak[idx],
                std::abs(preOutArr[idx] * (1.0f - p.bypassMix) + rawIn[idx] * p.bypassMix));
            metrics.postLimiterPeak[idx] = std::max(metrics.postLimiterPeak[idx], std::abs(finalOut));
            metrics.originalBassEnergy += static_cast<double>(lowArr[idx]) * lowArr[idx];
            metrics.createdHarmonicsEnergy += static_cast<double>(createdArr[idx]) * createdArr[idx];

            if (chIndex == 0) outL = finalOut;
            else outR = finalOut;
        }
    }

private:
    struct ChannelState
    {
        Biquad lowPassA, lowPassB;
        Biquad highPassA, highPassB;
        Biquad feedbackHighPass;
        Biquad outputHighPass;
        Biquad outputLowPass;
        Biquad upFilterA, upFilterB, upFilterC;
        Biquad downFilterA, downFilterB, downFilterC;
        float delayedLoop = 0.0f;
        float lowEnvelope = 0.0f;
    };

    double fs = 44100.0;
    float envAtkCoeff = 0.99f;
    float envRelCoeff = 0.999f;
    float limAtkCoeff = 0.90f;
    float limRelCoeff = 0.999f;
    float stereoLimiterEnv = 0.0f;

    float lastCutoff = -1.0f;
    int lastOversample = -1;
    int crossoverCountdown = 0;

    std::array<ChannelState, 2> channels;
};

} // namespace breee

