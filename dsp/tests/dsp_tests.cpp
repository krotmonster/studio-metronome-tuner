#include "auto_bpm_detector.hpp"
#include "dsp_bridge.h"
#include "metronome_engine.hpp"
#include "yin_pitch_detector.hpp"

#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <iostream>
#include <vector>

namespace {

constexpr double kTwoPi = 6.28318530717958647692;
int gFailures = 0;

void check(bool cond, const char* msg) {
    if (!cond) {
        std::cerr << "[FAIL] " << msg << "\n";
        ++gFailures;
    } else {
        std::cout << "[PASS] " << msg << "\n";
    }
}

std::vector<float> makeGuitarLikeSignal(double freqHz, double sampleRate, size_t numSamples) {
    std::vector<float> buf(numSamples, 0.0f);
    for (size_t i = 0; i < numSamples; ++i) {
        const double t = static_cast<double>(i) / sampleRate;
        // 2nd harmonic intentionally louder than fundamental to verify octave-error resistance
        const double s =
            0.35 * std::sin(kTwoPi * freqHz * t) +
            0.55 * std::sin(kTwoPi * 2.0 * freqHz * t) +
            0.25 * std::sin(kTwoPi * 3.0 * freqHz * t) +
            0.12 * std::sin(kTwoPi * 4.0 * freqHz * t);
        buf[i] = static_cast<float>(s * 0.5);
    }
    return buf;
}

std::vector<float> makePercussivePulseTrain(double bpm, double sampleRate, double seconds, bool withJitter) {
    const size_t totalSamples = static_cast<size_t>(sampleRate * seconds);
    std::vector<float> buf(totalSamples, 0.0f);
    const double beatIntervalSec = 60.0 / bpm;
    const size_t burstLen = static_cast<size_t>(sampleRate * 0.035);

    int beatNum = 0;
    for (double tBeat = 0.1; tBeat < seconds - 0.05; tBeat += beatIntervalSec, ++beatNum) {
        const double jitter = withJitter ? ((((beatNum * 7) % 5) - 2) * 0.0025) : 0.0;
        const size_t startSample = static_cast<size_t>(std::max(0.0, (tBeat + jitter) * sampleRate));
        for (size_t k = 0; k < burstLen && (startSample + k) < totalSamples; ++k) {
            const double localT = static_cast<double>(k) / sampleRate;
            const double env = std::exp(-localT * 95.0);
            const double tone = std::sin(kTwoPi * 220.0 * localT) + 0.6 * std::sin(kTwoPi * 1100.0 * localT);
            buf[startSample + k] += static_cast<float>(0.45 * env * tone);
        }
    }
    return buf;
}

void testMetronomeTimingAndBounds() {
    std::cout << "\n--- MetronomeEngine Tests ---\n";
    const double sr = 48000.0;
    studio_dsp::MetronomeEngine met(sr);
    met.setBpm(120.0);
    met.setSignature(4);
    met.setSubdivision(1);
    met.setRunning(true);

    const size_t blockSize = 512;
    const size_t totalFrames = static_cast<size_t>(sr * 10.0); // 10 seconds -> 20 beats at 120 BPM
    std::vector<float> mono(blockSize, 0.0f);
    bool allFiniteAndBounded = true;
    float maxAccentPeak = 0.0f;

    for (size_t rendered = 0; rendered < totalFrames; ) {
        const size_t n = std::min(blockSize, totalFrames - rendered);
        met.render(mono.data(), n, 1);
        for (size_t i = 0; i < n; ++i) {
            const float s = mono[i];
            if (!std::isfinite(s) || std::abs(s) > 1.0f) {
                allFiniteAndBounded = false;
            }
            maxAccentPeak = std::max(maxAccentPeak, std::abs(s));
        }
        rendered += n;
    }

    const auto status = met.getStatus();
    check(allFiniteAndBounded, "Metronome samples are finite and within [-1.0, 1.0]");
    check(maxAccentPeak > 0.4f, "Metronome produces audible click peak");
    check(status.beatEventCounter == 20, "120 BPM over 10s triggers exact 20 beat events");

    // 90 BPM @ 44.1 kHz with subdivisions = 2 over 4 seconds -> 6 beats
    studio_dsp::MetronomeEngine met44(44100.0);
    met44.setBpm(90.0);
    met44.setSignature(3);
    met44.setSubdivision(2);
    met44.setRunning(true);
    std::vector<float> stereo(512 * 2, 0.0f);
    for (size_t i = 0; i < (44100 * 4) / 512; ++i) {
        met44.render(stereo.data(), 512, 2);
    }
    const auto st44 = met44.getStatus();
    check(st44.beatEventCounter == 6, "90 BPM @ 44.1kHz over ~4s triggers 6 beat events");
}

void testYinTuner() {
    std::cout << "\n--- YinPitchDetector Tests ---\n";
    const double sr = 48000.0;
    studio_dsp::YinPitchDetector tuner(sr);

    struct NoteCase {
        const char* label;
        double freq;
        int expectedMidi;
    };
    const NoteCase cases[] = {
        {"E2 (82.41 Hz)", 82.4069, 40},
        {"A2 (110.0 Hz)", 110.0, 45},
        {"D3 (146.83 Hz)", 146.832, 50},
        {"G3 (196.0 Hz)", 196.0, 55},
        {"B3 (246.94 Hz)", 246.942, 59},
        {"E4 (329.63 Hz)", 329.628, 64},
        {"A4 (440.0 Hz)", 440.0, 69}
    };

    for (const auto& c : cases) {
        tuner.reset();
        auto sig = makeGuitarLikeSignal(c.freq, sr, 8192);
        tuner.pushSamples(sig.data(), sig.size());
        const auto reading = tuner.getReading();
        const double centsErr = 1200.0 * std::log2(reading.frequencyHz / c.freq);
        const bool ok = reading.valid && reading.midiNote == c.expectedMidi && std::abs(centsErr) < 3.0;
        std::cout << "  " << c.label << " -> detected " << reading.frequencyHz
                  << " Hz, midi=" << reading.midiNote << ", err=" << centsErr << " cents\n";
        check(ok, c.label);
    }

    // Detuned +18 cents test
    tuner.reset();
    const double sharpA4 = 440.0 * std::pow(2.0, 18.0 / 1200.0);
    auto sharpSig = makeGuitarLikeSignal(sharpA4, sr, 8192);
    tuner.pushSamples(sharpSig.data(), sharpSig.size());
    const auto sharpReading = tuner.getReading();
    check(sharpReading.valid && std::abs(sharpReading.cents - 18.0f) < 2.5f, "Detuned +18 cents detected accurately");

    // A4 = 432 Hz calibration test
    tuner.reset();
    tuner.setA4Reference(432.0f);
    auto sig432 = makeGuitarLikeSignal(432.0, sr, 8192);
    tuner.pushSamples(sig432.data(), sig432.size());
    const auto r432 = tuner.getReading();
    check(r432.valid && r432.midiNote == 69 && std::abs(r432.cents) < 2.5f, "A4=432 Hz calibration reads 0 cents");

    // Silence gate test
    tuner.reset();
    std::vector<float> silence(4096, 0.0f);
    tuner.pushSamples(silence.data(), silence.size());
    check(!tuner.getReading().valid, "Silence rejected by noise gate");
}

void testAutoBpm() {
    std::cout << "\n--- AutoBpmDetector Tests ---\n";
    const double sr = 48000.0;
    const double targetBpms[] = {84.0, 116.0, 120.0, 142.0};

    for (double target : targetBpms) {
        studio_dsp::AutoBpmDetector detector(sr);
        auto train = makePercussivePulseTrain(target, sr, 4.8, true);
        for (size_t offset = 0; offset < train.size(); offset += 1024) {
            const size_t n = std::min<size_t>(1024, train.size() - offset);
            detector.pushSamples(train.data() + offset, n);
        }
        const auto reading = detector.getReading();
        const float err = std::abs(reading.bpm - static_cast<float>(target));
        std::cout << "  Target " << target << " BPM -> detected " << reading.bpm
                  << " BPM (conf=" << reading.confidence << ")\n";
        check(reading.hasEstimate && err <= 2.5f && reading.confidence > 0.40f,
              "Auto-BPM detects target tempo within +/-2.5 BPM");
    }

    // Silence test
    studio_dsp::AutoBpmDetector silentDet(sr);
    std::vector<float> silence(static_cast<size_t>(sr * 3.0), 0.0f);
    silentDet.pushSamples(silence.data(), silence.size());
    check(!silentDet.getReading().hasEstimate, "Auto-BPM reports no estimate on silence");
}

void testCBridge() {
    std::cout << "\n--- C ABI Bridge Smoke Test ---\n";
    SMMetronomeRef met = sm_metronome_create(48000.0);
    sm_metronome_set_bpm(met, 120.0);
    sm_metronome_set_signature(met, 4);
    sm_metronome_set_subdivision(met, 1);
    sm_metronome_set_beat_state(met, 0, 2);
    sm_metronome_set_running(met, 1);
    std::vector<float> buf(1024, 0.0f);
    sm_metronome_render(met, buf.data(), 512, 2);
    const SMMetronomeStatus ms = sm_metronome_get_status(met);
    check(ms.running == 1 && ms.beatEventCounter >= 1, "C bridge metronome works");
    sm_metronome_destroy(met);

    SMTunerRef tuner = sm_tuner_create(48000.0);
    auto sig = makeGuitarLikeSignal(110.0, 48000.0, 8192);
    sm_tuner_push_samples(tuner, sig.data(), sig.size());
    const SMPitchReading pr = sm_tuner_get_reading(tuner);
    check(pr.valid == 1 && pr.midiNote == 45, "C bridge tuner detects A2");
    sm_tuner_destroy(tuner);

    SMAutoBpmRef ab = sm_autobpm_create(48000.0);
    auto train = makePercussivePulseTrain(120.0, 48000.0, 4.5, false);
    sm_autobpm_push_samples(ab, train.data(), train.size());
    const SMAutoBpmReading abr = sm_autobpm_get_reading(ab);
    float bars[18] = {};
    sm_autobpm_get_waveform(ab, bars, 18);
    check(abr.hasEstimate == 1 && std::abs(abr.bpm - 120.0f) <= 2.5f, "C bridge auto-BPM detects 120 BPM");
    sm_autobpm_destroy(ab);
}

} // namespace

int main() {
    testMetronomeTimingAndBounds();
    testYinTuner();
    testAutoBpm();
    testCBridge();

    std::cout << "\nSummary: " << (gFailures == 0 ? "ALL TESTS PASSED" : "FAILURES DETECTED")
              << " (failures=" << gFailures << ")\n";
    return gFailures == 0 ? 0 : 1;
}
