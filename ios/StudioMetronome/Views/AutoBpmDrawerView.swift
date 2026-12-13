import SwiftUI

struct AutoBpmDrawerView: View {
    @ObservedObject var viewModel: AppViewModel

    var body: some View {
        VStack(spacing: 10) {
            HStack {
                HStack(spacing: 8) {
                    Circle()
                        .fill(StudioTheme.amber)
                        .frame(width: 8, height: 8)
                    Text(viewModel.autoBpm.hasEstimate ? "Tempo locked" : "Listening to rhythm (mic)...")
                        .font(.caption.weight(.semibold))
                        .foregroundStyle(StudioTheme.textPrimary)
                }
                Spacer()
                Text("\(viewModel.autoBpm.confidencePercent)%")
                    .font(.caption.monospacedDigit().weight(.semibold))
                    .foregroundStyle(StudioTheme.emerald)
            }

            HStack(alignment: .center, spacing: 4) {
                ForEach(Array(viewModel.autoBpm.waveform.enumerated()), id: \.offset) { _, level in
                    RoundedRectangle(cornerRadius: 2, style: .continuous)
                        .fill(StudioTheme.amber)
                        .frame(width: 4, height: max(4, CGFloat(level) * 28))
                        .animation(.easeOut(duration: 0.08), value: level)
                }
            }
            .frame(height: 30)

            HStack {
                HStack(spacing: 4) {
                    Text("Detected:")
                        .font(.caption)
                        .foregroundStyle(StudioTheme.textSecondary)
                    Text(viewModel.autoBpm.hasEstimate ? "\(viewModel.autoBpm.detectedBpm) BPM" : "-- BPM")
                        .font(.subheadline.weight(.bold).monospacedDigit())
                        .foregroundStyle(StudioTheme.amber)
                }

                Spacer()

                Button {
                    viewModel.applyDetectedAutoBpm()
                } label: {
                    Text("Apply")
                        .font(.caption.weight(.semibold))
                        .foregroundStyle(StudioTheme.background)
                        .padding(.horizontal, 12)
                        .padding(.vertical, 7)
                        .background(viewModel.autoBpm.hasEstimate ? StudioTheme.emerald : StudioTheme.emerald.opacity(0.35))
                        .clipShape(RoundedRectangle(cornerRadius: 9, style: .continuous))
                }
                .disabled(!viewModel.autoBpm.hasEstimate)
                .buttonStyle(.plain)

                Button {
                    viewModel.stopAutoBpm()
                } label: {
                    Image(systemName: "xmark")
                        .font(.caption.weight(.bold))
                        .foregroundStyle(StudioTheme.textSecondary)
                        .padding(8)
                        .background(StudioTheme.border)
                        .clipShape(RoundedRectangle(cornerRadius: 9, style: .continuous))
                }
                .buttonStyle(.plain)
            }
        }
        .padding(12)
        .background(StudioTheme.surface)
        .overlay(
            RoundedRectangle(cornerRadius: 18, style: .continuous)
                .stroke(StudioTheme.amber.opacity(0.55), lineWidth: 1)
        )
        .clipShape(RoundedRectangle(cornerRadius: 18, style: .continuous))
    }
}
