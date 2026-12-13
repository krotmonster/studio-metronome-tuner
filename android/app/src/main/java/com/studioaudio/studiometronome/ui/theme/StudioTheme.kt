package com.studioaudio.studiometronome.ui.theme

import androidx.compose.material3.MaterialTheme
import androidx.compose.material3.darkColorScheme
import androidx.compose.runtime.Composable
import androidx.compose.ui.graphics.Color

object StudioColors {
    val Background = Color(0xFF0B0D10)
    val Surface = Color(0xFF161B22)
    val SurfaceMuted = Color(0xFF13171D)
    val Track = Color(0xFF1E2530)
    val Border = Color(0xFF262E3A)
    val BorderHighlight = Color(0xFF3B4758)

    val Amber = Color(0xFFFF8A2B)
    val AmberDim = Color(0xFF9A4E16)
    val Emerald = Color(0xFF22C55E)
    val Crimson = Color(0xFFEF4444)

    val TextPrimary = Color(0xFFF1F5F9)
    val TextSecondary = Color(0xFF94A3B8)
    val TextMuted = Color(0xFF64748B)
}

private val StudioDarkColorScheme = darkColorScheme(
    primary = StudioColors.Amber,
    onPrimary = StudioColors.Background,
    secondary = StudioColors.Emerald,
    background = StudioColors.Background,
    surface = StudioColors.Surface,
    onBackground = StudioColors.TextPrimary,
    onSurface = StudioColors.TextPrimary
)

@Composable
fun StudioMetronomeTheme(content: @Composable () -> Unit) {
    MaterialTheme(
        colorScheme = StudioDarkColorScheme,
        content = content
    )
}
