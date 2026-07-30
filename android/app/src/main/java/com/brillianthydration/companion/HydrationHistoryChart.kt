// SPDX-License-Identifier: MPL-2.0

package com.brillianthydration.companion

import androidx.annotation.StringRes
import androidx.compose.animation.AnimatedContent
import androidx.compose.animation.SizeTransform
import androidx.compose.animation.animateColorAsState
import androidx.compose.animation.core.Animatable
import androidx.compose.animation.core.FastOutSlowInEasing
import androidx.compose.animation.core.animateFloatAsState
import androidx.compose.animation.core.animateIntAsState
import androidx.compose.animation.core.tween
import androidx.compose.animation.fadeIn
import androidx.compose.animation.fadeOut
import androidx.compose.animation.slideInHorizontally
import androidx.compose.animation.slideOutHorizontally
import androidx.compose.animation.togetherWith
import androidx.compose.foundation.Canvas
import androidx.compose.foundation.gestures.detectHorizontalDragGestures
import androidx.compose.foundation.gestures.detectTapGestures
import androidx.compose.foundation.layout.Arrangement
import androidx.compose.foundation.layout.Box
import androidx.compose.foundation.layout.Column
import androidx.compose.foundation.layout.Row
import androidx.compose.foundation.layout.Spacer
import androidx.compose.foundation.layout.fillMaxSize
import androidx.compose.foundation.layout.fillMaxWidth
import androidx.compose.foundation.layout.height
import androidx.compose.foundation.layout.heightIn
import androidx.compose.foundation.layout.padding
import androidx.compose.foundation.layout.size
import androidx.compose.foundation.layout.width
import androidx.compose.material3.MaterialTheme
import androidx.compose.material3.SegmentedButton
import androidx.compose.material3.SegmentedButtonDefaults
import androidx.compose.material3.SingleChoiceSegmentedButtonRow
import androidx.compose.material3.Text
import androidx.compose.runtime.Composable
import androidx.compose.runtime.LaunchedEffect
import androidx.compose.runtime.getValue
import androidx.compose.runtime.mutableIntStateOf
import androidx.compose.runtime.mutableStateOf
import androidx.compose.runtime.remember
import androidx.compose.runtime.saveable.rememberSaveable
import androidx.compose.runtime.setValue
import androidx.compose.ui.Alignment
import androidx.compose.ui.Modifier
import androidx.compose.ui.geometry.CornerRadius
import androidx.compose.ui.geometry.Offset
import androidx.compose.ui.geometry.RoundRect
import androidx.compose.ui.graphics.Color
import androidx.compose.ui.graphics.Path
import androidx.compose.ui.graphics.StrokeCap
import androidx.compose.ui.graphics.StrokeJoin
import androidx.compose.ui.graphics.drawscope.Stroke
import androidx.compose.ui.hapticfeedback.HapticFeedbackType
import androidx.compose.ui.input.pointer.pointerInput
import androidx.compose.ui.platform.LocalHapticFeedback
import androidx.compose.ui.platform.LocalLocale
import androidx.compose.ui.res.stringResource
import androidx.compose.ui.semantics.contentDescription
import androidx.compose.ui.semantics.semantics
import androidx.compose.ui.text.font.FontWeight
import androidx.compose.ui.text.drawText
import androidx.compose.ui.text.rememberTextMeasurer
import androidx.compose.ui.text.style.TextAlign
import androidx.compose.ui.text.style.TextOverflow
import androidx.compose.ui.unit.dp
import androidx.compose.ui.unit.sp
import kotlinx.coroutines.delay
import java.text.NumberFormat
import java.time.DayOfWeek
import java.time.format.DateTimeFormatter
import java.time.format.FormatStyle
import java.time.format.TextStyle
import java.util.Locale
import kotlin.math.ceil
import kotlin.math.floor
import kotlin.math.log10
import kotlin.math.pow
import kotlin.math.roundToInt

private const val HISTORY_CHART_HEIGHT_DP = 184
private const val HISTORY_AXIS_WIDTH_DP = 42

private enum class HistoryPeriod(
    val dayCount: Int,
    @param:StringRes val labelRes: Int,
) {
    WEEK(7, R.string.seven_days),
    MONTH(30, R.string.thirty_days),
}

internal data class HydrationChartScale(
    val maximumMl: Int,
    val stepMl: Int,
)

internal data class HydrationPeriodSummary(
    val averageMl: Int,
    val goalsReached: Int,
    val trackedDays: Int,
)

internal data class GoalStepPoint(
    val x: Float,
    val targetMl: Float,
)

@Composable
internal fun HydrationHistorySection(snapshot: HydrationSnapshot) {
    var selectedDayCount by rememberSaveable { mutableIntStateOf(HistoryPeriod.WEEK.dayCount) }
    val period = HistoryPeriod.entries.first { it.dayCount == selectedDayCount }
    val days = remember(snapshot.days, period) {
        snapshot.recentDays(period.dayCount)
    }
    val summary = remember(days) { hydrationPeriodSummary(days) }

    Column(
        modifier = Modifier.padding(horizontal = 20.dp, vertical = 24.dp),
    ) {
        SectionLabel(stringResource(R.string.hydration_history))
        Spacer(Modifier.height(14.dp))
        HistoryPeriodSelector(
            selectedPeriod = period,
            onSelect = { selectedDayCount = it.dayCount },
        )
        Spacer(Modifier.height(22.dp))
        HistorySummary(
            averageMl = summary.averageMl,
            goalsReached = summary.goalsReached,
            dayCount = summary.trackedDays,
        )
        Spacer(Modifier.height(20.dp))
        AnimatedContent(
            targetState = period,
            transitionSpec = {
                val direction = if (
                    targetState.dayCount > initialState.dayCount
                ) {
                    1
                } else {
                    -1
                }
                (
                    fadeIn(tween(220)) +
                        slideInHorizontally(tween(360, easing = FastOutSlowInEasing)) {
                            direction * it / 8
                        }
                    ).togetherWith(
                    fadeOut(tween(160)) +
                        slideOutHorizontally(tween(260, easing = FastOutSlowInEasing)) {
                            -direction * it / 10
                        },
                ).using(SizeTransform(clip = false))
            },
            label = "hydration history period",
        ) { contentPeriod ->
            val contentDays = remember(snapshot.days, contentPeriod) {
                snapshot.recentDays(contentPeriod.dayCount)
            }
            val contentSummary = remember(contentDays) {
                hydrationPeriodSummary(contentDays)
            }
            HistoryChart(
                days = contentDays,
                period = contentPeriod,
                averageMl = contentSummary.averageMl,
                goalsReached = contentSummary.goalsReached,
            )
        }
    }
}

@Composable
private fun HistoryPeriodSelector(
    selectedPeriod: HistoryPeriod,
    onSelect: (HistoryPeriod) -> Unit,
) {
    SingleChoiceSegmentedButtonRow(
        modifier = Modifier.fillMaxWidth(),
    ) {
        HistoryPeriod.entries.forEachIndexed { index, period ->
            SegmentedButton(
                selected = selectedPeriod == period,
                onClick = { onSelect(period) },
                shape = SegmentedButtonDefaults.itemShape(
                    index = index,
                    count = HistoryPeriod.entries.size,
                ),
                label = {
                    Text(
                        text = stringResource(period.labelRes),
                        maxLines = 1,
                    )
                },
            )
        }
    }
}

@Composable
private fun HistorySummary(
    averageMl: Int,
    goalsReached: Int,
    dayCount: Int,
) {
    val displayedAverage by animateIntAsState(
        targetValue = averageMl,
        animationSpec = tween(320, easing = FastOutSlowInEasing),
        label = "daily hydration average",
    )
    Row(
        modifier = Modifier.fillMaxWidth(),
        horizontalArrangement = Arrangement.spacedBy(28.dp),
    ) {
        HistoryMetric(
            label = stringResource(R.string.daily_average),
            value = formatVolume(displayedAverage),
            modifier = Modifier.weight(1f),
        )
        HistoryMetric(
            label = stringResource(R.string.goals_reached),
            value = stringResource(R.string.goals_reached_value, goalsReached, dayCount),
            modifier = Modifier.weight(1f),
        )
    }
}

@Composable
private fun HistoryMetric(
    label: String,
    value: String,
    modifier: Modifier = Modifier,
) {
    Column(modifier = modifier) {
        Text(
            text = value,
            style = MaterialTheme.typography.titleLarge,
            fontWeight = FontWeight.SemiBold,
            maxLines = 1,
        )
        Spacer(Modifier.height(2.dp))
        Text(
            text = label,
            color = MaterialTheme.colorScheme.onSurfaceVariant,
            style = MaterialTheme.typography.bodySmall,
            modifier = Modifier.heightIn(min = 32.dp),
            maxLines = 2,
        )
    }
}

@Composable
private fun HistoryChart(
    days: List<HydrationDay>,
    period: HistoryPeriod,
    averageMl: Int,
    goalsReached: Int,
) {
    val locale = LocalLocale.current.platformLocale
    val historicalTargets = remember(days) { hydrationHistoricalTargets(days) }
    val scale = remember(days, historicalTargets) {
        hydrationChartScale(days, historicalTargets)
    }
    val animatedTotals = rememberAnimatedHydrationTotals(days, period)
    val animatedTargets = rememberAnimatedHydrationTargets(
        days = days,
        targetsMl = historicalTargets,
        period = period,
    )
    val animatedScaleMaximum by animateFloatAsState(
        targetValue = scale.maximumMl.toFloat(),
        animationSpec = tween(340, easing = FastOutSlowInEasing),
        label = "hydration chart scale",
    )
    val displayedMaximum = maxOf(
        animatedScaleMaximum,
        (animatedTotals.maxOrNull() ?: 0f) * 1.08f,
        (animatedTargets.maxOrNull() ?: 0f) * 1.08f,
        500f,
    )
    var selectedIndex by remember(period) {
        mutableIntStateOf(days.lastIndex.coerceAtLeast(0))
    }
    val selectedDay = days.getOrNull(selectedIndex)
    val chartDescription = stringResource(
        R.string.history_chart_description,
        formatVolume(averageMl),
        goalsReached,
    )

    Column(
        modifier = Modifier.semantics {
            contentDescription = chartDescription
        },
    ) {
        AnimatedContent(
            targetState = selectedDay?.dateKey,
            transitionSpec = {
                fadeIn(tween(180)).togetherWith(fadeOut(tween(120)))
            },
            label = "selected hydration day",
        ) { dateKey ->
            val dayIndex = days.indexOfFirst { it.dateKey == dateKey }
            SelectedDayHeader(
                day = days.getOrNull(dayIndex),
                targetMl = historicalTargets.getOrNull(dayIndex) ?: 0,
                locale = locale,
            )
        }
        Spacer(Modifier.height(12.dp))
        Row(
            modifier = Modifier.fillMaxWidth(),
            verticalAlignment = Alignment.Top,
        ) {
            Box(
                modifier = Modifier
                    .weight(1f)
                    .height(HISTORY_CHART_HEIGHT_DP.dp),
            ) {
                HydrationPlot(
                    days = days,
                    animatedTotals = animatedTotals,
                    animatedTargets = animatedTargets,
                    scale = scale,
                    displayedMaximumMl = displayedMaximum,
                    period = period,
                    selectedIndex = selectedIndex,
                )
                HistoryChartGestures(
                    dayCount = days.size,
                    onDaySelected = { selectedIndex = it },
                )
            }
            Spacer(Modifier.width(10.dp))
            HistoryAxis(
                scale = scale,
                displayedMaximumMl = displayedMaximum,
                modifier = Modifier
                    .width(HISTORY_AXIS_WIDTH_DP.dp)
                    .height(HISTORY_CHART_HEIGHT_DP.dp),
            )
        }
        Spacer(Modifier.height(10.dp))
        Row(modifier = Modifier.fillMaxWidth()) {
            HistoryDateLabels(
                days = days,
                period = period,
                locale = locale,
                selectedIndex = selectedIndex,
                modifier = Modifier.weight(1f),
            )
            Spacer(Modifier.width((HISTORY_AXIS_WIDTH_DP + 10).dp))
        }
        Spacer(Modifier.height(14.dp))
        GoalLegend()
    }
}

@Composable
private fun SelectedDayHeader(
    day: HydrationDay?,
    targetMl: Int,
    locale: Locale,
) {
    val displayedTotal by animateIntAsState(
        targetValue = day?.totalMl ?: 0,
        animationSpec = tween(300, easing = FastOutSlowInEasing),
        label = "selected hydration total",
    )
    val displayedTarget by animateIntAsState(
        targetValue = targetMl,
        animationSpec = tween(300, easing = FastOutSlowInEasing),
        label = "selected hydration target",
    )
    val date = day?.date?.format(
        DateTimeFormatter.ofLocalizedDate(FormatStyle.MEDIUM).withLocale(locale),
    ).orEmpty()
    Row(
        modifier = Modifier
            .fillMaxWidth()
            .height(28.dp),
        verticalAlignment = Alignment.CenterVertically,
    ) {
        Text(
            text = date,
            color = MaterialTheme.colorScheme.onSurfaceVariant,
            style = MaterialTheme.typography.bodyMedium,
            modifier = Modifier.weight(1f),
            maxLines = 1,
            overflow = TextOverflow.Ellipsis,
        )
        Text(
            text = "${formatVolume(displayedTotal)} / ${formatVolume(displayedTarget)}",
            style = MaterialTheme.typography.titleMedium,
            fontWeight = FontWeight.SemiBold,
            maxLines = 1,
        )
    }
}

@Composable
private fun HydrationPlot(
    days: List<HydrationDay>,
    animatedTotals: List<Float>,
    animatedTargets: List<Float>,
    scale: HydrationChartScale,
    displayedMaximumMl: Float,
    period: HistoryPeriod,
    selectedIndex: Int,
) {
    val regularBar = WaterCyan
    val completedBar = MaterialTheme.colorScheme.secondary
    val gridColor = MaterialTheme.colorScheme.outlineVariant.copy(alpha = 0.46f)
    val selectionColor = MaterialTheme.colorScheme.surfaceVariant.copy(alpha = 0.52f)
    val barShadowColor = Color.Black.copy(alpha = 0.18f)
    val barColors = days.map { day ->
        val animatedColor by animateColorAsState(
            targetValue = if (day.targetMl > 0 && day.totalMl >= day.targetMl) {
                completedBar
            } else {
                regularBar
            },
            animationSpec = tween(260),
            label = "hydration goal color",
        )
        animatedColor
    }
    val animatedIndex by animateFloatAsState(
        targetValue = selectedIndex.toFloat(),
        animationSpec = tween(150, easing = FastOutSlowInEasing),
        label = "selected hydration column",
    )
    val thickness = if (period == HistoryPeriod.WEEK) 22.dp else 7.dp
    val spacing = if (period == HistoryPeriod.WEEK) 4.dp else 2.dp
    val selectionExtraWidth = if (period == HistoryPeriod.WEEK) 12.dp else 4.dp

    Canvas(modifier = Modifier.fillMaxSize()) {
        if (days.isEmpty()) return@Canvas
        val maximum = displayedMaximumMl.coerceAtLeast(1f)
        val barWidth = thickness.toPx()
        val edgeInset = (thickness + spacing).toPx() / 2f
        val usableWidth = (size.width - edgeInset * 2f).coerceAtLeast(0f)
        val centerForIndex: (Float) -> Float = { index ->
            if (days.size == 1) {
                size.width / 2f
            } else {
                edgeInset + usableWidth * (index / (days.size - 1).toFloat())
            }
        }
        val yForValue: (Float) -> Float = { value ->
            hydrationValueY(
                valueMl = value,
                maximumMl = maximum,
                heightPx = size.height,
            )
        }

        val selectedCenter = centerForIndex(
            animatedIndex.coerceIn(0f, days.lastIndex.toFloat()),
        )
        val selectionWidth = (thickness + selectionExtraWidth).toPx()
        drawRoundRect(
            color = selectionColor,
            topLeft = Offset(selectedCenter - selectionWidth / 2f, 0f),
            size = androidx.compose.ui.geometry.Size(selectionWidth, size.height),
            cornerRadius = CornerRadius(6.dp.toPx()),
        )

        var gridValue = 0
        while (
            gridValue <= scale.maximumMl &&
            gridValue.toFloat() <= maximum
        ) {
            val y = yForValue(gridValue.toFloat())
            drawLine(
                color = gridColor,
                start = Offset(0f, y),
                end = Offset(size.width, y),
                strokeWidth = 1.dp.toPx(),
            )
            gridValue += scale.stepMl
        }

        val centers = days.indices.map { centerForIndex(it.toFloat()) }
        val goalPoints = hydrationGoalStepPoints(
            targetsMl = animatedTargets,
            centersPx = centers,
            widthPx = size.width,
        )
        if (goalPoints.isNotEmpty()) {
            val goalPath = Path().apply {
                val first = goalPoints.first()
                moveTo(first.x, yForValue(first.targetMl))
                goalPoints.drop(1).forEach { point ->
                    lineTo(point.x, yForValue(point.targetMl))
                }
            }
            drawPath(
                path = goalPath,
                color = completedBar,
                style = Stroke(
                    width = 2.dp.toPx(),
                    cap = StrokeCap.Round,
                    join = StrokeJoin.Round,
                ),
            )
        }

        days.forEachIndexed { index, _ ->
            val value = animatedTotals.getOrElse(index) { 0f }.coerceAtLeast(0f)
            if (value <= 0f) return@forEachIndexed
            val center = centerForIndex(index.toFloat())
            val top = yForValue(value)
            val path = Path().apply {
                addRoundRect(
                    RoundRect(
                        left = center - barWidth / 2f,
                        top = top,
                        right = center + barWidth / 2f,
                        bottom = size.height,
                        topLeftCornerRadius = CornerRadius(5.dp.toPx()),
                        topRightCornerRadius = CornerRadius(5.dp.toPx()),
                    ),
                )
            }
            drawPath(
                path = path,
                color = barShadowColor,
                style = Stroke(
                    width = 2.dp.toPx(),
                    join = StrokeJoin.Round,
                ),
            )
            drawPath(path = path, color = barColors[index])
        }
    }
}

@Composable
private fun rememberAnimatedHydrationTotals(
    days: List<HydrationDay>,
    period: HistoryPeriod,
): List<Float> = days.mapIndexed { index, day ->
    val animated = remember(period, day.dateKey) { Animatable(0f) }
    var initialized by remember(period, day.dateKey) { mutableStateOf(false) }
    LaunchedEffect(day.totalMl) {
        val firstAnimation = !initialized
        initialized = true
        if (firstAnimation) {
            delay(if (period == HistoryPeriod.WEEK) index * 28L else index * 10L)
        }
        val decreasing = day.totalMl < animated.value
        animated.animateTo(
            targetValue = day.totalMl.toFloat(),
            animationSpec = tween(
                durationMillis = when {
                    firstAnimation -> 620
                    decreasing -> 260
                    else -> 420
                },
                easing = FastOutSlowInEasing,
            ),
        )
    }
    animated.value
}

@Composable
private fun rememberAnimatedHydrationTargets(
    days: List<HydrationDay>,
    targetsMl: List<Int>,
    period: HistoryPeriod,
): List<Float> = days.mapIndexed { index, day ->
    val animated = remember(period, day.dateKey) { Animatable(0f) }
    var initialized by remember(period, day.dateKey) { mutableStateOf(false) }
    val targetMl = targetsMl.getOrElse(index) { 0 }
    LaunchedEffect(targetMl) {
        val firstAnimation = !initialized
        initialized = true
        animated.animateTo(
            targetValue = targetMl.toFloat(),
            animationSpec = tween(
                durationMillis = if (firstAnimation) 560 else 320,
                easing = FastOutSlowInEasing,
            ),
        )
    }
    animated.value
}

@Composable
private fun HistoryChartGestures(
    dayCount: Int,
    onDaySelected: (Int) -> Unit,
) {
    val haptics = LocalHapticFeedback.current
    val select: (Float, Float) -> Int = { x, width ->
        ((x.coerceIn(0f, width) / width) * (dayCount - 1))
            .roundToInt()
            .coerceIn(0, dayCount - 1)
    }
    Box(
        modifier = Modifier
            .fillMaxSize()
            .pointerInput(dayCount) {
                detectTapGestures { offset ->
                    onDaySelected(select(offset.x, size.width.toFloat()))
                    haptics.performHapticFeedback(HapticFeedbackType.TextHandleMove)
                }
            }
            .pointerInput(dayCount) {
                var lastIndex = -1
                detectHorizontalDragGestures(
                    onDragStart = { offset ->
                        lastIndex = select(offset.x, size.width.toFloat())
                        onDaySelected(lastIndex)
                        haptics.performHapticFeedback(HapticFeedbackType.TextHandleMove)
                    },
                    onHorizontalDrag = { change, _ ->
                        val index = select(change.position.x, size.width.toFloat())
                        if (index != lastIndex) {
                            lastIndex = index
                            onDaySelected(index)
                            haptics.performHapticFeedback(HapticFeedbackType.TextHandleMove)
                        }
                    },
                )
            },
    )
}

@Composable
private fun HistoryAxis(
    scale: HydrationChartScale,
    displayedMaximumMl: Float,
    modifier: Modifier = Modifier,
) {
    val locale = LocalLocale.current.platformLocale
    val volumePattern = stringResource(R.string.volume_liters)
    val labelStep = when {
        scale.maximumMl <= 1500 -> 500
        scale.maximumMl <= 4000 -> 1000
        scale.maximumMl <= 8000 -> 2000
        else -> scale.stepMl.coerceAtLeast(5000)
    }
    val values = remember(scale, labelStep) {
        buildList {
            var value = 0
            while (value <= scale.maximumMl) {
                add(value)
                value += labelStep
            }
        }
    }
    val labels = remember(values, locale, volumePattern) {
        values.associateWith { value ->
            if (value == 0) {
                "0"
            } else {
                formatVolumeText(value, locale, volumePattern)
            }
        }
    }
    val textMeasurer = rememberTextMeasurer()
    val textStyle = MaterialTheme.typography.labelSmall.copy(
        color = MaterialTheme.colorScheme.onSurfaceVariant.copy(alpha = 0.76f),
    )

    Canvas(modifier = modifier) {
        labels.forEach { (value, label) ->
            if (value.toFloat() > displayedMaximumMl) return@forEach
            val measured = textMeasurer.measure(label, style = textStyle)
            val lineY = hydrationValueY(
                valueMl = value.toFloat(),
                maximumMl = displayedMaximumMl,
                heightPx = size.height,
            )
            val textY = (lineY - measured.size.height / 2f)
                .coerceIn(0f, size.height - measured.size.height)
            drawText(
                textLayoutResult = measured,
                topLeft = Offset(0f, textY),
            )
        }
    }
}

@Composable
private fun HistoryDateLabels(
    days: List<HydrationDay>,
    period: HistoryPeriod,
    locale: Locale,
    selectedIndex: Int,
    modifier: Modifier = Modifier,
) {
    Row(
        modifier = modifier,
        horizontalArrangement = Arrangement.SpaceBetween,
    ) {
        if (period == HistoryPeriod.WEEK) {
            days.forEachIndexed { index, day ->
                val isSelected = index == selectedIndex
                Text(
                    text = DayOfWeek.from(day.date)
                        .getDisplayName(TextStyle.NARROW, locale),
                    color = if (isSelected) {
                        MaterialTheme.colorScheme.onSurface
                    } else {
                        MaterialTheme.colorScheme.onSurfaceVariant
                    },
                    style = MaterialTheme.typography.labelSmall,
                    fontWeight = if (isSelected) FontWeight.Bold else FontWeight.Normal,
                    textAlign = TextAlign.Center,
                    modifier = Modifier.width(24.dp),
                )
            }
        } else {
            val formatter = remember(locale) {
                DateTimeFormatter.ofPattern("d MMM", locale)
            }
            listOf(0, 10, 20, days.lastIndex)
                .distinct()
                .mapNotNull(days::getOrNull)
                .forEach { day ->
                    Text(
                        text = day.date.format(formatter),
                        color = MaterialTheme.colorScheme.onSurfaceVariant,
                        style = MaterialTheme.typography.labelSmall,
                        maxLines = 1,
                    )
                }
        }
    }
}

@Composable
private fun GoalLegend() {
    val goalColor = MaterialTheme.colorScheme.secondary
    Row(
        verticalAlignment = Alignment.CenterVertically,
    ) {
        Canvas(modifier = Modifier.size(width = 22.dp, height = 8.dp)) {
            drawLine(
                color = goalColor,
                start = Offset(0f, size.height / 2f),
                end = Offset(size.width, size.height / 2f),
                strokeWidth = 2.dp.toPx(),
                cap = StrokeCap.Round,
            )
        }
        Spacer(Modifier.width(8.dp))
        Text(
            text = stringResource(R.string.daily_goals),
            color = MaterialTheme.colorScheme.onSurfaceVariant,
            style = MaterialTheme.typography.bodySmall,
        )
    }
}

@Composable
private fun formatVolume(milliliters: Int): String {
    val locale = LocalLocale.current.platformLocale
    return formatVolumeText(
        milliliters = milliliters,
        locale = locale,
        pattern = stringResource(R.string.volume_liters),
    )
}

private fun formatVolumeText(
    milliliters: Int,
    locale: Locale,
    pattern: String,
): String {
    val value = milliliters.toDouble() / 1000.0
    val formatter = NumberFormat.getNumberInstance(locale).apply {
        minimumFractionDigits = 0
        maximumFractionDigits = 2
    }
    return pattern.format(formatter.format(value))
}

internal fun hydrationChartScale(
    days: List<HydrationDay>,
    targetsMl: List<Int> = days.map { it.targetMl },
): HydrationChartScale {
    val observedMaximum = maxOf(
        days.maxOfOrNull { it.totalMl } ?: 0,
        targetsMl.maxOrNull() ?: 0,
        500,
    )
    val paddedMaximum = observedMaximum * 1.08
    val rawStep = paddedMaximum / 5.0
    val magnitude = 10.0.pow(floor(log10(rawStep)))
    val fraction = rawStep / magnitude
    val niceFraction = when {
        fraction <= 1.0 -> 1.0
        fraction <= 2.5 -> 2.5
        fraction <= 5.0 -> 5.0
        else -> 10.0
    }
    val step = (niceFraction * magnitude).roundToInt().coerceAtLeast(100)
    val maximum = (ceil(paddedMaximum / step) * step).roundToInt()
    return HydrationChartScale(
        maximumMl = maximum.coerceAtLeast(step * 2),
        stepMl = step,
    )
}

internal fun hydrationHistoricalTargets(days: List<HydrationDay>): List<Int> {
    if (days.isEmpty()) return emptyList()
    val firstKnownTarget = days.firstOrNull { !it.isPlaceholder }?.targetMl
        ?: days.last().targetMl
    var activeTarget = firstKnownTarget
    return days.map { day ->
        if (!day.isPlaceholder) {
            activeTarget = day.targetMl
        }
        activeTarget
    }
}

internal fun hydrationValueY(
    valueMl: Float,
    maximumMl: Float,
    heightPx: Float,
): Float {
    val maximum = maximumMl.coerceAtLeast(1f)
    return heightPx * (1f - (valueMl / maximum).coerceIn(0f, 1f))
}

internal fun hydrationGoalStepPoints(
    targetsMl: List<Float>,
    centersPx: List<Float>,
    widthPx: Float,
): List<GoalStepPoint> {
    require(targetsMl.size == centersPx.size)
    if (targetsMl.isEmpty()) return emptyList()

    return buildList {
        add(GoalStepPoint(x = 0f, targetMl = targetsMl.first()))
        for (index in 0 until targetsMl.lastIndex) {
            val boundary = (centersPx[index] + centersPx[index + 1]) / 2f
            add(GoalStepPoint(x = boundary, targetMl = targetsMl[index]))
            if (targetsMl[index + 1] != targetsMl[index]) {
                add(GoalStepPoint(x = boundary, targetMl = targetsMl[index + 1]))
            }
        }
        add(GoalStepPoint(x = widthPx, targetMl = targetsMl.last()))
    }
}

internal fun hydrationPeriodSummary(days: List<HydrationDay>): HydrationPeriodSummary {
    val tracked = days.filter { it.totalMl > 0 }
    return HydrationPeriodSummary(
        averageMl = if (tracked.isEmpty()) {
            0
        } else {
            tracked.map { it.totalMl }.average().roundToInt()
        },
        goalsReached = tracked.count { it.targetMl > 0 && it.totalMl >= it.targetMl },
        trackedDays = tracked.size,
    )
}
