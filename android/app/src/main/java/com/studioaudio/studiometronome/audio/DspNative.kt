package com.studioaudio.studiometronome.audio

object DspNative {
    init {
        System.loadLibrary("studio_dsp_jni")
    }

    @JvmStatic external fun nativeMetronomeCreate(sampleRate: Double): Long
    @JvmStatic external fun nativeMetronomeDestroy(ptr: Long)
    @JvmStatic external fun nativeMetronomeSetBpm(ptr: Long, bpm: Double)
    @JvmStatic external fun nativeMetronomeSetSignature(ptr: Long, beatsPerBar: Int)
    @JvmStatic external fun nativeMetronomeSetSubdivision(ptr: Long, subdivision: Int)
    @JvmStatic external fun nativeMetronomeSetBeatState(ptr: Long, beatIndex: Int, beatState: Int)
    @JvmStatic external fun nativeMetronomeSetRunning(ptr: Long, running: Boolean)
    @JvmStatic external fun nativeMetronomeRender(ptr: Long, outBuf: FloatArray, numFrames: Int, numChannels: Int)
    @JvmStatic external fun nativeMetronomeGetStatus(ptr: Long, outStatus: LongArray)

    @JvmStatic external fun nativeTunerCreate(sampleRate: Double): Long
    @JvmStatic external fun nativeTunerDestroy(ptr: Long)
    @JvmStatic external fun nativeTunerSetA4(ptr: Long, a4Hz: Float)
    @JvmStatic external fun nativeTunerReset(ptr: Long)
    @JvmStatic external fun nativeTunerPushSamples(ptr: Long, samples: FloatArray, count: Int)
    @JvmStatic external fun nativeTunerGetReading(ptr: Long, outFloats: FloatArray, outInts: IntArray)

    @JvmStatic external fun nativeAutoBpmCreate(sampleRate: Double): Long
    @JvmStatic external fun nativeAutoBpmDestroy(ptr: Long)
    @JvmStatic external fun nativeAutoBpmReset(ptr: Long)
    @JvmStatic external fun nativeAutoBpmPushSamples(ptr: Long, samples: FloatArray, count: Int)
    @JvmStatic external fun nativeAutoBpmGetReading(ptr: Long, outFloats: FloatArray)
    @JvmStatic external fun nativeAutoBpmGetWaveform(ptr: Long, outBars: FloatArray)
}
