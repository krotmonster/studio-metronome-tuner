import CoreHaptics
import Foundation

final class HapticsManager {
    private var engine: CHHapticEngine?
    private let supportsHaptics: Bool

    init() {
        supportsHaptics = CHHapticEngine.capabilitiesForHardware().supportsHaptics
        prepare()
    }

    func prepare() {
        guard supportsHaptics else { return }
        do {
            let newEngine = try CHHapticEngine()
            newEngine.playsHapticsOnly = true
            newEngine.stoppedHandler = { [weak self] _ in
                self?.engine = nil
            }
            newEngine.resetHandler = { [weak self] in
                try? self?.engine?.start()
            }
            try newEngine.start()
            engine = newEngine
        } catch {
            engine = nil
        }
    }

    func playBeat(accent: Bool) {
        guard supportsHaptics else { return }
        if engine == nil {
            prepare()
        }
        guard let engine else { return }

        let intensity = CHHapticEventParameter(
            parameterID: .hapticIntensity,
            value: accent ? 1.0 : 0.6
        )
        let sharpness = CHHapticEventParameter(
            parameterID: .hapticSharpness,
            value: accent ? 0.9 : 0.55
        )
        let event = CHHapticEvent(
            eventType: .hapticTransient,
            parameters: [intensity, sharpness],
            relativeTime: 0
        )

        do {
            let pattern = try CHHapticPattern(events: [event], parameters: [])
            let player = try engine.makePlayer(with: pattern)
            try player.start(atTime: CHHapticTimeImmediate)
        } catch {
            // Best-effort haptics; ignore transient CoreHaptics errors
        }
    }
}
