package com.studioaudio.studiometronome.model

import android.Manifest
import android.app.Application
import android.content.pm.PackageManager
import android.os.SystemClock
import androidx.core.content.ContextCompat
import androidx.lifecycle.AndroidViewModel
import androidx.lifecycle.viewModelScope
import com.studioaudio.studiometronome.audio.AndroidAudioEngine
import com.studioaudio.studiometronome.audio.AndroidHapticsManager
import kotlinx.coroutines.delay
import kotlinx.coroutines.flow.MutableStateFlow
import kotlinx.coroutines.flow.StateFlow
import kotlinx.coroutines.flow.asStateFlow
import kotlinx.coroutines.flow.update
import kotlinx.coroutines.launch
import kotlin.math.roundToInt

class StudioViewModel(application: Application) : AndroidViewModel(application) {
    private val audio = AndroidAudioEngine()
    private val haptics = AndroidHapticsManager(application)

    private val _uiState = MutableStateFlow(StudioUiState())
    val uiState: StateFlow<StudioUiState> = _uiState.asStateFlow()

    private var lastBeatCounter = 0L
    private val tapTimestamps = ArrayDeque<Long>()
    private var resumeMetronomeAfterAutoBpm = false
    private var pendingMicMode: AndroidAudioEngine.MicMode? = null

    init {
        syncMetronomeToDsp()
        refreshMicPermission()
        startPollingLoop()
    }

    override fun onCleared() {
        audio.release()
        super.onCleared()
    }

    fun refreshMicPermission() {
        val granted = ContextCompat.checkSelfPermission(
            getApplication(),
            Manifest.permission.RECORD_AUDIO
        ) == PackageManager.PERMISSION_GRANTED
        if (granted) {
            _uiState.update { it.copy(micPermissionGranted = true) }
        }
    }

    fun onMicPermissionResult(granted: Boolean) {
        _uiState.update { it.copy(micPermissionGranted = granted) }
        val mode = pendingMicMode
        pendingMicMode = null

        if (granted && mode != null) {
            if (mode == AndroidAudioEngine.MicMode.TUNER) {
                audio.resetTuner()
            }
            audio.setMicMode(mode)
        } else if (!granted) {
            _uiState.update { it.copy(isAutoBpmListening = false) }
            audio.setMicMode(AndroidAudioEngine.MicMode.IDLE)
        }
    }

    fun selectTab(tab: AppTab, requestPermission: () -> Unit) {
        _uiState.update { it.copy(selectedTab = tab) }
        if (tab == AppTab.TUNER) {
            if (_uiState.value.isAutoBpmListening) {
                stopAutoBpm()
            }
            startMicMode(AndroidAudioEngine.MicMode.TUNER, requestPermission)
        } else {
            val mode = if (_uiState.value.isAutoBpmListening) {
                AndroidAudioEngine.MicMode.AUTO_BPM
            } else {
                AndroidAudioEngine.MicMode.IDLE
            }
            audio.setMicMode(mode)
        }
    }

    fun togglePlay() {
        if (_uiState.value.isAutoBpmListening) {
            stopAutoBpm()
        }
        val nextPlaying = !_uiState.value.isPlaying
        audio.setMetronomeRunning(nextPlaying)
        _uiState.update {
            it.copy(
                isPlaying = nextPlaying,
                currentBeat = if (nextPlaying) it.currentBeat else 0,
                pulseActive = if (nextPlaying) it.pulseActive else false
            )
        }
    }

    fun setBpm(newBpm: Int) {
        val clamped = newBpm.coerceIn(40, 240)
        audio.setBpm(clamped.toDouble())
        _uiState.update { it.copy(bpm = clamped) }
    }

    fun adjustBpm(delta: Int) {
        setBpm(_uiState.value.bpm + delta)
    }

    fun cycleSignature() {
        val nextSig = _uiState.value.signature.next()
        audio.setSignature(nextSig.beatsPerBar)
        _uiState.update { it.copy(signature = nextSig, currentBeat = 0) }
    }

    fun cycleSubdivision() {
        val nextSub = _uiState.value.subdivision.next()
        audio.setSubdivision(nextSub.factor)
        _uiState.update { it.copy(subdivision = nextSub) }
    }

    fun cycleBeatState(index: Int) {
        val currentList = _uiState.value.beatStates.toMutableList()
        if (index !in currentList.indices) return
        val next = currentList[index].next()
        currentList[index] = next
        audio.setBeatState(index, next)
        _uiState.update { it.copy(beatStates = currentList) }
    }

    fun toggleHaptics() {
        _uiState.update { it.copy(hapticsEnabled = !it.hapticsEnabled) }
    }

    fun handleTapTempo() {
        val now = SystemClock.elapsedRealtime()
        if (tapTimestamps.isNotEmpty() && (now - tapTimestamps.last()) > 2000L) {
            tapTimestamps.clear()
        }
        tapTimestamps.addLast(now)
        if (tapTimestamps.size > 6) {
            tapTimestamps.removeFirst()
        }

        if (_uiState.value.hapticsEnabled) {
            haptics.playBeat(accent = false)
        }

        if (tapTimestamps.size < 2) {
            _uiState.update { it.copy(tapHintText = "tap again") }
            return
        }

        var sumMs = 0L
        val list = tapTimestamps.toList()
        for (i in 1 until list.size) {
            sumMs += list[i] - list[i - 1]
        }
        val avgMs = sumMs.toDouble() / (list.size - 1)
        val computed = (60000.0 / avgMs).roundToInt().coerceIn(40, 240)
        setBpm(computed)
        _uiState.update { it.copy(tapHintText = "$computed bpm") }
    }

    fun cycleA4Reference() {
        val nextA4 = when (_uiState.value.a4Hz) {
            440 -> 442
            442 -> 432
            else -> 440
        }
        audio.setA4Reference(nextA4.toFloat())
        _uiState.update { it.copy(a4Hz = nextA4) }
    }

    fun startAutoBpm(requestPermission: () -> Unit) {
        val wasPlaying = _uiState.value.isPlaying
        resumeMetronomeAfterAutoBpm = wasPlaying
        if (wasPlaying) {
            audio.setMetronomeRunning(false)
        }
        audio.resetAutoBpm()
        _uiState.update {
            it.copy(
                isPlaying = false,
                isAutoBpmListening = true,
                autoBpm = AutoBpmDisplayState()
            )
        }
        startMicMode(AndroidAudioEngine.MicMode.AUTO_BPM, requestPermission)
    }

    fun stopAutoBpm() {
        _uiState.update { it.copy(isAutoBpmListening = false) }
        val mode = if (_uiState.value.selectedTab == AppTab.TUNER) {
            AndroidAudioEngine.MicMode.TUNER
        } else {
            AndroidAudioEngine.MicMode.IDLE
        }
        audio.setMicMode(mode)
    }

    fun applyDetectedAutoBpm() {
        val ab = _uiState.value.autoBpm
        if (!ab.hasEstimate || ab.detectedBpm < 40) return
        setBpm(ab.detectedBpm)
        stopAutoBpm()
        if (resumeMetronomeAfterAutoBpm) {
            resumeMetronomeAfterAutoBpm = false
            audio.setMetronomeRunning(true)
            _uiState.update { it.copy(isPlaying = true) }
        }
    }

    fun toggleTunerMode() {
        _uiState.update { it.copy(tunerMode = it.tunerMode.next()) }
    }

    fun selectGuitarString(str: GuitarString) {
        _uiState.update { it.copy(selectedString = str) }
    }

    private fun startMicMode(mode: AndroidAudioEngine.MicMode, requestPermission: () -> Unit) {
        val granted = ContextCompat.checkSelfPermission(
            getApplication(),
            Manifest.permission.RECORD_AUDIO
        ) == PackageManager.PERMISSION_GRANTED

        if (granted) {
            _uiState.update { it.copy(micPermissionGranted = true) }
            if (mode == AndroidAudioEngine.MicMode.TUNER) {
                audio.resetTuner()
            }
            audio.setMicMode(mode)
        } else {
            pendingMicMode = mode
            requestPermission()
        }
    }

    private fun syncMetronomeToDsp() {
        val st = _uiState.value
        audio.setBpm(st.bpm.toDouble())
        audio.setSignature(st.signature.beatsPerBar)
        audio.setSubdivision(st.subdivision.factor)
        st.beatStates.forEachIndexed { idx, beatState ->
            audio.setBeatState(idx, beatState)
        }
    }

    private fun startPollingLoop() {
        viewModelScope.launch {
            while (true) {
                delay(16L)
                val st = _uiState.value

                if (st.isPlaying) {
                    val status = audio.pollMetronomeStatus()
                    val beatIdx = status[0].toInt()
                    val beatCounter = status[1]
                    val isAccent = status[2] != 0L

                    if (beatCounter != lastBeatCounter) {
                        lastBeatCounter = beatCounter
                        if (st.hapticsEnabled) {
                            haptics.playBeat(isAccent)
                        }
                        _uiState.update { it.copy(currentBeat = beatIdx, pulseActive = true) }
                        viewModelScope.launch {
                            delay(110L)
                            _uiState.update { it.copy(pulseActive = false) }
                        }
                    } else if (beatIdx != st.currentBeat) {
                        _uiState.update { it.copy(currentBeat = beatIdx) }
                    }
                }

                if (st.selectedTab == AppTab.TUNER) {
                    val (floats, ints) = audio.pollTunerReading()
                    val valid = ints[0] != 0
                    if (valid) {
                        val midi = ints[1]
                        val noteIdx = ints[2]
                        val octave = ints[3]
                        val noteName = if (noteIdx in PitchDisplayState.noteNames.indices) {
                            "${PitchDisplayState.noteNames[noteIdx]}$octave"
                        } else {
                            "—"
                        }
                        _uiState.update {
                            it.copy(
                                pitch = PitchDisplayState(
                                    valid = true,
                                    noteText = noteName,
                                    frequencyHz = floats[0].toDouble(),
                                    cents = floats[2].toDouble(),
                                    confidence = floats[1].toDouble(),
                                    midiNote = midi
                                )
                            )
                        }
                    } else if (st.pitch.valid) {
                        _uiState.update { it.copy(pitch = it.pitch.copy(valid = false)) }
                    }
                }

                if (st.isAutoBpmListening) {
                    val (floats, bars) = audio.pollAutoBpmReading()
                    _uiState.update {
                        it.copy(
                            autoBpm = AutoBpmDisplayState(
                                hasEstimate = floats[0] > 0.5f,
                                detectedBpm = floats[1].roundToInt(),
                                confidencePercent = (floats[2] * 100f).roundToInt(),
                                waveform = bars
                            )
                        )
                    }
                }
            }
        }
    }
}
