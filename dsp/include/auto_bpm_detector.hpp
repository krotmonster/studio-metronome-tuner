#pragma once

#include <array>
#include <cstddef>
#include <vector>

namespace studio_dsp {

struct AutoBpmReading {
    bool hasEstimate = false;
    float bpm = 0.0f;
    float confidence = 0.0f;
    float inputLevel = 0.0f;
};

class AutoBpmDetector {
public:
    static constexpr size_t kWaveformBars = 18;

    explicit AutoBpmDetector(double sampleRate = 48000.0);

    void setSampleRate(double sampleRate);
    double sampleRate() const { return sampleRate_; }

    void reset();

    /// Push mono audio samples from the microphone tap.
    void pushSamples(const float* samples, size_t count);

    AutoBpmReading getReading() const { return lastReading_; }
    void getWaveformBars(float* outBars, size_t maxBars) const;

private:
    void processHop(const float* hopSamples);
    void estimateTempo();

    double sampleRate_ = 48000.0;
    size_t hopSize_ = 512;
    double onsetRateHz_ = 93.75;
    size_t historySize_ = 480; // ~5.1 seconds of onset frames

    std::vector<float> hopAccum_;
    size_t hopFill_ = 0;

    float prevSample_ = 0.0f;
    float prevFluxEnergy_ = 0.0f;

    std::vector<float> onsetHistory_;
    size_t onsetWritePos_ = 0;
    size_t onsetCount_ = 0;
    size_t hopsSinceEstimate_ = 0;

    std::array<float, kWaveformBars> waveformBars_{};
    size_t waveWritePos_ = 0;

    AutoBpmReading lastReading_{};
};

} // namespace studio_dsp
