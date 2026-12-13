package com.studioaudio.studiometronome.ui

import androidx.compose.animation.AnimatedVisibility
import androidx.compose.animation.core.animateFloatAsState
import androidx.compose.animation.core.tween
import androidx.compose.animation.fadeIn
import androidx.compose.animation.fadeOut
import androidx.compose.foundation.Canvas
import androidx.compose.foundation.background
import androidx.compose.foundation.border
import androidx.compose.foundation.clickable
import androidx.compose.foundation.layout.Arrangement
import androidx.compose.foundation.layout.Box
import androidx.compose.foundation.layout.Column
import androidx.compose.foundation.layout.Row
import androidx.compose.foundation.layout.Spacer
import androidx.compose.foundation.layout.fillMaxSize
import androidx.compose.foundation.layout.fillMaxWidth
import androidx.compose.foundation.layout.height
import androidx.compose.foundation.layout.padding
import androidx.compose.foundation.layout.size
import androidx.compose.foundation.shape.CircleShape
import androidx.compose.foundation.shape.RoundedCornerShape
import androidx.compose.material3.Slider
import androidx.compose.material3.SliderDefaults
import androidx.compose.material3.Text
import androidx.compose.runtime.Composable
import androidx.compose.runtime.getValue
import androidx.compose.ui.Alignment
import androidx.compose.ui.Modifier
import androidx.compose.ui.draw.clip
import androidx.compose.ui.draw.shadow
import androidx.compose.ui.graphics.Color
import androidx.compose.ui.graphics.StrokeCap
import androidx.compose.ui.graphics.drawscope.Stroke
import androidx.compose.ui.text.font.FontFamily
import androidx.compose.ui.text.font.FontWeight
import androidx.compose.ui.text.style.TextOverflow
import androidx.compose.ui.unit.dp
import androidx.compose.ui.unit.sp
import com.studioaudio.studiometronome.model.BeatState
import com.studioaudio.studiometronome.model.StudioUiState
import com.studioaudio.studiometronome.model.TempoMarking
import com.studioaudio.studiometronome.ui.theme.StudioColors

@Composable
fun MetronomeScreen(
    state: StudioUiState,
    onTogglePlay: () -> Unit,
    onAdjustBpm: (Int) -> Unit,
    onSetBpm: (Int) -> Unit,
    onCycleSignature: () -> Unit,
    onCycleSubdivision: () -> Unit,
    onToggleHaptics: () -> Unit,
    onCycleBeatState: (Int) -> Unit,
    onTapTempo: () -> Unit,
    onStartAutoBpm: () -> Unit,
    onStopAutoBpm: () -> Unit,
    onApplyAutoBpm: () -> Unit
) {
    val sweepFraction by animateFloatAsState(
        targetValue = if (state.pulseActive) 1.0f else 0.28f,
        animationSpec = tween(durationMillis = 95),
        label = "pulseSweep"
    )
    val ringAlpha by animateFloatAsState(
        targetValue = if (state.pulseActive) 1.0f else 0.4f,
        animationSpec = tween(durationMillis = 95),
        label = "pulseAlpha"
    )

    Column(
        modifier = Modifier.fillMaxSize(),
        verticalArrangement = Arrangement.SpaceBetween
    ) {
        // LED Beat Bars
        Column(verticalArrangement = Arrangement.spacedBy(6.dp)) {
            Row(
                modifier = Modifier.fillMaxWidth(),
                horizontalArrangement = Arrangement.spacedBy(8.dp)
            ) {
                for (index in 0 until state.signature.beatsPerBar) {
                    val beatState = state.beatStates[index]
                    val isActive = state.isPlaying && state.currentBeat == index
                    val fill = when (beatState) {
                        BeatState.ACCENT -> if (isActive) StudioColors.Amber else StudioColors.AmberDim
                        BeatState.NORMAL -> if (isActive) StudioColors.TextPrimary else StudioColors.BorderHighlight
                        BeatState.MUTE -> StudioColors.SurfaceMuted
                    }
                    Box(
                        modifier = Modifier
                            .weight(1f)
                            .height(if (isActive) 16.dp else 14.dp)
                            .clip(RoundedCornerShape(8.dp))
                            .background(fill)
                            .border(
                                width = if (isActive) 1.dp else 0.dp,
                                color = if (isActive) Color.White.copy(alpha = 0.6f) else Color.Transparent,
                                shape = RoundedCornerShape(8.dp)
                            )
                            .clickable { onCycleBeatState(index) }
                    )
                }
            }

            Row(
                modifier = Modifier.fillMaxWidth(),
                horizontalArrangement = Arrangement.SpaceBetween
            ) {
                Text(
                    text = "Tap beat: accent / normal / mute",
                    fontSize = 12.sp,
                    color = StudioColors.TextMuted
                )
                Text(
                    text = "${state.currentBeat + 1} / ${state.signature.beatsPerBar}",
                    fontSize = 12.sp,
                    fontFamily = FontFamily.Monospace,
                    color = StudioColors.TextSecondary
                )
            }
        }

        Spacer(modifier = Modifier.height(4.dp))

        // Central BPM Pulse Ring
        Box(
            modifier = Modifier
                .size(204.dp)
                .align(Alignment.CenterHorizontally),
            contentAlignment = Alignment.Center
        ) {
            Canvas(modifier = Modifier.fillMaxSize()) {
                val strokePx = 9.dp.toPx()
                drawArc(
                    color = StudioColors.Track,
                    startAngle = 0f,
                    sweepAngle = 360f,
                    useCenter = false,
                    style = Stroke(width = strokePx, cap = StrokeCap.Round)
                )
                drawArc(
                    color = StudioColors.Amber.copy(alpha = ringAlpha),
                    startAngle = -90f,
                    sweepAngle = 360f * sweepFraction,
                    useCenter = false,
                    style = Stroke(width = strokePx, cap = StrokeCap.Round)
                )
            }

            Column(horizontalAlignment = Alignment.CenterHorizontally) {
                Text(
                    text = TempoMarking.label(state.bpm).uppercase(),
                    fontSize = 12.sp,
                    fontWeight = FontWeight.SemiBold,
                    letterSpacing = 2.sp,
                    color = StudioColors.Amber
                )
                Text(
                    text = "${state.bpm}",
                    fontSize = 58.sp,
                    fontWeight = FontWeight.Bold,
                    color = StudioColors.TextPrimary
                )
                Text(
                    text = "BPM",
                    fontSize = 12.sp,
                    letterSpacing = 1.5.sp,
                    color = StudioColors.TextSecondary
                )
            }
        }

        // Fine Adjust + Slider
        Column(verticalArrangement = Arrangement.spacedBy(8.dp)) {
            Row(
                modifier = Modifier.fillMaxWidth(),
                horizontalArrangement = Arrangement.spacedBy(8.dp)
            ) {
                listOf(-5, -1, 1, 5).forEach { delta ->
                    Box(
                        modifier = Modifier
                            .weight(1f)
                            .clip(RoundedCornerShape(12.dp))
                            .background(StudioColors.Surface)
                            .border(1.dp, StudioColors.Border, RoundedCornerShape(12.dp))
                            .clickable { onAdjustBpm(delta) }
                            .padding(vertical = 10.dp),
                        contentAlignment = Alignment.Center
                    ) {
                        Text(
                            text = if (delta > 0) "+$delta" else "$delta",
                            fontSize = 14.sp,
                            fontWeight = FontWeight.SemiBold,
                            color = StudioColors.TextPrimary
                        )
                    }
                }
            }

            Slider(
                value = state.bpm.toFloat(),
                onValueChange = { onSetBpm(it.toInt()) },
                valueRange = 40f..240f,
                colors = SliderDefaults.colors(
                    thumbColor = StudioColors.Amber,
                    activeTrackColor = StudioColors.Amber,
                    inactiveTrackColor = StudioColors.Track
                )
            )
        }

        // 3 Settings Pills
        Row(
            modifier = Modifier.fillMaxWidth(),
            horizontalArrangement = Arrangement.spacedBy(8.dp)
        ) {
            SettingPill(
                title = "Time Sig",
                value = state.signature.label,
                valueColor = StudioColors.TextPrimary,
                modifier = Modifier.weight(1f),
                onClick = onCycleSignature
            )
            SettingPill(
                title = "Subdiv",
                value = state.subdivision.label,
                valueColor = StudioColors.TextPrimary,
                modifier = Modifier.weight(1f),
                onClick = onCycleSubdivision
            )
            SettingPill(
                title = "Haptics",
                value = if (state.hapticsEnabled) "On" else "Off",
                valueColor = if (state.hapticsEnabled) StudioColors.Emerald else StudioColors.TextMuted,
                modifier = Modifier.weight(1f),
                onClick = onToggleHaptics
            )
        }

        AnimatedVisibility(
            visible = state.isAutoBpmListening,
            enter = fadeIn(),
            exit = fadeOut()
        ) {
            AutoBpmDrawer(
                autoBpm = state.autoBpm,
                onApply = onApplyAutoBpm,
                onClose = onStopAutoBpm
            )
        }

        // Transport Dock
        Row(
            modifier = Modifier
                .fillMaxWidth()
                .padding(top = 2.dp),
            horizontalArrangement = Arrangement.spacedBy(14.dp),
            verticalAlignment = Alignment.CenterVertically
        ) {
            Box(
                modifier = Modifier
                    .weight(1f)
                    .height(60.dp)
                    .clip(RoundedCornerShape(18.dp))
                    .background(StudioColors.Surface)
                    .border(1.dp, StudioColors.Border, RoundedCornerShape(18.dp))
                    .clickable { onTapTempo() },
                contentAlignment = Alignment.Center
            ) {
                Column(horizontalAlignment = Alignment.CenterHorizontally) {
                    Text(
                        text = "TAP",
                        fontSize = 14.sp,
                        fontWeight = FontWeight.Bold,
                        color = StudioColors.TextPrimary
                    )
                    Text(
                        text = state.tapHintText,
                        fontSize = 12.sp,
                        color = StudioColors.TextMuted
                    )
                }
            }

            Box(
                modifier = Modifier
                    .size(72.dp)
                    .shadow(10.dp, CircleShape)
                    .clip(CircleShape)
                    .background(if (state.isPlaying) StudioColors.Crimson else StudioColors.Amber)
                    .clickable { onTogglePlay() },
                contentAlignment = Alignment.Center
            ) {
                Text(
                    text = if (state.isPlaying) "STOP" else "START",
                    fontSize = 14.sp,
                    fontWeight = FontWeight.Bold,
                    color = if (state.isPlaying) Color.White else StudioColors.Background
                )
            }

            Box(
                modifier = Modifier
                    .weight(1f)
                    .height(60.dp)
                    .clip(RoundedCornerShape(18.dp))
                    .background(StudioColors.Surface)
                    .border(
                        width = 1.dp,
                        color = if (state.isAutoBpmListening) StudioColors.Amber else StudioColors.Border,
                        shape = RoundedCornerShape(18.dp)
                    )
                    .clickable {
                        if (state.isAutoBpmListening) onStopAutoBpm() else onStartAutoBpm()
                    },
                contentAlignment = Alignment.Center
            ) {
                Column(horizontalAlignment = Alignment.CenterHorizontally) {
                    Text(
                        text = "AUTO",
                        fontSize = 14.sp,
                        fontWeight = FontWeight.Bold,
                        color = StudioColors.Amber
                    )
                    Text(
                        text = "mic",
                        fontSize = 12.sp,
                        color = StudioColors.TextMuted
                    )
                }
            }
        }
    }
}

@Composable
private fun SettingPill(
    title: String,
    value: String,
    valueColor: Color,
    modifier: Modifier = Modifier,
    onClick: () -> Unit
) {
    Column(
        modifier = modifier
            .clip(RoundedCornerShape(14.dp))
            .background(StudioColors.Surface)
            .border(1.dp, StudioColors.Border, RoundedCornerShape(14.dp))
            .clickable { onClick() }
            .padding(vertical = 10.dp, horizontal = 6.dp),
        horizontalAlignment = Alignment.CenterHorizontally,
        verticalArrangement = Arrangement.spacedBy(3.dp)
    ) {
        Text(
            text = title,
            fontSize = 12.sp,
            color = StudioColors.TextMuted
        )
        Text(
            text = value,
            fontSize = 13.sp,
            fontWeight = FontWeight.SemiBold,
            color = valueColor,
            maxLines = 1,
            overflow = TextOverflow.Ellipsis
        )
    }
}
