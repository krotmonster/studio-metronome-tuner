package com.studioaudio.studiometronome.audio

import android.annotation.SuppressLint
import android.media.AudioAttributes
import android.media.AudioFormat
import android.media.AudioRecord
import android.media.AudioTrack
import android.media.MediaRecorder
import android.os.Process
import com.studioaudio.studiometronome.model.BeatState
import java.util.concurrent.atomic.AtomicBoolean
import java.util.concurrent.atomic.AtomicReference
import kotlin.math.max

class AndroidAudioEngine {
    enum class MicMode {
        IDLE,
        TUNER,
        AUTO_BPM
    }

    private val sampleRate = 48000
    private val metronomePtr: Long = DspNative.nativeMetronomeCreate(sampleRate.toDouble())
    private val tunerPtr: Long = DspNative.nativeTunerCreate(sampleRate.toDouble())
    private val autoBpmPtr: Long = DspNative.nativeAutoBpmCreate(sampleRate.toDouble())

    private val playbackActive = AtomicBoolean(false)
    private var playbackThread: Thread? = null

    private val micMode = AtomicReference(MicMode.IDLE)
    private val recordActive = AtomicBoolean(false)
    private var recordThread: Thread? = null

    private val statusArray = LongArray(4)
    private val tunerFloats = FloatArray(4)
    private val tunerInts = IntArray(4)
    private val autoBpmFloats = FloatArray(4)
    private val waveformBars = FloatArray(18)

    fun setMetronomeRunning(running: Boolean) {
        DspNative.nativeMetronomeSetRunning(metronomePtr, running)
        if (running) {
            startPlaybackThread()
        } else {
            stopPlaybackThread()
        }
    }

    fun setBpm(bpm: Double) {
        DspNative.nativeMetronomeSetBpm(metronomePtr, bpm)
    }

    fun setSignature(beatsPerBar: Int) {
        DspNative.nativeMetronomeSetSignature(metronomePtr, beatsPerBar)
    }

    fun setSubdivision(subdivision: Int) {
        DspNative.nativeMetronomeSetSubdivision(metronomePtr, subdivision)
    }

    fun setBeatState(index: Int, state: BeatState) {
        DspNative.nativeMetronomeSetBeatState(metronomePtr, index, state.value)
    }

    fun pollMetronomeStatus(): LongArray {
        DspNative.nativeMetronomeGetStatus(metronomePtr, statusArray)
        return statusArray
    }

    fun setA4Reference(a4Hz: Float) {
        DspNative.nativeTunerSetA4(tunerPtr, a4Hz)
    }

    fun resetTuner() {
        DspNative.nativeTunerReset(tunerPtr)
    }

    fun pollTunerReading(): Pair<FloatArray, IntArray> {
        DspNative.nativeTunerGetReading(tunerPtr, tunerFloats, tunerInts)
        return tunerFloats to tunerInts
    }

    fun resetAutoBpm() {
        DspNative.nativeAutoBpmReset(autoBpmPtr)
    }

    fun pollAutoBpmReading(): Pair<FloatArray, List<Float>> {
        DspNative.nativeAutoBpmGetReading(autoBpmPtr, autoBpmFloats)
        DspNative.nativeAutoBpmGetWaveform(autoBpmPtr, waveformBars)
        return autoBpmFloats to waveformBars.toList()
    }

    fun setMicMode(mode: MicMode) {
        micMode.set(mode)
        if (mode == MicMode.IDLE) {
            stopRecordThread()
        } else {
            startRecordThread()
        }
    }

    private fun startPlaybackThread() {
        if (playbackActive.getAndSet(true)) return

        val thread = Thread({
            Process.setThreadPriority(Process.THREAD_PRIORITY_URGENT_AUDIO)
            val chunkFrames = 256
            val minBytes = AudioTrack.getMinBufferSize(
                sampleRate,
                AudioFormat.CHANNEL_OUT_MONO,
                AudioFormat.ENCODING_PCM_FLOAT
            )
            val bufferBytes = max(minBytes, chunkFrames * 4 * 2)

            val track = AudioTrack.Builder()
                .setAudioAttributes(
                    AudioAttributes.Builder()
                        .setUsage(AudioAttributes.USAGE_MEDIA)
                        .setContentType(AudioAttributes.CONTENT_TYPE_MUSIC)
                        .build()
                )
                .setAudioFormat(
                    AudioFormat.Builder()
                        .setEncoding(AudioFormat.ENCODING_PCM_FLOAT)
                        .setSampleRate(sampleRate)
                        .setChannelMask(AudioFormat.CHANNEL_OUT_MONO)
                        .build()
                )
                .setBufferSizeInBytes(bufferBytes)
                .setTransferMode(AudioTrack.MODE_STREAM)
                .setPerformanceMode(AudioTrack.PERFORMANCE_MODE_LOW_LATENCY)
                .build()

            val renderBuf = FloatArray(chunkFrames)
            try {
                track.play()
                while (playbackActive.get()) {
                    DspNative.nativeMetronomeRender(metronomePtr, renderBuf, chunkFrames, 1)
                    track.write(renderBuf, 0, chunkFrames, AudioTrack.WRITE_BLOCKING)
                }
            } finally {
                try {
                    track.pause()
                    track.flush()
                    track.stop()
                } catch (_: IllegalStateException) {
                }
                track.release()
            }
        }, "StudioMetronomePlayback")

        playbackThread = thread
        thread.start()
    }

    private fun stopPlaybackThread() {
        if (!playbackActive.getAndSet(false)) return
        try {
            playbackThread?.join(300)
        } catch (_: InterruptedException) {
        }
        playbackThread = null
    }

    @SuppressLint("MissingPermission")
    private fun startRecordThread() {
        if (recordActive.getAndSet(true)) return

        val thread = Thread({
            Process.setThreadPriority(Process.THREAD_PRIORITY_AUDIO)
            val minBytes = AudioRecord.getMinBufferSize(
                sampleRate,
                AudioFormat.CHANNEL_IN_MONO,
                AudioFormat.ENCODING_PCM_FLOAT
            )
            val chunkSamples = 1024
            val bufferBytes = max(minBytes, chunkSamples * 4 * 2)

            val recorder = createRecorder(bufferBytes)
            if (recorder == null || recorder.state != AudioRecord.STATE_INITIALIZED) {
                recorder?.release()
                recordActive.set(false)
                return@Thread
            }

            val readBuf = FloatArray(chunkSamples)
            try {
                recorder.startRecording()
                while (recordActive.get()) {
                    val n = recorder.read(readBuf, 0, chunkSamples, AudioRecord.READ_BLOCKING)
                    if (n > 0) {
                        when (micMode.get()) {
                            MicMode.IDLE -> Unit
                            MicMode.TUNER -> DspNative.nativeTunerPushSamples(tunerPtr, readBuf, n)
                            MicMode.AUTO_BPM -> DspNative.nativeAutoBpmPushSamples(autoBpmPtr, readBuf, n)
                        }
                    }
                }
            } finally {
                try {
                    recorder.stop()
                } catch (_: IllegalStateException) {
                }
                recorder.release()
            }
        }, "StudioMetronomeMic")

        recordThread = thread
        thread.start()
    }

    @SuppressLint("MissingPermission")
    private fun createRecorder(bufferBytes: Int): AudioRecord? {
        val sources = listOf(
            MediaRecorder.AudioSource.UNPROCESSED,
            MediaRecorder.AudioSource.MIC
        )
        for (source in sources) {
            try {
                val rec = AudioRecord.Builder()
                    .setAudioSource(source)
                    .setAudioFormat(
                        AudioFormat.Builder()
                            .setEncoding(AudioFormat.ENCODING_PCM_FLOAT)
                            .setSampleRate(sampleRate)
                            .setChannelMask(AudioFormat.CHANNEL_IN_MONO)
                            .build()
                    )
                    .setBufferSizeInBytes(bufferBytes)
                    .build()
                if (rec.state == AudioRecord.STATE_INITIALIZED) {
                    return rec
                }
                rec.release()
            } catch (_: SecurityException) {
                return null
            } catch (_: IllegalArgumentException) {
                // Fallback to next audio source
            }
        }
        return null
    }

    private fun stopRecordThread() {
        if (!recordActive.getAndSet(false)) return
        try {
            recordThread?.join(300)
        } catch (_: InterruptedException) {
        }
        recordThread = null
    }

    fun release() {
        micMode.set(MicMode.IDLE)
        stopRecordThread()
        stopPlaybackThread()
        DspNative.nativeMetronomeDestroy(metronomePtr)
        DspNative.nativeTunerDestroy(tunerPtr)
        DspNative.nativeAutoBpmDestroy(autoBpmPtr)
    }
}
