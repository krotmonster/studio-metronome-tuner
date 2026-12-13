import SwiftUI

struct RootView: View {
    @StateObject private var viewModel = AppViewModel()

    var body: some View {
        ZStack {
            StudioTheme.background.ignoresSafeArea()

            VStack(spacing: 12) {
                topHeader

                if viewModel.micPermissionGranted == false {
                    micPermissionBanner
                }

                Group {
                    switch viewModel.selectedTab {
                    case .metronome:
                        MetronomeView(viewModel: viewModel)
                    case .tuner:
                        TunerView(viewModel: viewModel)
                    }
                }
                .frame(maxWidth: .infinity, maxHeight: .infinity)
            }
            .padding(.horizontal, 16)
            .padding(.top, 8)
            .padding(.bottom, 12)
        }
    }

    private var topHeader: some View {
        HStack(spacing: 10) {
            HStack(spacing: 4) {
                ForEach(AppTab.allCases, id: \.self) { tab in
                    let isSelected = viewModel.selectedTab == tab
                    Button {
                        withAnimation(.easeInOut(duration: 0.18)) {
                            viewModel.selectTab(tab)
                        }
                    } label: {
                        Text(tab.rawValue)
                            .font(.subheadline.weight(.semibold))
                            .frame(maxWidth: .infinity)
                            .padding(.vertical, 9)
                            .background(isSelected ? StudioTheme.amber : Color.clear)
                            .foregroundStyle(isSelected ? StudioTheme.background : StudioTheme.textSecondary)
                            .clipShape(RoundedRectangle(cornerRadius: 10, style: .continuous))
                    }
                    .buttonStyle(.plain)
                }
            }
            .padding(4)
            .background(StudioTheme.surface)
            .overlay(
                RoundedRectangle(cornerRadius: 14, style: .continuous)
                    .stroke(StudioTheme.border, lineWidth: 1)
            )
            .clipShape(RoundedRectangle(cornerRadius: 14, style: .continuous))

            Button {
                viewModel.cycleA4Reference()
            } label: {
                Text("\(viewModel.a4Hz)")
                    .font(.footnote.monospaced().weight(.semibold))
                    .foregroundStyle(StudioTheme.textSecondary)
                    .padding(.horizontal, 12)
                    .padding(.vertical, 10)
                    .background(StudioTheme.surface)
                    .overlay(
                        RoundedRectangle(cornerRadius: 12, style: .continuous)
                            .stroke(StudioTheme.border, lineWidth: 1)
                    )
                    .clipShape(RoundedRectangle(cornerRadius: 12, style: .continuous))
            }
            .buttonStyle(.plain)
            .accessibilityLabel("A4 Calibration")
        }
    }

    private var micPermissionBanner: some View {
        HStack(spacing: 8) {
            Image(systemName: "mic.slash.fill")
                .foregroundStyle(StudioTheme.amber)
            Text("Microphone access denied. Enable it in iPhone Settings to use Tuner and Auto-BPM.")
                .font(.caption)
                .foregroundStyle(StudioTheme.textPrimary)
            Spacer()
        }
        .padding(10)
        .background(StudioTheme.surface)
        .overlay(
            RoundedRectangle(cornerRadius: 12, style: .continuous)
                .stroke(StudioTheme.amber.opacity(0.6), lineWidth: 1)
        )
        .clipShape(RoundedRectangle(cornerRadius: 12, style: .continuous))
    }
}
