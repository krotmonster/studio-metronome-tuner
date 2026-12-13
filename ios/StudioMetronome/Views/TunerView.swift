import SwiftUI

struct TunerView: View {
    @ObservedObject var viewModel: AppViewModel

    var body: some View {
        VStack(spacing: 16) {
            modeBar

            gaugeCard

            if viewModel.tunerMode == .guitar {
                stringsSelector
            }

            Spacer()

            footerHint
        }
    }

    private var modeBar: some View {
        HStack {
            Button {
                viewModel.toggleTunerMode()
            } label: {
                HStack(spacing: 4) {
                    Text("Mode:")
                        .foregroundStyle(StudioTheme.textSecondary)
                    Text(viewModel.tunerMode.rawValue)
                        .foregroundStyle(StudioTheme.amber)
                        .fontWeight(.semibold)
                }
                .font(.caption)
                .padding(.horizontal, 12)
                .padding(.vertical, 7)
                .background(StudioTheme.surface)
                .overlay(
                    Capsule().stroke(StudioTheme.border, lineWidth: 1)
                )
                .clipShape(Capsule())
            }
            .buttonStyle(.plain)

            Spacer()

            Text("A4 = \(viewModel.a4Hz) Hz")
                .font(.caption.monospacedDigit())
                .foregroundStyle(StudioTheme.textSecondary)
        }
    }

    private var gaugeCard: some View {
        VStack(spacing: 10) {
            ZStack(alignment: .bottom) {
                ArcGaugeShape()
                    .stroke(StudioTheme.border, style: StrokeStyle(lineWidth: 10, lineCap: .round))
                    .frame(width: 240, height: 120)

                SweetSpotArcShape()
                    .stroke(StudioTheme.emerald, style: StrokeStyle(lineWidth: 10, lineCap: .round))
                    .frame(width: 240, height: 120)

                // Needle
                let clampedCents = min(max(viewModel.pitch.cents, -50), 50)
                let angle = viewModel.pitch.valid ? (clampedCents / 50.0) * 65.0 : 0.0

                ZStack(alignment: .bottom) {
                    RoundedRectangle(cornerRadius: 2, style: .continuous)
                        .fill(viewModel.pitch.isInTune ? StudioTheme.emerald : StudioTheme.amber)
                        .frame(width: 4, height: 96)
                        .offset(y: -8)

                    Circle()
                        .fill(StudioTheme.textPrimary)
                        .frame(width: 14, height: 14)
                        .overlay(
                            Circle().stroke(StudioTheme.amber, lineWidth: 3)
                        )
                }
                .rotationEffect(.degrees(angle), anchor: .bottom)
                .animation(.easeOut(duration: 0.08), value: angle)
            }
            .frame(height: 145)

            HStack {
                Text("-50¢")
                Spacer()
                Text("0¢")
                    .foregroundStyle(StudioTheme.emerald)
                    .fontWeight(.semibold)
                Spacer()
                Text("+50¢")
            }
            .font(.caption.monospacedDigit())
            .foregroundStyle(StudioTheme.textSecondary)
            .padding(.horizontal, 18)

            HStack(alignment: .firstTextBaseline, spacing: 10) {
                Text(viewModel.pitch.valid ? viewModel.pitch.noteText : "—")
                    .font(.system(size: 56, weight: .bold, design: .rounded))
                    .foregroundStyle(StudioTheme.textPrimary)

                if viewModel.pitch.valid {
                    Text(String(format: "%.1f Hz", viewModel.pitch.frequencyHz))
                        .font(.subheadline.monospacedDigit())
                        .foregroundStyle(StudioTheme.textSecondary)
                }
            }

            centsBadge
        }
        .padding(.vertical, 20)
        .padding(.horizontal, 16)
        .frame(maxWidth: .infinity)
        .background(StudioTheme.surface)
        .overlay(
            RoundedRectangle(cornerRadius: 26, style: .continuous)
                .stroke(StudioTheme.border, lineWidth: 1)
        )
        .clipShape(RoundedRectangle(cornerRadius: 26, style: .continuous))
    }

    private var centsBadge: some View {
        let valid = viewModel.pitch.valid
        let c = Int(viewModel.pitch.cents.rounded())
        let inTune = viewModel.pitch.isInTune

        let label: String = {
            guard valid else { return "Play a note..." }
            let sign = c > 0 ? "+" : ""
            if inTune {
                return "\(sign)\(c)¢ · In Tune"
            }
            return c < 0 ? "\(c)¢ · Tune Up" : "\(sign)\(c)¢ · Tune Down"
        }()

        let fg: Color = !valid ? StudioTheme.textMuted : (inTune ? StudioTheme.emerald : StudioTheme.amber)
        let bg: Color = !valid ? StudioTheme.surfaceMuted : fg.opacity(0.16)

        return Text(label)
            .font(.caption.weight(.semibold).monospacedDigit())
            .foregroundStyle(fg)
            .padding(.horizontal, 14)
            .padding(.vertical, 6)
            .background(bg)
            .clipShape(Capsule())
    }

    private var stringsSelector: some View {
        VStack(alignment: .leading, spacing: 8) {
            Text("Target String (Standard Tuning)")
                .font(.caption)
                .foregroundStyle(StudioTheme.textSecondary)

            HStack(spacing: 6) {
                ForEach(GuitarString.standard) { str in
                    let isSelected = viewModel.selectedString == str
                    let isDetected = viewModel.pitch.valid && viewModel.pitch.midiNote == str.midiNote
                    Button {
                        viewModel.selectGuitarString(str)
                    } label: {
                        VStack(spacing: 2) {
                            Text(str.name)
                                .font(.subheadline.weight(.bold))
                            Text("\(str.id)")
                                .font(.caption)
                                .opacity(0.75)
                        }
                        .frame(maxWidth: .infinity)
                        .padding(.vertical, 10)
                        .background(isSelected ? StudioTheme.amber : StudioTheme.surface)
                        .foregroundStyle(isSelected ? StudioTheme.background : StudioTheme.textPrimary)
                        .overlay(
                            RoundedRectangle(cornerRadius: 12, style: .continuous)
                                .stroke(isDetected ? StudioTheme.emerald : StudioTheme.border, lineWidth: isDetected ? 2 : 1)
                        )
                        .clipShape(RoundedRectangle(cornerRadius: 12, style: .continuous))
                    }
                    .buttonStyle(.plain)
                }
            }
        }
    }

    private var footerHint: some View {
        Text("YIN pitch detection with noise gate · 40–1400 Hz")
            .font(.caption)
            .foregroundStyle(StudioTheme.textMuted)
            .padding(.bottom, 6)
    }
}

private struct ArcGaugeShape: Shape {
    func path(in rect: CGRect) -> Path {
        var path = Path()
        let center = CGPoint(x: rect.midX, y: rect.maxY)
        let radius = min(rect.width / 2, rect.height)
        path.addArc(
            center: center,
            radius: radius,
            startAngle: .degrees(180),
            endAngle: .degrees(0),
            clockwise: false
        )
        return path
    }
}

private struct SweetSpotArcShape: Shape {
    func path(in rect: CGRect) -> Path {
        var path = Path()
        let center = CGPoint(x: rect.midX, y: rect.maxY)
        let radius = min(rect.width / 2, rect.height)
        path.addArc(
            center: center,
            radius: radius,
            startAngle: .degrees(-98),
            endAngle: .degrees(-82),
            clockwise: false
        )
        return path
    }
}
