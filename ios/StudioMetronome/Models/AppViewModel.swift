import Foundation
import SwiftUI

private final class PollTimerBox {
    var timer: Timer?
    deinit {
        timer?.invalidate()
    }
}

@MainActor
final class AppViewModel: ObservableObject {
    @Published var selectedTab: AppTab = .metronome

    // Metronome state
    @Published var bpm: Int = 120
    @Published var isPlaying: Bool = false
    @Published var signature: TimeSignature = .fourFour
    @Published var subdivision: Subdivision = .quarter
    @Published var beatStates: [BeatState] = Array(repeating: .normal, count: 12)
    @Published var currentBeat: Int = 0
    @Published var pulseActive: Bool = false
    @Published var hapticsEnabled: Bool = true
    @Published var tapHintText: String = "tempo"

    // Reference calibration & Tuner state
    @Published var a4Hz: Int = 440
    @Published var tunerMode: TunerMode = .guitar
    @Published var selectedString: GuitarString = GuitarString.standard[1] // A2
    @Published var pitch = PitchDisplayState()

    // Auto-BPM state
    @Published var isAutoBpmListening: Bool = false
    @Published var autoBpm = AutoBpmDisplayState()
    @Published var micPermissionGranted: Bool? = nil

    private let audio = AudioEngineManager()
    private let haptics = HapticsManager()
    private let timerBox = PollTimerBox()
    private var lastBeatCounter: UInt64 = 0
    private var tapTimestamps: [TimeInterval] = []
    private var resumeMetronomeAfterAutoBpm = false

    init() {
        beatStates[0] = .accent
        syncMetronomeToDsp()
        startPolling()
    }

    func selectTab(_ tab: AppTab) {
        selectedTab = tab
        if tab == .tuner {
            if isAutoBpmListening {
                stopAutoBpm()
            }
            requestMicAndStartMode(.tuner)
        } else {
            audio.setMicMode(isAutoBpmListening ? .autoBpm : .idle)
        }
    }

    // MARK: - Metronome Actions

    func togglePlay() {
        if isAutoBpmListening {
            stopAutoBpm()
        }
        isPlaying.toggle()
        audio.setMetronomeRunning(isPlaying)
        if !isPlaying {
            currentBeat = 0
            pulseActive = false
        }
    }

    func setBpm(_ newBpm: Int) {
        let clamped = min(max(newBpm, 40), 240)
        bpm = clamped
        audio.setBpm(Double(clamped))
    }

    func adjustBpm(_ delta: Int) {
        setBpm(bpm + delta)
    }

    func cycleSignature() {
        signature = signature.next
        currentBeat = 0
        audio.setSignature(beatsPerBar: signature.beatsPerBar)
    }

    func cycleSubdivision() {
        subdivision = subdivision.next
        audio.setSubdivision(subdivision.rawValue)
    }

    func cycleBeatState(at index: Int) {
        guard index >= 0 && index < beatStates.count else { return }
        beatStates[index] = beatStates[index].next
        audio.setBeatState(index: index, state: beatStates[index])
    }

    func toggleHaptics() {
        hapticsEnabled.toggle()
        if hapticsEnabled {
            haptics.prepare()
        }
    }

    func handleTapTempo() {
        let now = ProcessInfo.processInfo.systemUptime
        if let last = tapTimestamps.last, (now - last) > 2.0 {
            tapTimestamps.removeAll()
        }
        tapTimestamps.append(now)
        if tapTimestamps.count > 6 {
            tapTimestamps.removeFirst()
        }

        if hapticsEnabled {
            haptics.playBeat(accent: false)
        }

        guard tapTimestamps.count >= 2 else {
            tapHintText = "tap again"
            return
        }

        var sum: TimeInterval = 0
        for i in 1..<tapTimestamps.count {
            sum += tapTimestamps[i] - tapTimestamps[i - 1]
        }
        let avg = sum / Double(tapTimestamps.count - 1)
        let computed = Int((60.0 / avg).rounded())
        setBpm(computed)
        tapHintText = "\(bpm) bpm"
    }

    func cycleA4Reference() {
        switch a4Hz {
        case 440: a4Hz = 442
        case 442: a4Hz = 432
        default: a4Hz = 440
        }
        audio.setA4Reference(Float(a4Hz))
    }

    // MARK: - Auto-BPM Actions

    func startAutoBpm() {
        // Acoustic feedback guard: pause loudspeaker metronome click while listening
        resumeMetronomeAfterAutoBpm = isPlaying
        if isPlaying {
            isPlaying = false
            audio.setMetronomeRunning(false)
        }
        autoBpm = AutoBpmDisplayState()
        audio.resetAutoBpm()
        isAutoBpmListening = true
        requestMicAndStartMode(.autoBpm)
    }

    func stopAutoBpm() {
        isAutoBpmListening = false
        audio.setMicMode(selectedTab == .tuner ? .tuner : .idle)
    }

    func applyDetectedAutoBpm() {
        guard autoBpm.hasEstimate, autoBpm.detectedBpm >= 40 else { return }
        setBpm(autoBpm.detectedBpm)
        stopAutoBpm()
        if resumeMetronomeAfterAutoBpm {
            resumeMetronomeAfterAutoBpm = false
            isPlaying = true
            audio.setMetronomeRunning(true)
        }
    }

    // MARK: - Tuner Actions

    func toggleTunerMode() {
        tunerMode = tunerMode.next
    }

    func selectGuitarString(_ string: GuitarString) {
        selectedString = string
    }

    // MARK: - Internal Polling & Permissions

    private func syncMetronomeToDsp() {
        audio.setBpm(Double(bpm))
        audio.setSignature(beatsPerBar: signature.beatsPerBar)
        audio.setSubdivision(subdivision.rawValue)
        for i in 0..<beatStates.count {
            audio.setBeatState(index: i, state: beatStates[i])
        }
    }

    private func requestMicAndStartMode(_ mode: AudioEngineManager.MicMode) {
        audio.requestMicrophonePermission { [weak self] granted in
            guard let self else { return }
            self.micPermissionGranted = granted
            if granted {
                if mode == .tuner {
                    self.audio.resetTuner()
                }
                self.audio.setMicMode(mode)
            } else {
                self.isAutoBpmListening = false
            }
        }
    }

    private func startPolling() {
        timerBox.timer = Timer.scheduledTimer(withTimeInterval: 1.0 / 60.0, repeats: true) { [weak self] _ in
            Task { @MainActor in
                self?.tick()
            }
        }
    }

    private func tick() {
        if isPlaying {
            let status = audio.pollMetronomeStatus()
            currentBeat = Int(status.currentBeat)
            if status.beatEventCounter != lastBeatCounter {
                lastBeatCounter = status.beatEventCounter
                let isAccent = status.lastBeatAccent != 0
                if hapticsEnabled {
                    haptics.playBeat(accent: isAccent)
                }
                triggerVisualPulse()
            }
        }

        if selectedTab == .tuner {
            let r = audio.pollTunerReading()
            if r.valid != 0 {
                let idx = Int(r.noteIndex)
                let noteName = (idx >= 0 && idx < PitchDisplayState.noteNames.count)
                    ? "\(PitchDisplayState.noteNames[idx])\(r.octave)"
                    : "—"
                pitch = PitchDisplayState(
                    valid: true,
                    noteText: noteName,
                    frequencyHz: Double(r.frequencyHz),
                    cents: Double(r.cents),
                    confidence: Double(r.confidence),
                    midiNote: Int(r.midiNote)
                )
            } else {
                pitch.valid = false
            }
        }

        if isAutoBpmListening {
            let (reading, bars) = audio.pollAutoBpmReading()
            autoBpm = AutoBpmDisplayState(
                hasEstimate: reading.hasEstimate != 0,
                detectedBpm: Int(reading.bpm.rounded()),
                confidencePercent: Int((reading.confidence * 100.0).rounded()),
                waveform: bars
            )
        }
    }

    private func triggerVisualPulse() {
        pulseActive = true
        DispatchQueue.main.asyncAfter(deadline: .now() + 0.11) { [weak self] in
            self?.pulseActive = false
        }
    }
}
