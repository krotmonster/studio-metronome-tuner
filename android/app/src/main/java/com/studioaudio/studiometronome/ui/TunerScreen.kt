package com.studioaudio.studiometronome.ui

import androidx.compose.animation.core.animateFloatAsState
import androidx.compose.animation.core.tween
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
import androidx.compose.foundation.layout.width
import androidx.compose.foundation.shape.CircleShape
import androidx.compose.foundation.shape.RoundedCornerShape
import androidx.compose.material3.Text
import androidx.compose.runtime.Composable
import androidx.compose.runtime.getValue
import androidx.compose.ui.Alignment
import androidx.compose.ui.Modifier
import androidx.compose.ui.draw.clip
import androidx.compose.ui.geometry.Offset
import androidx.compose.ui.geometry.Size
import androidx.compose.ui.graphics.StrokeCap
import androidx.compose.ui.graphics.drawscope.Stroke
import androidx.compose.ui.text.font.FontFamily
import androidx.compose.ui.text.font.FontWeight
import androidx.compose.ui.unit.dp
import androidx.compose.ui.unit.sp
import com.studioaudio.studiometronome.model.GuitarString
import com.studioaudio.studiometronome.model.StudioUiState
import com.studioaudio.studiometronome.model.TunerMode
import com.studioaudio.studiometronome.ui.theme.StudioColors
import java.util.Locale
import kotlin.math.PI
import kotlin.math.cos
import kotlin.math.roundToInt
import kotlin.math.sin

@Composable
fun TunerScreen(
    state: StudioUiState,
    onToggleMode: () -> Unit,
    onSelectString: (GuitarString) -> Unit
) {
    val clampedCents = state.pitch.cents.coerceIn(-50.0, 50.0)
    val targetAngle = if (state.pitch.valid) ((clampedCents / 50.0) * 65.0).toFloat() else 0f
    val needleAngle by animateFloatAsState(
        targetValue = targetAngle,
        animationSpec = tween(durationMillis = 80),
        label = "tunerNeedle"
    )

    Column(
        modifier = Modifier.fillMaxSize(),
        verticalArrangement = Arrangement.spacedBy(16.dp)
    ) {
        // Mode Header
        Row(
            modifier = Modifier.fillMaxWidth(),
            horizontalArrangement = Arrangement.SpaceBetween,
            verticalAlignment = Alignment.CenterVertically
        ) {
            Row(
                modifier = Modifier
                    .clip(CircleShape)
                    .background(StudioColors.Surface)
                    .border(1.dp, StudioColors.Border, CircleShape)
                    .clickable { onToggleMode() }
                    .padding(horizontal = 12.dp, vertical = 7.dp),
                horizontalArrangement = Arrangement.spacedBy(4.dp)
            ) {
                Text(
                    text = "Mode:",
                    fontSize = 12.sp,
                    color = StudioColors.TextSecondary
                )
                Text(
                    text = state.tunerMode.label,
                    fontSize = 12.sp,
                    fontWeight = FontWeight.SemiBold,
                    color = StudioColors.Amber
                )
            }

            Text(
                text = "A4 = ${state.a4Hz} Hz",
                fontSize = 12.sp,
                fontFamily = FontFamily.Monospace,
                color = StudioColors.TextSecondary
            )
        }

        // Arc Gauge Card
        Column(
            modifier = Modifier
                .fillMaxWidth()
                .clip(RoundedCornerShape(26.dp))
                .background(StudioColors.Surface)
                .border(1.dp, StudioColors.Border, RoundedCornerShape(26.dp))
                .padding(horizontal = 16.dp, vertical = 20.dp),
            horizontalAlignment = Alignment.CenterHorizontally,
            verticalArrangement = Arrangement.spacedBy(10.dp)
        ) {
            Box(
                modifier = Modifier
                    .width(240.dp)
                    .height(140.dp),
                contentAlignment = Alignment.BottomCenter
            ) {
                Canvas(modifier = Modifier.fillMaxSize()) {
                    val strokePx = 10.dp.toPx()
                    val radius = (size.width / 2f).coerceAtMost(size.height - 14.dp.toPx())
                    val center = Offset(size.width / 2f, size.height - 10.dp.toPx())
                    val arcTopLeft = Offset(center.x - radius, center.y - radius)
                    val arcSize = Size(radius * 2f, radius * 2f)

                    drawArc(
                        color = StudioColors.Border,
                        startAngle = 180f,
                        sweepAngle = 180f,
                        useCenter = false,
                        topLeft = arcTopLeft,
                        size = arcSize,
                        style = Stroke(width = strokePx, cap = StrokeCap.Round)
                    )

                    drawArc(
                        color = StudioColors.Emerald,
                        startAngle = -98f,
                        sweepAngle = 16f,
                        useCenter = false,
                        topLeft = arcTopLeft,
                        size = arcSize,
                        style = Stroke(width = strokePx, cap = StrokeCap.Round)
                    )

                    val rad = (needleAngle - 90f) * (PI / 180.0)
                    val needleLen = radius - 12.dp.toPx()
                    val tip = Offset(
                        x = center.x + (cos(rad) * needleLen).toFloat(),
                        y = center.y + (sin(rad) * needleLen).toFloat()
                    )

                    val needleColor = if (state.pitch.isInTune) StudioColors.Emerald else StudioColors.Amber
                    drawLine(
                        color = needleColor,
                        start = center,
                        end = tip,
                        strokeWidth = 3.5.dp.toPx(),
                        cap = StrokeCap.Round
                    )
                    drawCircle(
                        color = StudioColors.Amber,
                        radius = 7.dp.toPx(),
                        center = center
                    )
                    drawCircle(
                        color = StudioColors.TextPrimary,
                        radius = 4.dp.toPx(),
                        center = center
                    )
                }
            }

            Row(
                modifier = Modifier
                    .fillMaxWidth()
                    .padding(horizontal = 16.dp),
                horizontalArrangement = Arrangement.SpaceBetween
            ) {
                Text(text = "-50¢", fontSize = 12.sp, color = StudioColors.TextSecondary)
                Text(
                    text = "0¢",
                    fontSize = 12.sp,
                    fontWeight = FontWeight.SemiBold,
                    color = StudioColors.Emerald
                )
                Text(text = "+50¢", fontSize = 12.sp, color = StudioColors.TextSecondary)
            }

            Row(
                verticalAlignment = Alignment.Bottom,
                horizontalArrangement = Arrangement.spacedBy(10.dp)
            ) {
                Text(
                    text = if (state.pitch.valid) state.pitch.noteText else "—",
                    fontSize = 54.sp,
                    fontWeight = FontWeight.Bold,
                    color = StudioColors.TextPrimary
                )
                if (state.pitch.valid) {
                    Text(
                        text = String.format(Locale.US, "%.1f Hz", state.pitch.frequencyHz),
                        fontSize = 14.sp,
                        fontFamily = FontFamily.Monospace,
                        color = StudioColors.TextSecondary,
                        modifier = Modifier.padding(bottom = 10.dp)
                    )
                }
            }

            val centsInt = state.pitch.cents.roundToInt()
            val badgeText = when {
                !state.pitch.valid -> "Play a note..."
                state.pitch.isInTune -> "${if (centsInt > 0) "+" else ""}$centsInt¢ · In Tune"
                centsInt < 0 -> "$centsInt¢ · Tune Up"
                else -> "+$centsInt¢ · Tune Down"
            }
            val badgeColor = when {
                !state.pitch.valid -> StudioColors.TextMuted
                state.pitch.isInTune -> StudioColors.Emerald
                else -> StudioColors.Amber
            }
            val badgeBg = if (!state.pitch.valid) StudioColors.SurfaceMuted else badgeColor.copy(alpha = 0.16f)

            Box(
                modifier = Modifier
                    .clip(CircleShape)
                    .background(badgeBg)
                    .padding(horizontal = 14.dp, vertical = 6.dp)
            ) {
                Text(
                    text = badgeText,
                    fontSize = 12.sp,
                    fontWeight = FontWeight.SemiBold,
                    color = badgeColor
                )
            }
        }

        if (state.tunerMode == TunerMode.GUITAR) {
            Column(verticalArrangement = Arrangement.spacedBy(8.dp)) {
                Text(
                    text = "Target String (Standard Tuning)",
                    fontSize = 12.sp,
                    color = StudioColors.TextSecondary
                )
                Row(
                    modifier = Modifier.fillMaxWidth(),
                    horizontalArrangement = Arrangement.spacedBy(6.dp)
                ) {
                    GuitarString.standard.forEach { str ->
                        val selected = state.selectedString == str
                        val detected = state.pitch.valid && state.pitch.midiNote == str.midiNote
                        Column(
                            modifier = Modifier
                                .weight(1f)
                                .clip(RoundedCornerShape(12.dp))
                                .background(if (selected) StudioColors.Amber else StudioColors.Surface)
                                .border(
                                    width = if (detected) 2.dp else 1.dp,
                                    color = if (detected) StudioColors.Emerald else StudioColors.Border,
                                    shape = RoundedCornerShape(12.dp)
                                )
                                .clickable { onSelectString(str) }
                                .padding(vertical = 10.dp),
                            horizontalAlignment = Alignment.CenterHorizontally
                        ) {
                            Text(
                                text = str.name,
                                fontSize = 13.sp,
                                fontWeight = FontWeight.Bold,
                                color = if (selected) StudioColors.Background else StudioColors.TextPrimary
                            )
                            Text(
                                text = "${str.number}",
                                fontSize = 12.sp,
                                color = (if (selected) StudioColors.Background else StudioColors.TextPrimary).copy(alpha = 0.75f)
                            )
                        }
                    }
                }
            }
        }

        Spacer(modifier = Modifier.weight(1f))

        Text(
            text = "YIN pitch detection with noise gate · 40–1400 Hz",
            fontSize = 12.sp,
            color = StudioColors.TextMuted,
            modifier = Modifier
                .align(Alignment.CenterHorizontally)
                .padding(bottom = 6.dp)
        )
    }
}
