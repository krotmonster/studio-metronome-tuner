#pragma once

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef struct SMMetronomeOpaque* SMMetronomeRef;
typedef struct SMTunerOpaque* SMTunerRef;
typedef struct SMAutoBpmOpaque* SMAutoBpmRef;

typedef struct SMMetronomeStatus {
    uint32_t currentBeat;
    uint64_t beatEventCounter;
    uint8_t lastBeatAccent;
    uint8_t running;
} SMMetronomeStatus;

typedef struct SMPitchReading {
    uint8_t valid;
    float frequencyHz;
    float confidence;
    float cents;
    int32_t midiNote;
    int32_t noteIndex;
    int32_t octave;
    float rmsLevel;
} SMPitchReading;

typedef struct SMAutoBpmReading {
    uint8_t hasEstimate;
    float bpm;
    float confidence;
    float inputLevel;
} SMAutoBpmReading;

// --- Metronome ---
SMMetronomeRef sm_metronome_create(double sampleRate);
void sm_metronome_destroy(SMMetronomeRef ref);
void sm_metronome_set_bpm(SMMetronomeRef ref, double bpm);
void sm_metronome_set_signature(SMMetronomeRef ref, uint32_t beatsPerBar);
void sm_metronome_set_subdivision(SMMetronomeRef ref, uint32_t subdivision);
void sm_metronome_set_beat_state(SMMetronomeRef ref, uint32_t beatIndex, uint8_t beatState);
void sm_metronome_set_running(SMMetronomeRef ref, uint8_t running);
void sm_metronome_set_volume(SMMetronomeRef ref, float volume);
void sm_metronome_render(SMMetronomeRef ref, float* outputBuffer, size_t numFrames, uint32_t numChannels);
SMMetronomeStatus sm_metronome_get_status(SMMetronomeRef ref);

// --- YIN Pitch Tuner ---
SMTunerRef sm_tuner_create(double sampleRate);
void sm_tuner_destroy(SMTunerRef ref);
void sm_tuner_set_a4(SMTunerRef ref, float a4Hz);
void sm_tuner_reset(SMTunerRef ref);
void sm_tuner_push_samples(SMTunerRef ref, const float* samples, size_t count);
SMPitchReading sm_tuner_get_reading(SMTunerRef ref);

// --- Auto-BPM Detector ---
SMAutoBpmRef sm_autobpm_create(double sampleRate);
void sm_autobpm_destroy(SMAutoBpmRef ref);
void sm_autobpm_reset(SMAutoBpmRef ref);
void sm_autobpm_push_samples(SMAutoBpmRef ref, const float* samples, size_t count);
SMAutoBpmReading sm_autobpm_get_reading(SMAutoBpmRef ref);
void sm_autobpm_get_waveform(SMAutoBpmRef ref, float* outBars, size_t maxBars);

#ifdef __cplusplus
}
#endif
