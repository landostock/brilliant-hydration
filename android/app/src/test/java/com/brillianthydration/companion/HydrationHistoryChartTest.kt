// SPDX-License-Identifier: MPL-2.0

package com.brillianthydration.companion

import org.junit.Assert.assertEquals
import org.junit.Assert.assertFalse
import org.junit.Assert.assertTrue
import org.junit.Test
import java.time.LocalDate

class HydrationHistoryChartTest {
    @Test
    fun recentDaysUsesExistingSnapshotsAndFillsCalendarGaps() {
        val through = LocalDate.of(2026, 7, 25)
        val existing = day(through.minusDays(2), totalMl = 1750, targetMl = 2500)
        val today = day(through, totalMl = 900, targetMl = 2500)
        val snapshot = HydrationSnapshot(days = listOf(existing, today))

        val recent = snapshot.recentDays(count = 7, through = through)

        assertEquals(7, recent.size)
        assertEquals(through.minusDays(6), recent.first().date)
        assertEquals(through, recent.last().date)
        assertEquals(1750, recent[4].totalMl)
        assertEquals(0, recent[5].totalMl)
        assertEquals(2500, recent[5].targetMl)
        assertTrue(recent[5].isPlaceholder)
        assertFalse(recent[4].isPlaceholder)
    }

    @Test
    fun scaleIncludesGoalAndLeavesHeadroom() {
        val days = listOf(
            day(LocalDate.of(2026, 7, 24), totalMl = 1800, targetMl = 2000),
            day(LocalDate.of(2026, 7, 25), totalMl = 2300, targetMl = 2000),
        )

        val scale = hydrationChartScale(days)

        assertTrue(scale.maximumMl > 2300)
        assertEquals(0, scale.maximumMl % scale.stepMl)
        assertTrue(scale.maximumMl / scale.stepMl in 2..7)
    }

    @Test
    fun scaleHandlesEmptyAndOutlierPeriods() {
        val emptyScale = hydrationChartScale(emptyList())
        val outlierScale = hydrationChartScale(
            listOf(day(LocalDate.of(2026, 7, 25), totalMl = 18_400, targetMl = 2000)),
        )

        assertTrue(emptyScale.maximumMl >= 500)
        assertTrue(outlierScale.maximumMl > 18_400)
        assertEquals(0, outlierScale.maximumMl % outlierScale.stepMl)
    }

    @Test
    fun plotElementsShareTheSameValueToPixelMapping() {
        val height = 400f
        val maximum = 2000f

        assertEquals(0f, hydrationValueY(2000f, maximum, height), 0.001f)
        assertEquals(200f, hydrationValueY(1000f, maximum, height), 0.001f)
        assertEquals(270f, hydrationValueY(650f, maximum, height), 0.001f)
        assertEquals(400f, hydrationValueY(0f, maximum, height), 0.001f)
    }

    @Test
    fun dailyGoalsFormAnExactConnectedStepLine() {
        val points = hydrationGoalStepPoints(
            targetsMl = listOf(1000f, 1000f, 1500f),
            centersPx = listOf(10f, 30f, 50f),
            widthPx = 60f,
        )

        assertEquals(
            listOf(
                GoalStepPoint(0f, 1000f),
                GoalStepPoint(20f, 1000f),
                GoalStepPoint(40f, 1000f),
                GoalStepPoint(40f, 1500f),
                GoalStepPoint(60f, 1500f),
            ),
            points,
        )
    }

    @Test
    fun missingCalendarDaysNeverInventHistoricalGoals() {
        val through = LocalDate.of(2026, 7, 25)
        val snapshot = HydrationSnapshot(
            days = listOf(
                day(through.minusDays(4), totalMl = 500, targetMl = 1500),
                day(through.minusDays(2), totalMl = 0, targetMl = 2000),
                day(through, totalMl = 250, targetMl = 2500),
            ),
        )
        val recent = snapshot.recentDays(count = 7, through = through)

        assertEquals(
            listOf(1500, 1500, 1500, 1500, 2000, 2000, 2500),
            hydrationHistoricalTargets(recent),
        )
    }

    @Test
    fun summaryIgnoresZeroDaysAndUsesTrackedDaysAsDenominator() {
        val days = listOf(
            day(LocalDate.of(2026, 7, 22), totalMl = 0, targetMl = 1000),
            day(LocalDate.of(2026, 7, 23), totalMl = 500, targetMl = 1000),
            day(LocalDate.of(2026, 7, 24), totalMl = 1000, targetMl = 1000),
            day(LocalDate.of(2026, 7, 25), totalMl = 1500, targetMl = 1000),
        )

        val summary = hydrationPeriodSummary(days)

        assertEquals(1000, summary.averageMl)
        assertEquals(2, summary.goalsReached)
        assertEquals(3, summary.trackedDays)
    }

    @Test
    fun emptyPeriodHasZeroAverageAndZeroDenominator() {
        val summary = hydrationPeriodSummary(
            listOf(day(LocalDate.of(2026, 7, 25), totalMl = 0, targetMl = 2000)),
        )

        assertEquals(0, summary.averageMl)
        assertEquals(0, summary.goalsReached)
        assertEquals(0, summary.trackedDays)
    }

    private fun day(
        date: LocalDate,
        totalMl: Int,
        targetMl: Int,
    ) = HydrationDay(
        dateKey = HydrationDay.dateKey(date),
        totalMl = totalMl,
        targetMl = targetMl,
        watchRevision = 1,
        updatedAt = 1,
    )
}
