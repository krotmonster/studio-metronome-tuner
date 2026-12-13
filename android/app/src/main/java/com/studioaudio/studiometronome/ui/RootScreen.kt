package com.studioaudio.studiometronome.ui

import android.Manifest
import androidx.activity.compose.rememberLauncherForActivityResult
import androidx.activity.result.contract.ActivityResultContracts
import androidx.compose.foundation.background
import androidx.compose.foundation.border
import androidx.compose.foundation.clickable
import androidx.compose.foundation.layout.Arrangement
import androidx.compose.foundation.layout.Box
import androidx.compose.foundation.layout.Column
import androidx.compose.foundation.layout.Row
import androidx.compose.foundation.layout.fillMaxSize
import androidx.compose.foundation.layout.fillMaxWidth
import androidx.compose.foundation.layout.padding
import androidx.compose.foundation.layout.systemBarsPadding
import androidx.compose.foundation.shape.RoundedCornerShape
import androidx.compose.material3.Text
import androidx.compose.runtime.Composable
import androidx.compose.runtime.collectAsState
import androidx.compose.runtime.getValue
import androidx.compose.ui.Alignment
import androidx.compose.ui.Modifier
import androidx.compose.ui.draw.clip
import androidx.compose.ui.graphics.Color
import androidx.compose.ui.text.font.FontFamily
import androidx.compose.ui.text.font.FontWeight
import androidx.compose.ui.unit.dp
import androidx.compose.ui.unit.sp
import androidx.lifecycle.viewmodel.compose.viewModel
import com.studioaudio.studiometronome.model.AppTab
import com.studioaudio.studiometronome.model.StudioViewModel
import com.studioaudio.studiometronome.ui.theme.StudioColors

@Composable
fun RootScreen(viewModel: StudioViewModel = viewModel()) {
    val state by viewModel.uiState.collectAsState()

    val micPermissionLauncher = rememberLauncherForActivityResult(
        contract = ActivityResultContracts.RequestPermission()
    ) { granted ->
        viewModel.onMicPermissionResult(granted)
    }

    val requestMic: () -> Unit = {
        micPermissionLauncher.launch(Manifest.permission.RECORD_AUDIO)
    }

    Column(
        modifier = Modifier
            .fillMaxSize()
            .background(StudioColors.Background)
            .systemBarsPadding()
            .padding(horizontal = 16.dp, vertical = 10.dp),
        verticalArrangement = Arrangement.spacedBy(12.dp)
    ) {
        // Top segmented header + A4 button
        Row(
            modifier = Modifier.fillMaxWidth(),
            horizontalArrangement = Arrangement.spacedBy(10.dp),
            verticalAlignment = Alignment.CenterVertically
        ) {
            Row(
                modifier = Modifier
                    .weight(1f)
                    .clip(RoundedCornerShape(14.dp))
                    .background(StudioColors.Surface)
                    .border(1.dp, StudioColors.Border, RoundedCornerShape(14.dp))
                    .padding(4.dp),
                horizontalArrangement = Arrangement.spacedBy(4.dp)
            ) {
                AppTab.entries.forEach { tab ->
                    val selected = state.selectedTab == tab
                    Box(
                        modifier = Modifier
                            .weight(1f)
                            .clip(RoundedCornerShape(10.dp))
                            .background(if (selected) StudioColors.Amber else Color.Transparent)
                            .clickable { viewModel.selectTab(tab, requestMic) }
                            .padding(vertical = 9.dp),
                        contentAlignment = Alignment.Center
                    ) {
                        Text(
                            text = tab.label,
                            fontSize = 14.sp,
                            fontWeight = FontWeight.SemiBold,
                            color = if (selected) StudioColors.Background else StudioColors.TextSecondary
                        )
                    }
                }
            }

            Box(
                modifier = Modifier
                    .clip(RoundedCornerShape(12.dp))
                    .background(StudioColors.Surface)
                    .border(1.dp, StudioColors.Border, RoundedCornerShape(12.dp))
                    .clickable { viewModel.cycleA4Reference() }
                    .padding(horizontal = 12.dp, vertical = 10.dp),
                contentAlignment = Alignment.Center
            ) {
                Text(
                    text = "${state.a4Hz}",
                    fontSize = 13.sp,
                    fontFamily = FontFamily.Monospace,
                    fontWeight = FontWeight.SemiBold,
                    color = StudioColors.TextSecondary
                )
            }
        }

        if (state.micPermissionGranted == false) {
            Row(
                modifier = Modifier
                    .fillMaxWidth()
                    .clip(RoundedCornerShape(12.dp))
                    .background(StudioColors.Surface)
                    .border(1.dp, StudioColors.Amber.copy(alpha = 0.6f), RoundedCornerShape(12.dp))
                    .clickable { requestMic() }
                    .padding(10.dp),
                verticalAlignment = Alignment.CenterVertically
            ) {
                Text(
                    text = "Microphone access denied. Tap to allow access for Tuner and Auto-BPM.",
                    fontSize = 12.sp,
                    color = StudioColors.TextPrimary
                )
            }
        }

        Box(modifier = Modifier.weight(1f).fillMaxWidth()) {
            when (state.selectedTab) {
                AppTab.METRONOME -> MetronomeScreen(
                    state = state,
                    onTogglePlay = { viewModel.togglePlay() },
                    onAdjustBpm = { viewModel.adjustBpm(it) },
                    onSetBpm = { viewModel.setBpm(it) },
                    onCycleSignature = { viewModel.cycleSignature() },
                    onCycleSubdivision = { viewModel.cycleSubdivision() },
                    onToggleHaptics = { viewModel.toggleHaptics() },
                    onCycleBeatState = { viewModel.cycleBeatState(it) },
                    onTapTempo = { viewModel.handleTapTempo() },
                    onStartAutoBpm = { viewModel.startAutoBpm(requestMic) },
                    onStopAutoBpm = { viewModel.stopAutoBpm() },
                    onApplyAutoBpm = { viewModel.applyDetectedAutoBpm() }
                )

                AppTab.TUNER -> TunerScreen(
                    state = state,
                    onToggleMode = { viewModel.toggleTunerMode() },
                    onSelectString = { viewModel.selectGuitarString(it) }
                )
            }
        }
    }
}
