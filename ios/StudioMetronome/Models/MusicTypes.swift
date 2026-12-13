import Foundation

enum AppTab: String, CaseIterable {
    case metronome = "Metronome"
    case tuner = "Tuner"
}

enum BeatState: UInt8 {
    case mute = 0
    case normal = 1
    case accent = 2

    var next: BeatState {
        switch self {
        case .accent: return .normal
        case .normal: return .mute
        case .mute: return .accent
        }
    }
}

enum TimeSignature: CaseIterable, Identifiable {
    case fourFour
    case threeFour
    case sixEight
    case fiveFour

    var id: String { label }

    var label: String {
        switch self {
        case .fourFour: return "4/4"
        case .threeFour: return "3/4"
        case .sixEight: return "6/8"
        case .fiveFour: return "5/4"
        }
    }

    var beatsPerBar: Int {
        switch self {
        case .fourFour: return 4
        case .threeFour: return 3
        case .sixEight: return 6
        case .fiveFour: return 5
        }
    }

    var next: TimeSignature {
        let all = Self.allCases
        let idx = all.firstIndex(of: self) ?? 0
        return all[(idx + 1) % all.count]
    }
}

enum Subdivision: UInt32, CaseIterable, Identifiable {
    case quarter = 1
    case eighth = 2
    case triplet = 3

    var id: UInt32 { rawValue }

    var label: String {
        switch self {
        case .quarter: return "♩ Quarters"
        case .eighth: return "♫ Eighths"
        case .triplet: return "♬ Triplets"
        }
    }

    var next: Subdivision {
        let all = Self.allCases
        let idx = all.firstIndex(of: self) ?? 0
        return all[(idx + 1) % all.count]
    }
}

enum TunerMode: String, CaseIterable {
    case guitar = "Guitar"
    case chromatic = "Chromatic"

    var next: TunerMode {
        self == .guitar ? .chromatic : .guitar
    }
}

struct GuitarString: Identifiable, Equatable {
    let id: Int
    let name: String
    let midiNote: Int
    let baseFrequencyHz: Double

    static let standard: [GuitarString] = [
        GuitarString(id: 6, name: "E2", midiNote: 40, baseFrequencyHz: 82.41),
        GuitarString(id: 5, name: "A2", midiNote: 45, baseFrequencyHz: 110.00),
        GuitarString(id: 4, name: "D3", midiNote: 50, baseFrequencyHz: 146.83),
        GuitarString(id: 3, name: "G3", midiNote: 55, baseFrequencyHz: 196.00),
        GuitarString(id: 2, name: "B3", midiNote: 59, baseFrequencyHz: 246.94),
        GuitarString(id: 1, name: "E4", midiNote: 64, baseFrequencyHz: 329.63)
    ]
}

struct PitchDisplayState {
    var valid: Bool = false
    var noteText: String = "—"
    var frequencyHz: Double = 0.0
    var cents: Double = 0.0
    var confidence: Double = 0.0
    var midiNote: Int = 0

    var isInTune: Bool {
        valid && abs(cents) <= 3.0
    }

    static let noteNames = ["C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B"]
}

struct AutoBpmDisplayState {
    var hasEstimate: Bool = false
    var detectedBpm: Int = 0
    var confidencePercent: Int = 0
    var waveform: [Float] = Array(repeating: 0.1, count: 18)
}

enum TempoMarking {
    static func label(for bpm: Int) -> String {
        switch bpm {
        case ..<60: return "Largo"
        case 60..<76: return "Adagio"
        case 76..<108: return "Andante"
        case 108..<126: return "Moderato"
        case 126..<168: return "Allegro"
        default: return "Presto"
        }
    }
}
