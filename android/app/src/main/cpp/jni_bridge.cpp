#include <jni.h>

#include <algorithm>
#include <cstdint>
#include <vector>

#include "dsp_bridge.h"

namespace {
inline SMMetronomeRef asMetronome(jlong ptr) {
    return reinterpret_cast<SMMetronomeRef>(static_cast<intptr_t>(ptr));
}

inline SMTunerRef asTuner(jlong ptr) {
    return reinterpret_cast<SMTunerRef>(static_cast<intptr_t>(ptr));
}

inline SMAutoBpmRef asAutoBpm(jlong ptr) {
    return reinterpret_cast<SMAutoBpmRef>(static_cast<intptr_t>(ptr));
}
} // namespace

extern "C" {

// --- Metronome ---

JNIEXPORT jlong JNICALL
Java_com_studioaudio_studiometronome_audio_DspNative_nativeMetronomeCreate(
    JNIEnv*, jclass, jdouble sampleRate) {
    return static_cast<jlong>(reinterpret_cast<intptr_t>(sm_metronome_create(sampleRate)));
}

JNIEXPORT void JNICALL
Java_com_studioaudio_studiometronome_audio_DspNative_nativeMetronomeDestroy(
    JNIEnv*, jclass, jlong ptr) {
    sm_metronome_destroy(asMetronome(ptr));
}

JNIEXPORT void JNICALL
Java_com_studioaudio_studiometronome_audio_DspNative_nativeMetronomeSetBpm(
    JNIEnv*, jclass, jlong ptr, jdouble bpm) {
    sm_metronome_set_bpm(asMetronome(ptr), bpm);
}

JNIEXPORT void JNICALL
Java_com_studioaudio_studiometronome_audio_DspNative_nativeMetronomeSetSignature(
    JNIEnv*, jclass, jlong ptr, jint beatsPerBar) {
    if (beatsPerBar > 0) {
        sm_metronome_set_signature(asMetronome(ptr), static_cast<uint32_t>(beatsPerBar));
    }
}

JNIEXPORT void JNICALL
Java_com_studioaudio_studiometronome_audio_DspNative_nativeMetronomeSetSubdivision(
    JNIEnv*, jclass, jlong ptr, jint subdivision) {
    if (subdivision > 0) {
        sm_metronome_set_subdivision(asMetronome(ptr), static_cast<uint32_t>(subdivision));
    }
}

JNIEXPORT void JNICALL
Java_com_studioaudio_studiometronome_audio_DspNative_nativeMetronomeSetBeatState(
    JNIEnv*, jclass, jlong ptr, jint beatIndex, jint beatState) {
    if (beatIndex >= 0 && beatState >= 0) {
        sm_metronome_set_beat_state(
            asMetronome(ptr),
            static_cast<uint32_t>(beatIndex),
            static_cast<uint8_t>(beatState)
        );
    }
}

JNIEXPORT void JNICALL
Java_com_studioaudio_studiometronome_audio_DspNative_nativeMetronomeSetRunning(
    JNIEnv*, jclass, jlong ptr, jboolean running) {
    sm_metronome_set_running(asMetronome(ptr), running ? 1 : 0);
}

JNIEXPORT void JNICALL
Java_com_studioaudio_studiometronome_audio_DspNative_nativeMetronomeRender(
    JNIEnv* env, jclass, jlong ptr, jfloatArray outBuf, jint numFrames, jint numChannels) {
    if (!outBuf || numFrames <= 0 || numChannels <= 0) return;
    jfloat* bufPtr = env->GetFloatArrayElements(outBuf, nullptr);
    if (!bufPtr) return;
    sm_metronome_render(
        asMetronome(ptr),
        bufPtr,
        static_cast<size_t>(numFrames),
        static_cast<uint32_t>(numChannels)
    );
    env->ReleaseFloatArrayElements(outBuf, bufPtr, 0);
}

JNIEXPORT void JNICALL
Java_com_studioaudio_studiometronome_audio_DspNative_nativeMetronomeGetStatus(
    JNIEnv* env, jclass, jlong ptr, jlongArray outStatus) {
    if (!outStatus || env->GetArrayLength(outStatus) < 4) return;
    const SMMetronomeStatus s = sm_metronome_get_status(asMetronome(ptr));
    jlong vals[4] = {
        static_cast<jlong>(s.currentBeat),
        static_cast<jlong>(s.beatEventCounter),
        static_cast<jlong>(s.lastBeatAccent),
        static_cast<jlong>(s.running)
    };
    env->SetLongArrayRegion(outStatus, 0, 4, vals);
}

// --- YIN Pitch Tuner ---

JNIEXPORT jlong JNICALL
Java_com_studioaudio_studiometronome_audio_DspNative_nativeTunerCreate(
    JNIEnv*, jclass, jdouble sampleRate) {
    return static_cast<jlong>(reinterpret_cast<intptr_t>(sm_tuner_create(sampleRate)));
}

JNIEXPORT void JNICALL
Java_com_studioaudio_studiometronome_audio_DspNative_nativeTunerDestroy(
    JNIEnv*, jclass, jlong ptr) {
    sm_tuner_destroy(asTuner(ptr));
}

JNIEXPORT void JNICALL
Java_com_studioaudio_studiometronome_audio_DspNative_nativeTunerSetA4(
    JNIEnv*, jclass, jlong ptr, jfloat a4Hz) {
    sm_tuner_set_a4(asTuner(ptr), a4Hz);
}

JNIEXPORT void JNICALL
Java_com_studioaudio_studiometronome_audio_DspNative_nativeTunerReset(
    JNIEnv*, jclass, jlong ptr) {
    sm_tuner_reset(asTuner(ptr));
}

JNIEXPORT void JNICALL
Java_com_studioaudio_studiometronome_audio_DspNative_nativeTunerPushSamples(
    JNIEnv* env, jclass, jlong ptr, jfloatArray samples, jint count) {
    if (!samples || count <= 0) return;
    const jint len = std::min(count, env->GetArrayLength(samples));
    jfloat* buf = env->GetFloatArrayElements(samples, nullptr);
    if (!buf) return;
    sm_tuner_push_samples(asTuner(ptr), buf, static_cast<size_t>(len));
    env->ReleaseFloatArrayElements(samples, buf, JNI_ABORT);
}

JNIEXPORT void JNICALL
Java_com_studioaudio_studiometronome_audio_DspNative_nativeTunerGetReading(
    JNIEnv* env, jclass, jlong ptr, jfloatArray outFloats, jintArray outInts) {
    if (!outFloats || !outInts) return;
    if (env->GetArrayLength(outFloats) < 4 || env->GetArrayLength(outInts) < 4) return;

    const SMPitchReading r = sm_tuner_get_reading(asTuner(ptr));
    jfloat fVals[4] = {r.frequencyHz, r.confidence, r.cents, r.rmsLevel};
    jint iVals[4] = {static_cast<jint>(r.valid), r.midiNote, r.noteIndex, r.octave};
    env->SetFloatArrayRegion(outFloats, 0, 4, fVals);
    env->SetIntArrayRegion(outInts, 0, 4, iVals);
}

// --- Auto-BPM Detector ---

JNIEXPORT jlong JNICALL
Java_com_studioaudio_studiometronome_audio_DspNative_nativeAutoBpmCreate(
    JNIEnv*, jclass, jdouble sampleRate) {
    return static_cast<jlong>(reinterpret_cast<intptr_t>(sm_autobpm_create(sampleRate)));
}

JNIEXPORT void JNICALL
Java_com_studioaudio_studiometronome_audio_DspNative_nativeAutoBpmDestroy(
    JNIEnv*, jclass, jlong ptr) {
    sm_autobpm_destroy(asAutoBpm(ptr));
}

JNIEXPORT void JNICALL
Java_com_studioaudio_studiometronome_audio_DspNative_nativeAutoBpmReset(
    JNIEnv*, jclass, jlong ptr) {
    sm_autobpm_reset(asAutoBpm(ptr));
}

JNIEXPORT void JNICALL
Java_com_studioaudio_studiometronome_audio_DspNative_nativeAutoBpmPushSamples(
    JNIEnv* env, jclass, jlong ptr, jfloatArray samples, jint count) {
    if (!samples || count <= 0) return;
    const jint len = std::min(count, env->GetArrayLength(samples));
    jfloat* buf = env->GetFloatArrayElements(samples, nullptr);
    if (!buf) return;
    sm_autobpm_push_samples(asAutoBpm(ptr), buf, static_cast<size_t>(len));
    env->ReleaseFloatArrayElements(samples, buf, JNI_ABORT);
}

JNIEXPORT void JNICALL
Java_com_studioaudio_studiometronome_audio_DspNative_nativeAutoBpmGetReading(
    JNIEnv* env, jclass, jlong ptr, jfloatArray outFloats) {
    if (!outFloats || env->GetArrayLength(outFloats) < 4) return;
    const SMAutoBpmReading r = sm_autobpm_get_reading(asAutoBpm(ptr));
    jfloat fVals[4] = {
        r.hasEstimate ? 1.0f : 0.0f,
        r.bpm,
        r.confidence,
        r.inputLevel
    };
    env->SetFloatArrayRegion(outFloats, 0, 4, fVals);
}

JNIEXPORT void JNICALL
Java_com_studioaudio_studiometronome_audio_DspNative_nativeAutoBpmGetWaveform(
    JNIEnv* env, jclass, jlong ptr, jfloatArray outBars) {
    if (!outBars) return;
    const jint len = env->GetArrayLength(outBars);
    if (len <= 0) return;
    std::vector<float> bars(static_cast<size_t>(len), 0.1f);
    sm_autobpm_get_waveform(asAutoBpm(ptr), bars.data(), static_cast<size_t>(len));
    env->SetFloatArrayRegion(outBars, 0, len, bars.data());
}

} // extern "C"
