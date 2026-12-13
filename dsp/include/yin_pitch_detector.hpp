#pragma once

#include <cstddef>
#include <vector>

namespace studio_dsp {

struct PitchReading {
    bool valid = false;
    float frequencyHz = 0.0f;
    float confidence = 0.0f;
    float cents = 0.0f;
    int midiNote = 0;
    int noteIndex = 0; // 0 = C, 1 = C#, ..., 11 = B
    int octave = 0;
    float rmsLevel = 0.0f;
};

class YinPitchDetector {
public:
    explicit YinPitchDetector(double sampleRate = 48000.0);

    void setSampleRate(double sampleRate);
    double sampleRate() const { return sampleRate_; }

    void setA4Reference(float a4Hz);
    float a4Reference() const { return a4Hz_; }

    void setRmsThreshold(float threshold);
    void setYinThreshold(float threshold);

    void reset();

    /// Push mono audio samples from the microphone tap.
    void pushSamples(const float* samples, size_t count);

    PitchReading getReading() const { return lastReading_; }

private:
    void analyzeLatestFrame();

    double sampleRate_ = 48000.0;
    float a4Hz_ = 440.0f;
    float minFreq_ = 40.0f;
    float maxFreq_ = 1400.0f;
    float rmsThreshold_ = 0.008f;
    float yinThreshold_ = 0.15f;

    size_t frameSize_ = 2400;
    size_t integrationWindow_ = 1024;
    size_t hopSize_ = 512;

    std::vector<float> ringBuffer_;
    size_t ringWritePos_ = 0;
    size_t totalPushed_ = 0;
    size_t samplesSinceAnalysis_ = 0;

    std::vector<float> frameWork_;
    std::vector<float> diffBuffer_;
    std::vector<float> cmndBuffer_;

    float smoothedFreq_ = 0.0f;
    bool hasSmoothed_ = false;
    PitchReading lastReading_{};
};

} // namespace studio_dsp
