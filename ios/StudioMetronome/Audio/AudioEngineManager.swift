import AVFoundation
import Foundation
import os

final class AudioEngineManager {
    enum MicMode {
        case idle
        case tuner
        case autoBpm
    }

    private let engine = AVAudioEngine()
    private var sourceNode: AVAudioSourceNode?

    private let metronomeRef: SMMetronomeRef?
    private let tunerRef: SMTunerRef?
    private let autoBpmRef: SMAutoBpmRef?

    private let sampleRate: Double
    private let scratchBuffer: UnsafeMutablePointer<Float>
    private let maxScratchFrames = 4096

    private let micModeLock = OSAllocatedUnfairLock(initialState: MicMode.idle)
    private var isEngineRunning = false
    private var isTapInstalled = false

    init() {
        let session = AVAudioSession.sharedInstance()
        let hwRate = session.sampleRate > 8000 ? session.sampleRate : 48000.0
        self.sampleRate = hwRate
        self.metronomeRef = sm_metronome_create(hwRate)
        self.tunerRef = sm_tuner_create(hwRate)
        self.autoBpmRef = sm_autobpm_create(hwRate)
        self.scratchBuffer = UnsafeMutablePointer<Float>.allocate(capacity: maxScratchFrames)
        self.scratchBuffer.initialize(repeating: 0, count: maxScratchFrames)

        setupAudioGraph()
    }

    deinit {
        stopEngine()
        sm_metronome_destroy(metronomeRef)
        sm_tuner_destroy(tunerRef)
        sm_autobpm_destroy(autoBpmRef)
        scratchBuffer.deallocate()
    }

    private func setupAudioGraph() {
        let format = AVAudioFormat(standardFormatWithSampleRate: sampleRate, channels: 2)!
        let metRef = self.metronomeRef
        let scratch = self.scratchBuffer
        let maxFrames = self.maxScratchFrames

        let node = AVAudioSourceNode(format: format) { _, _, frameCount, audioBufferList -> OSStatus in
            let frames = Int(frameCount)
            let abl = UnsafeMutableAudioBufferListPointer(audioBufferList)
            guard frames > 0, frames <= maxFrames else {
                for buf in abl {
                    if let ptr = buf.mData {
                        memset(ptr, 0, Int(buf.mDataByteSize))
                    }
                }
                return noErr
            }

            // Render mono in C++ DSP engine, then copy into non-interleaved Core Audio channel buffers
            if let metRef {
                sm_metronome_render(metRef, scratch, frames, 1)
            } else {
                memset(scratch, 0, frames * MemoryLayout<Float>.size)
            }
            let byteCount = frames * MemoryLayout<Float>.size
            for i in 0..<abl.count {
                if let dst = abl[i].mData {
                    memcpy(dst, scratch, byteCount)
                    abl[i].mDataByteSize = UInt32(byteCount)
                }
            }
            return noErr
        }

        self.sourceNode = node
        engine.attach(node)
        engine.connect(node, to: engine.mainMixerNode, format: format)
    }

    func requestMicrophonePermission(completion: @escaping (Bool) -> Void) {
        AVAudioSession.sharedInstance().requestRecordPermission { granted in
            DispatchQueue.main.async {
                completion(granted)
            }
        }
    }

    func setMicMode(_ mode: MicMode) {
        micModeLock.withLock { $0 = mode }

        if mode == .idle {
            if isTapInstalled {
                engine.inputNode.removeTap(onBus: 0)
                isTapInstalled = false
            }
            return
        }

        configureSession(measurementMode: true)
        installInputTapIfNeeded()
        startEngineIfNeeded()
    }

    private func configureSession(measurementMode: Bool) {
        let session = AVAudioSession.sharedInstance()
        do {
            try session.setCategory(
                .playAndRecord,
                mode: measurementMode ? .measurement : .default,
                options: [.defaultToSpeaker, .allowBluetoothA2DP]
            )
            try session.setPreferredSampleRate(sampleRate)
            try session.setPreferredIOBufferDuration(0.0058)
            try session.setActive(true)
        } catch {
            // Continue attempting engine start even if optional category params fail on simulator
        }
    }

    private func startEngineIfNeeded() {
        if !isEngineRunning {
            do {
                try engine.start()
                isEngineRunning = true
            } catch {
                isEngineRunning = false
            }
        }
    }

    func configureAndStartEngine(measurementMode: Bool) {
        configureSession(measurementMode: measurementMode)
        startEngineIfNeeded()
    }

    private func installInputTapIfNeeded() {
        guard !isTapInstalled else { return }
        let inputNode = engine.inputNode
        let inputFormat = inputNode.outputFormat(forBus: 0)
        guard inputFormat.channelCount > 0, inputFormat.sampleRate > 0 else { return }

        inputNode.installTap(onBus: 0, bufferSize: 1024, format: inputFormat) { [weak self] buffer, _ in
            guard let self else { return }
            guard let channelData = buffer.floatChannelData?[0] else { return }
            let count = Int(buffer.frameLength)
            guard count > 0 else { return }

            let mode = self.micModeLock.withLock { $0 }
            switch mode {
            case .idle:
                break
            case .tuner:
                sm_tuner_push_samples(self.tunerRef, channelData, count)
            case .autoBpm:
                sm_autobpm_push_samples(self.autoBpmRef, channelData, count)
            }
        }
        isTapInstalled = true
    }

    func stopEngine() {
        setMicMode(.idle)
        if isEngineRunning {
            engine.stop()
            isEngineRunning = false
        }
    }

    // MARK: - Metronome Controls

    func setMetronomeRunning(_ running: Bool) {
        if running {
            configureAndStartEngine(measurementMode: false)
        }
        sm_metronome_set_running(metronomeRef, running ? 1 : 0)
    }

    func setBpm(_ bpm: Double) {
        sm_metronome_set_bpm(metronomeRef, bpm)
    }

    func setSignature(beatsPerBar: Int) {
        sm_metronome_set_signature(metronomeRef, UInt32(beatsPerBar))
    }

    func setSubdivision(_ subdivision: UInt32) {
        sm_metronome_set_subdivision(metronomeRef, subdivision)
    }

    func setBeatState(index: Int, state: BeatState) {
        sm_metronome_set_beat_state(metronomeRef, UInt32(index), state.rawValue)
    }

    func pollMetronomeStatus() -> SMMetronomeStatus {
        sm_metronome_get_status(metronomeRef)
    }

    // MARK: - Tuner Controls

    func setA4Reference(_ a4Hz: Float) {
        sm_tuner_set_a4(tunerRef, a4Hz)
    }

    func resetTuner() {
        sm_tuner_reset(tunerRef)
    }

    func pollTunerReading() -> SMPitchReading {
        sm_tuner_get_reading(tunerRef)
    }

    // MARK: - Auto-BPM Controls

    func resetAutoBpm() {
        sm_autobpm_reset(autoBpmRef)
    }

    func pollAutoBpmReading() -> (SMAutoBpmReading, [Float]) {
        let reading = sm_autobpm_get_reading(autoBpmRef)
        var bars = [Float](repeating: 0.1, count: 18)
        bars.withUnsafeMutableBufferPointer { ptr in
            if let base = ptr.baseAddress {
                sm_autobpm_get_waveform(autoBpmRef, base, 18)
            }
        }
        return (reading, bars)
    }
}
