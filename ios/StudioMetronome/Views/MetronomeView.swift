import SwiftUI

struct MetronomeView: View {
    @ObservedObject var viewModel: AppViewModel

    var body: some View {
        VStack(spacing: 14) {
            beatBarsSection

            Spacer(minLength: 4)

            centralBpmRing

            fineAdjustAndSlider

            Spacer(minLength: 4)

            settingsRow

            if viewModel.isAutoBpmListening {
                AutoBpmDrawerView(viewModel: viewModel)
                    .transition(.move(edge: .bottom).combined(with: .opacity))
            }

            transportDock
        }
    }

    private var beatBarsSection: some View {
        VStack(spacing: 6) {
            HStack(spacing: 8) {
                ForEach(0..<viewModel.signature.beatsPerBar, id: \.self) { index in
                    let state = viewModel.beatStates[index]
                    let isActive = viewModel.isPlaying && viewModel.currentBeat == index

                    Button {
                        viewModel.cycleBeatState(at: index)
                    } label: {
                        RoundedRectangle(cornerRadius: 8, style: .continuous)
                            .fill(beatColor(state: state, active: isActive))
                            .frame(height: 14)
                            .overlay(
                                RoundedRectangle(cornerRadius: 8, style: .continuous)
                                    .stroke(isActive ? Color.white.opacity(0.6) : Color.clear, lineWidth: 1)
                            )
                            .scaleEffect(y: isActive ? 1.2 : 1.0)
                            .animation(.easeOut(duration: 0.08), value: isActive)
                    }
                    .buttonStyle(.plain)
                }
            }

            HStack {
                Text("Tap beat: accent / normal / mute")
                    .font(.caption)
                    .foregroundStyle(StudioTheme.textMuted)
                Spacer()
                Text("\(viewModel.currentBeat + 1) / \(viewModel.signature.beatsPerBar)")
                    .font(.caption.monospacedDigit())
                    .foregroundStyle(StudioTheme.textSecondary)
            }
        }
    }

    private func beatColor(state: BeatState, active: Bool) -> Color {
        switch state {
        case .accent:
            return active ? StudioTheme.amber : StudioTheme.amberDim
        case .normal:
            return active ? StudioTheme.textPrimary : StudioTheme.borderHighlight
        case .mute:
            return StudioTheme.surfaceMuted
        }
    }

    private var centralBpmRing: some View {
        ZStack {
            Circle()
                .stroke(StudioTheme.track, lineWidth: 9)

            Circle()
                .trim(from: 0, to: viewModel.pulseActive ? 1.0 : 0.28)
                .stroke(
                    StudioTheme.amber,
                    style: StrokeStyle(lineWidth: 9, lineCap: .round)
                )
                .rotationEffect(.degrees(-90))
                .opacity(viewModel.pulseActive ? 1.0 : 0.4)
                .animation(.easeOut(duration: 0.1), value: viewModel.pulseActive)

            VStack(spacing: 2) {
                Text(TempoMarking.label(for: viewModel.bpm).uppercased())
                    .font(.caption.weight(.semibold))
                    .tracking(2)
                    .foregroundStyle(StudioTheme.amber)

                Text("\(viewModel.bpm)")
                    .font(.system(size: 62, weight: .bold, design: .rounded))
                    .monospacedDigit()
                    .foregroundStyle(StudioTheme.textPrimary)

                Text("BPM")
                    .font(.caption)
                    .tracking(1.5)
                    .foregroundStyle(StudioTheme.textSecondary)
            }
        }
        .frame(width: 210, height: 210)
    }

    private var fineAdjustAndSlider: some View {
        VStack(spacing: 12) {
            HStack(spacing: 8) {
                ForEach([-5, -1, 1, 5], id: \.self) { delta in
                    Button {
                        viewModel.adjustBpm(delta)
                    } label: {
                        Text(delta > 0 ? "+\(delta)" : "\(delta)")
                            .font(.subheadline.weight(.semibold))
                            .monospacedDigit()
                            .foregroundStyle(StudioTheme.textPrimary)
                            .frame(maxWidth: .infinity)
                            .padding(.vertical, 10)
                            .background(StudioTheme.surface)
                            .overlay(
                                RoundedRectangle(cornerRadius: 12, style: .continuous)
                                    .stroke(StudioTheme.border, lineWidth: 1)
                            )
                            .clipShape(RoundedRectangle(cornerRadius: 12, style: .continuous))
                    }
                    .buttonStyle(.plain)
                }
            }

            Slider(
                value: Binding(
                    get: { Double(viewModel.bpm) },
                    set: { viewModel.setBpm(Int($0.rounded())) }
                ),
                in: 40...240,
                step: 1
            )
            .tint(StudioTheme.amber)
        }
    }

    private var settingsRow: some View {
        HStack(spacing: 8) {
            settingButton(title: "Time Sig", value: viewModel.signature.label) {
                viewModel.cycleSignature()
            }
            settingButton(title: "Subdiv", value: viewModel.subdivision.label) {
                viewModel.cycleSubdivision()
            }
            settingButton(
                title: "Haptics",
                value: viewModel.hapticsEnabled ? "On" : "Off",
                valueColor: viewModel.hapticsEnabled ? StudioTheme.emerald : StudioTheme.textMuted
            ) {
                viewModel.toggleHaptics()
            }
        }
    }

    private func settingButton(
        title: String,
        value: String,
        valueColor: Color = StudioTheme.textPrimary,
        action: @escaping () -> Void
    ) -> some View {
        Button(action: action) {
            VStack(spacing: 3) {
                Text(title)
                    .font(.caption)
                    .foregroundStyle(StudioTheme.textMuted)
                Text(value)
                    .font(.subheadline.weight(.semibold))
                    .foregroundStyle(valueColor)
                    .lineLimit(1)
                    .minimumScaleFactor(0.8)
            }
            .frame(maxWidth: .infinity)
            .padding(.vertical, 10)
            .padding(.horizontal, 6)
            .background(StudioTheme.surface)
            .overlay(
                RoundedRectangle(cornerRadius: 14, style: .continuous)
                    .stroke(StudioTheme.border, lineWidth: 1)
            )
            .clipShape(RoundedRectangle(cornerRadius: 14, style: .continuous))
        }
        .buttonStyle(.plain)
    }

    private var transportDock: some View {
        HStack(spacing: 14) {
            Button {
                viewModel.handleTapTempo()
            } label: {
                VStack(spacing: 2) {
                    Text("TAP")
                        .font(.subheadline.weight(.bold))
                        .foregroundStyle(StudioTheme.textPrimary)
                    Text(viewModel.tapHintText)
                        .font(.caption)
                        .foregroundStyle(StudioTheme.textMuted)
                }
                .frame(maxWidth: .infinity)
                .frame(height: 60)
                .background(StudioTheme.surface)
                .overlay(
                    RoundedRectangle(cornerRadius: 18, style: .continuous)
                        .stroke(StudioTheme.border, lineWidth: 1)
                )
                .clipShape(RoundedRectangle(cornerRadius: 18, style: .continuous))
            }
            .buttonStyle(.plain)

            Button {
                viewModel.togglePlay()
            } label: {
                Text(viewModel.isPlaying ? "STOP" : "START")
                    .font(.subheadline.weight(.bold))
                    .foregroundStyle(viewModel.isPlaying ? Color.white : StudioTheme.background)
                    .frame(width: 74, height: 74)
                    .background(viewModel.isPlaying ? StudioTheme.crimson : StudioTheme.amber)
                    .clipShape(Circle())
                    .shadow(
                        color: (viewModel.isPlaying ? StudioTheme.crimson : StudioTheme.amber).opacity(0.35),
                        radius: 12,
                        y: 4
                    )
            }
            .buttonStyle(.plain)

            Button {
                withAnimation(.spring(response: 0.28, dampingFraction: 0.85)) {
                    if viewModel.isAutoBpmListening {
                        viewModel.stopAutoBpm()
                    } else {
                        viewModel.startAutoBpm()
                    }
                }
            } label: {
                VStack(spacing: 2) {
                    Text("AUTO")
                        .font(.subheadline.weight(.bold))
                        .foregroundStyle(StudioTheme.amber)
                    Text("mic")
                        .font(.caption)
                        .foregroundStyle(StudioTheme.textMuted)
                }
                .frame(maxWidth: .infinity)
                .frame(height: 60)
                .background(StudioTheme.surface)
                .overlay(
                    RoundedRectangle(cornerRadius: 18, style: .continuous)
                        .stroke(
                            viewModel.isAutoBpmListening ? StudioTheme.amber : StudioTheme.border,
                            lineWidth: 1
                        )
                )
                .clipShape(RoundedRectangle(cornerRadius: 18, style: .continuous))
            }
            .buttonStyle(.plain)
        }
        .padding(.top, 4)
    }
}
