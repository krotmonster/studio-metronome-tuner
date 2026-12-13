#include "dsp_bridge.h"

#include "auto_bpm_detector.hpp"
#include "metronome_engine.hpp"
#include "yin_pitch_detector.hpp"

struct SMMetronomeOpaque {
    studio_dsp::MetronomeEngine engine;
    explicit SMMetronomeOpaque(double sr) : engine(sr) {}
};

struct SMTunerOpaque {
    studio_dsp::YinPitchDetector detector;
    explicit SMTunerOpaque(double sr) : detector(sr) {}
};

struct SMAutoBpmOpaque {
    studio_dsp::AutoBpmDetector detector;
    explicit SMAutoBpmOpaque(double sr) : detector(sr) {}
};

extern "C" {

SMMetronomeRef sm_metronome_create(double sampleRate) {
    return new SMMetronomeOpaque(sampleRate);
}

void sm_metronome_destroy(SMMetronomeRef ref) {
    delete ref;
}

void sm_metronome_set_bpm(SMMetronomeRef ref, double bpm) {
    if (ref) ref->engine.setBpm(bpm);
}

void sm_metronome_set_signature(SMMetronomeRef ref, uint32_t beatsPerBar) {
    if (ref) ref->engine.setSignature(beatsPerBar);
}

void sm_metronome_set_subdivision(SMMetronomeRef ref, uint32_t subdivision) {
    if (ref) ref->engine.setSubdivision(subdivision);
}

void sm_metronome_set_beat_state(SMMetronomeRef ref, uint32_t beatIndex, uint8_t beatState) {
    if (ref) {
        ref->engine.setBeatState(beatIndex, static_cast<studio_dsp::BeatState>(beatState));
    }
}

void sm_metronome_set_running(SMMetronomeRef ref, uint8_t running) {
    if (ref) ref->engine.setRunning(running != 0);
}

void sm_metronome_set_volume(SMMetronomeRef ref, float volume) {
    if (ref) ref->engine.setVolume(volume);
}

void sm_metronome_render(SMMetronomeRef ref, float* outputBuffer, size_t numFrames, uint32_t numChannels) {
    if (ref) {
        ref->engine.render(outputBuffer, numFrames, numChannels);
    }
}

SMMetronomeStatus sm_metronome_get_status(SMMetronomeRef ref) {
    SMMetronomeStatus out{};
    if (!ref) return out;
    const auto status = ref->engine.getStatus();
    out.currentBeat = status.currentBeat;
    out.beatEventCounter = status.beatEventCounter;
    out.lastBeatAccent = status.lastBeatAccent ? 1 : 0;
    out.running = status.running ? 1 : 0;
    return out;
}

SMTunerRef sm_tuner_create(double sampleRate) {
    return new SMTunerOpaque(sampleRate);
}

void sm_tuner_destroy(SMTunerRef ref) {
    delete ref;
}

void sm_tuner_set_a4(SMTunerRef ref, float a4Hz) {
    if (ref) ref->detector.setA4Reference(a4Hz);
}

void sm_tuner_reset(SMTunerRef ref) {
    if (ref) ref->detector.reset();
}

void sm_tuner_push_samples(SMTunerRef ref, const float* samples, size_t count) {
    if (ref) ref->detector.pushSamples(samples, count);
}

SMPitchReading sm_tuner_get_reading(SMTunerRef ref) {
    SMPitchReading out{};
    if (!ref) return out;
    const auto r = ref->detector.getReading();
    out.valid = r.valid ? 1 : 0;
    out.frequencyHz = r.frequencyHz;
    out.confidence = r.confidence;
    out.cents = r.cents;
    out.midiNote = r.midiNote;
    out.noteIndex = r.noteIndex;
    out.octave = r.octave;
    out.rmsLevel = r.rmsLevel;
    return out;
}

SMAutoBpmRef sm_autobpm_create(double sampleRate) {
    return new SMAutoBpmOpaque(sampleRate);
}

void sm_autobpm_destroy(SMAutoBpmRef ref) {
    delete ref;
}

void sm_autobpm_reset(SMAutoBpmRef ref) {
    if (ref) ref->detector.reset();
}

void sm_autobpm_push_samples(SMAutoBpmRef ref, const float* samples, size_t count) {
    if (ref) ref->detector.pushSamples(samples, count);
}

SMAutoBpmReading sm_autobpm_get_reading(SMAutoBpmRef ref) {
    SMAutoBpmReading out{};
    if (!ref) return out;
    const auto r = ref->detector.getReading();
    out.hasEstimate = r.hasEstimate ? 1 : 0;
    out.bpm = r.bpm;
    out.confidence = r.confidence;
    out.inputLevel = r.inputLevel;
    return out;
}

void sm_autobpm_get_waveform(SMAutoBpmRef ref, float* outBars, size_t maxBars) {
    if (ref) ref->detector.getWaveformBars(outBars, maxBars);
}

} // extern "C"
