#include "metronome_engine.hpp"

#include <algorithm>
#include <cmath>

namespace studio_dsp {

namespace {
constexpr double kTwoPi = 6.28318530717958647692;
constexpr double kMinBpm = 30.0;
constexpr double kMaxBpm = 300.0;
} // namespace

MetronomeEngine::MetronomeEngine(double sampleRate) {
    setSampleRate(sampleRate);
    beatStates_[0].store(static_cast<uint8_t>(BeatState::Accent), std::memory_order_relaxed);
    for (size_t i = 1; i < kMaxBeatsPerBar; ++i) {
        beatStates_[i].store(static_cast<uint8_t>(BeatState::Normal), std::memory_order_relaxed);
    }
}

void MetronomeEngine::setSampleRate(double sampleRate) {
    if (sampleRate >= 8000.0 && sampleRate <= 192000.0) {
        sampleRate_.store(sampleRate, std::memory_order_relaxed);
    }
}

double MetronomeEngine::sampleRate() const {
    return sampleRate_.load(std::memory_order_relaxed);
}

void MetronomeEngine::setBpm(double bpm) {
    const double clamped = std::clamp(bpm, kMinBpm, kMaxBpm);
    bpm_.store(clamped, std::memory_order_relaxed);
}

double MetronomeEngine::bpm() const {
    return bpm_.load(std::memory_order_relaxed);
}

void MetronomeEngine::setSignature(uint32_t beatsPerBar) {
    const uint32_t clamped = std::clamp<uint32_t>(beatsPerBar, 1, static_cast<uint32_t>(kMaxBeatsPerBar));
    beatsPerBar_.store(clamped, std::memory_order_relaxed);
}

uint32_t MetronomeEngine::beatsPerBar() const {
    return beatsPerBar_.load(std::memory_order_relaxed);
}

void MetronomeEngine::setSubdivision(uint32_t subdivision) {
    const uint32_t clamped = std::clamp<uint32_t>(subdivision, 1, 4);
    subdivision_.store(clamped, std::memory_order_relaxed);
}

uint32_t MetronomeEngine::subdivision() const {
    return subdivision_.load(std::memory_order_relaxed);
}

void MetronomeEngine::setBeatState(uint32_t beatIndex, BeatState state) {
    if (beatIndex < kMaxBeatsPerBar) {
        beatStates_[beatIndex].store(static_cast<uint8_t>(state), std::memory_order_relaxed);
    }
}

BeatState MetronomeEngine::beatState(uint32_t beatIndex) const {
    if (beatIndex >= kMaxBeatsPerBar) {
        return BeatState::Mute;
    }
    return static_cast<BeatState>(beatStates_[beatIndex].load(std::memory_order_relaxed));
}

void MetronomeEngine::setRunning(bool running) {
    running_.store(running, std::memory_order_release);
}

bool MetronomeEngine::isRunning() const {
    return running_.load(std::memory_order_acquire);
}

void MetronomeEngine::setVolume(float volume) {
    volume_.store(std::clamp(volume, 0.0f, 1.5f), std::memory_order_relaxed);
}

float MetronomeEngine::volume() const {
    return volume_.load(std::memory_order_relaxed);
}

void MetronomeEngine::reset() {
    currentBeatIndex_.store(0, std::memory_order_relaxed);
    lastBeatAccent_.store(false, std::memory_order_relaxed);
    samplesUntilNextTick_ = 0.0;
    stepIndex_ = 0;
    clickActive_ = false;
    clickPhase_ = 0.0;
    clickGain_ = 0.0f;
}

void MetronomeEngine::triggerClick(ClickKind kind) {
    if (kind == ClickKind::None) {
        return;
    }

    const double sr = sampleRate_.load(std::memory_order_relaxed);
    double freq = 1040.0;
    float gain = 0.65f;
    double durationSec = 0.028;

    if (kind == ClickKind::Accent) {
        freq = 1560.0;
        gain = 0.95f;
        durationSec = 0.036;
    } else if (kind == ClickKind::Subdivision) {
        freq = 780.0;
        gain = 0.36f;
        durationSec = 0.020;
    }

    clickActive_ = true;
    clickPhase_ = 0.0;
    clickPhaseInc_ = kTwoPi * freq / sr;
    clickGain_ = gain;
    clickSampleAge_ = 0;
    clickDurationSamples_ = static_cast<uint32_t>(std::max(16.0, durationSec * sr));
    // Exponential envelope decay so tail smoothly settles well below -60 dB
    clickDecay_ = static_cast<float>(std::exp(-6.5 / static_cast<double>(clickDurationSamples_)));
}

float MetronomeEngine::nextClickSample() {
    if (!clickActive_) {
        return 0.0f;
    }

    if (clickSampleAge_ >= clickDurationSamples_) {
        clickActive_ = false;
        return 0.0f;
    }

    // Crisp transient: fundamental + slight 2nd harmonic click edge
    const double s1 = std::sin(clickPhase_);
    const double s2 = 0.25 * std::sin(clickPhase_ * 2.0);
    const float sample = static_cast<float>((s1 + s2) * 0.8) * clickGain_;

    clickPhase_ += clickPhaseInc_;
    if (clickPhase_ >= kTwoPi) {
        clickPhase_ -= kTwoPi;
    }
    clickGain_ *= clickDecay_;
    ++clickSampleAge_;

    return sample;
}

void MetronomeEngine::render(float* outputBuffer, size_t numFrames, uint32_t numChannels) {
    if (!outputBuffer || numFrames == 0 || numChannels == 0) {
        return;
    }

    const bool running = running_.load(std::memory_order_acquire);
    const double sr = sampleRate_.load(std::memory_order_relaxed);
    const double currentBpm = bpm_.load(std::memory_order_relaxed);
    const uint32_t beats = beatsPerBar_.load(std::memory_order_relaxed);
    const uint32_t subdiv = subdivision_.load(std::memory_order_relaxed);
    const float vol = volume_.load(std::memory_order_relaxed);

    if (!running) {
        if (wasRunning_) {
            wasRunning_ = false;
            samplesUntilNextTick_ = 0.0;
            stepIndex_ = 0;
            clickActive_ = false;
        }
        std::fill_n(outputBuffer, numFrames * numChannels, 0.0f);
        return;
    }

    if (!wasRunning_) {
        wasRunning_ = true;
        samplesUntilNextTick_ = 0.0;
        stepIndex_ = 0;
    }

    const double samplesPerBeat = (60.0 / currentBpm) * sr;
    const double samplesPerStep = samplesPerBeat / static_cast<double>(subdiv);
    const uint32_t totalSteps = beats * subdiv;

    for (size_t frame = 0; frame < numFrames; ++frame) {
        if (samplesUntilNextTick_ <= 0.0) {
            if (stepIndex_ >= totalSteps) {
                stepIndex_ = 0;
            }

            const uint32_t beatIdx = stepIndex_ / subdiv;
            const uint32_t subIdx = stepIndex_ % subdiv;
            const BeatState state = static_cast<BeatState>(
                beatStates_[beatIdx].load(std::memory_order_relaxed)
            );

            if (subIdx == 0) {
                currentBeatIndex_.store(beatIdx, std::memory_order_relaxed);
                lastBeatAccent_.store(state == BeatState::Accent, std::memory_order_relaxed);
                beatEventCounter_.fetch_add(1, std::memory_order_release);

                if (state == BeatState::Accent) {
                    triggerClick(ClickKind::Accent);
                } else if (state == BeatState::Normal) {
                    triggerClick(ClickKind::Normal);
                }
            } else if (state != BeatState::Mute) {
                triggerClick(ClickKind::Subdivision);
            }

            stepIndex_ = (stepIndex_ + 1) % totalSteps;
            samplesUntilNextTick_ += samplesPerStep;

            // Guard against extreme runtime changes leaving negative backlog
            if (samplesUntilNextTick_ < -samplesPerStep) {
                samplesUntilNextTick_ = samplesPerStep;
            }
        }

        const float raw = nextClickSample() * vol;
        const float out = std::clamp(raw, -1.0f, 1.0f);
        for (uint32_t ch = 0; ch < numChannels; ++ch) {
            outputBuffer[frame * numChannels + ch] = out;
        }

        samplesUntilNextTick_ -= 1.0;
    }
}

MetronomeStatus MetronomeEngine::getStatus() const {
    MetronomeStatus status;
    status.currentBeat = currentBeatIndex_.load(std::memory_order_relaxed);
    status.beatEventCounter = beatEventCounter_.load(std::memory_order_acquire);
    status.lastBeatAccent = lastBeatAccent_.load(std::memory_order_relaxed);
    status.running = running_.load(std::memory_order_acquire);
    return status;
}

} // namespace studio_dsp
