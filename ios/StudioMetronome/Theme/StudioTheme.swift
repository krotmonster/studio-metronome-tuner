import SwiftUI

enum StudioTheme {
    static let background = Color(hex: 0x0B0D10)
    static let surface = Color(hex: 0x161B22)
    static let surfaceMuted = Color(hex: 0x13171D)
    static let track = Color(hex: 0x1E2530)
    static let border = Color(hex: 0x262E3A)
    static let borderHighlight = Color(hex: 0x3B4758)

    static let amber = Color(hex: 0xFF8A2B)
    static let amberDim = Color(hex: 0x9A4E16)
    static let emerald = Color(hex: 0x22C55E)
    static let crimson = Color(hex: 0xEF4444)

    static let textPrimary = Color(hex: 0xF1F5F9)
    static let textSecondary = Color(hex: 0x94A3B8)
    static let textMuted = Color(hex: 0x64748B)
}

extension Color {
    init(hex: UInt32, alpha: Double = 1.0) {
        let r = Double((hex >> 16) & 0xFF) / 255.0
        let g = Double((hex >> 8) & 0xFF) / 255.0
        let b = Double(hex & 0xFF) / 255.0
        self.init(.sRGB, red: r, green: g, blue: b, opacity: alpha)
    }
}
