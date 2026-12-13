#pragma once

#include <array>
#include <atomic>
#include <cstddef>
#include <cstdint>

namespace studio_dsp {

enum class BeatState : uint8_t {
    Mute = 0,
    Normal = 1,
    Accent = 2
};

struct MetronomeStatus {
    uint32_t currentBeat = 0;
    uint64_t beatEventCounter = 0;
    bool lastBeatAccent = false;
    bool running = false;
};

class MetronomeEngine {
public:
    static constexpr size_t kMaxBeatsPerBar = 12;

    explicit MetronomeEngine(double sampleRate = 48000.0);

    void setSampleRate(double sampleRate);
    double sampleRate() const;

    void setBpm(double bpm);
    double bpm() const;

    void setSignature(uint32_t beatsPerBar);
    uint32_t beatsPerBar() const;

    void setSubdivision(uint32_t subdivision);
    uint32_t subdivision() const;

    void setBeatState(uint32_t beatIndex, BeatState state);
    BeatState beatState(uint32_t beatIndex) const;

    void setRunning(bool running);
    bool isRunning() const;

    void setVolume(float volume);
    float volume() const;

    void reset();

    /// Real-time safe audio callback render. Zero allocations, zero locks.
    /// Writes mono or interleaved multi-channel float samples into outputBuffer.
    void render(float* outputBuffer, size_t numFrames, uint32_t numChannels);

    MetronomeStatus getStatus() const;

private:
    enum class ClickKind : uint8_t {
        None = 0,
        Subdivision = 1,
        Normal = 2,
        Accent = 3
    };

    void triggerClick(ClickKind kind);
    float nextClickSample();

    std::atomic<double> sampleRate_{48000.0};
    std::atomic<double> bpm_{120.0};
    std::atomic<uint32_t> beatsPerBar_{4};
    std::atomic<uint32_t> subdivision_{1};
    std::atomic<bool> running_{false};
    std::atomic<float> volume_{0.85f};

    std::array<std::atomic<uint8_t>, kMaxBeatsPerBar> beatStates_{};
    std::atomic<uint32_t> currentBeatIndex_{0};
    std::atomic<uint64_t> beatEventCounter_{0};
    std::atomic<bool> lastBeatAccent_{false};

    // Audio-thread-only state
    bool wasRunning_ = false;
    double samplesUntilNextTick_ = 0.0;
    uint32_t stepIndex_ = 0;

    // Click synthesizer state (audio-thread-only)
    bool clickActive_ = false;
    double clickPhase_ = 0.0;
    double clickPhaseInc_ = 0.0;
    float clickGain_ = 0.0f;
    float clickDecay_ = 0.998f;
    uint32_t clickSampleAge_ = 0;
    uint32_t clickDurationSamples_ = 0;
};

} // namespace studio_dsp
