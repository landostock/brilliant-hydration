// SPDX-License-Identifier: MPL-2.0

package com.brillianthydration.companion

import androidx.compose.foundation.isSystemInDarkTheme
import androidx.compose.material3.MaterialTheme
import androidx.compose.material3.Typography
import androidx.compose.material3.darkColorScheme
import androidx.compose.material3.lightColorScheme
import androidx.compose.runtime.Composable
import androidx.compose.ui.graphics.Color

val WaterCyan = Color(0xFF00D8C8)
val WaterBlue = Color(0xFF315BFF)
val HealthyGreen = Color(0xFF3BC783)
val WarmAmber = Color(0xFFE4A941)

private val DarkColors = darkColorScheme(
    primary = WaterCyan,
    onPrimary = Color(0xFF00201D),
    secondary = WaterBlue,
    onSecondary = Color.White,
    tertiary = HealthyGreen,
    background = Color(0xFF08100F),
    onBackground = Color(0xFFE5ECEA),
    surface = Color(0xFF111918),
    onSurface = Color(0xFFE5ECEA),
    surfaceVariant = Color(0xFF1A2422),
    onSurfaceVariant = Color(0xFFAAB8B5),
    outline = Color(0xFF52625F),
    error = Color(0xFFFFB4AB),
)

private val LightColors = lightColorScheme(
    primary = Color(0xFF006B62),
    onPrimary = Color.White,
    secondary = Color(0xFF234ED9),
    onSecondary = Color.White,
    tertiary = Color(0xFF176B45),
    background = Color(0xFFF5F9F8),
    onBackground = Color(0xFF17201E),
    surface = Color.White,
    onSurface = Color(0xFF17201E),
    surfaceVariant = Color(0xFFE4ECEA),
    onSurfaceVariant = Color(0xFF52605D),
    outline = Color(0xFF7A8985),
    error = Color(0xFFBA1A1A),
)

@Composable
fun BrilliantTheme(content: @Composable () -> Unit) {
    MaterialTheme(
        colorScheme = if (isSystemInDarkTheme()) DarkColors else LightColors,
        typography = Typography(),
        content = content,
    )
}
