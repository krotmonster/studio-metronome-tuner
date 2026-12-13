package com.studioaudio.studiometronome.audio

import android.content.Context
import android.os.Build
import android.os.VibrationEffect
import android.os.Vibrator
import android.os.VibratorManager

class AndroidHapticsManager(context: Context) {
    private val vibrator: Vibrator? = if (Build.VERSION.SDK_INT >= Build.VERSION_CODES.S) {
        val mgr = context.getSystemService(Context.VIBRATOR_MANAGER_SERVICE) as? VibratorManager
        mgr?.defaultVibrator
    } else {
        @Suppress("DEPRECATION")
        context.getSystemService(Context.VIBRATOR_SERVICE) as? Vibrator
    }

    fun playBeat(accent: Boolean) {
        val vib = vibrator ?: return
        if (!vib.hasVibrator()) return
        try {
            val durationMs = if (accent) 26L else 14L
            val amplitude = if (accent) 255 else 140
            vib.vibrate(VibrationEffect.createOneShot(durationMs, amplitude))
        } catch (_: SecurityException) {
            // Ignore if vibration permission/setting is restricted
        } catch (_: RuntimeException) {
            // Ignore hardware vibrator errors
        }
    }
}
