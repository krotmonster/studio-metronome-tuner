package com.studioaudio.studiometronome.model

import kotlin.math.abs

enum class AppTab(val label: String) {
    METRONOME("Metronome"),
    TUNER("Tuner")
}

enum class BeatState(val value: Int) {
    MUTE(0),
    NORMAL(1),
    ACCENT(2);

    fun next(): BeatState = when (this) {
        ACCENT -> NORMAL
        NORMAL -> MUTE
        MUTE -> ACCENT
    }
}

enum class TimeSignature(val label: String, val beatsPerBar: Int) {
    FOUR_FOUR("4/4", 4),
    THREE_FOUR("3/4", 3),
    SIX_EIGHT("6/8", 6),
    FIVE_FOUR("5/4", 5);

    fun next(): TimeSignature {
        val all = entries
        return all[(ordinal + 1) % all.size]
    }
}

enum class Subdivision(val factor: Int, val label: String) {
    QUARTER(1, "♩ Quarters"),
    EIGHTH(2, "♫ Eighths"),
    TRIPLET(3, "♬ Triplets");

    fun next(): Subdivision {
        val all = entries
        return all[(ordinal + 1) % all.size]
    }
}

enum class TunerMode(val label: String) {
    GUITAR("Guitar"),
    CHROMATIC("Chromatic");

    fun next(): TunerMode = if (this == GUITAR) CHROMATIC else GUITAR
}

data class GuitarString(
    val number: Int,
    val name: String,
    val midiNote: Int,
    val baseFrequencyHz: Double
) {
    companion object {
        val standard = listOf(
            GuitarString(6, "E2", 40, 82.41),
            GuitarString(5, "A2", 45, 110.00),
            GuitarString(4, "D3", 50, 146.83),
            GuitarString(3, "G3", 55, 196.00),
            GuitarString(2, "B3", 59, 246.94),
            GuitarString(1, "E4", 64, 329.63)
        )
    }
}

data class PitchDisplayState(
    val valid: Boolean = false,
    val noteText: String = "—",
    val frequencyHz: Double = 0.0,
    val cents: Double = 0.0,
    val confidence: Double = 0.0,
    val midiNote: Int = 0
) {
    val isInTune: Boolean
        get() = valid && abs(cents) <= 3.0

    companion object {
        val noteNames = listOf("C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B")
    }
}

data class AutoBpmDisplayState(
    val hasEstimate: Boolean = false,
    val detectedBpm: Int = 0,
    val confidencePercent: Int = 0,
    val waveform: List<Float> = List(18) { 0.1f }
)

object TempoMarking {
    fun label(bpm: Int): String = when {
        bpm < 60 -> "Largo"
        bpm < 76 -> "Adagio"
        bpm < 108 -> "Andante"
        bpm < 126 -> "Moderato"
        bpm < 168 -> "Allegro"
        else -> "Presto"
    }
}

data class StudioUiState(
    val selectedTab: AppTab = AppTab.METRONOME,
    val bpm: Int = 120,
    val isPlaying: Boolean = false,
    val signature: TimeSignature = TimeSignature.FOUR_FOUR,
    val subdivision: Subdivision = Subdivision.QUARTER,
    val beatStates: List<BeatState> = List(12) { idx -> if (idx == 0) BeatState.ACCENT else BeatState.NORMAL },
    val currentBeat: Int = 0,
    val pulseActive: Boolean = false,
    val hapticsEnabled: Boolean = true,
    val tapHintText: String = "tempo",
    val a4Hz: Int = 440,
    val tunerMode: TunerMode = TunerMode.GUITAR,
    val selectedString: GuitarString = GuitarString.standard[1],
    val pitch: PitchDisplayState = PitchDisplayState(),
    val isAutoBpmListening: Boolean = false,
    val autoBpm: AutoBpmDisplayState = AutoBpmDisplayState(),
    val micPermissionGranted: Boolean? = null
)
