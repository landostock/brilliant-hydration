// SPDX-License-Identifier: MPL-2.0

package com.brillianthydration.companion

import org.junit.Assert.assertEquals
import org.junit.Assert.assertFalse
import org.junit.Assert.assertTrue
import org.junit.Test
import java.io.StringReader
import java.time.LocalDate

class HydrationCsvImportTest {
    private val today = LocalDate.of(2026, 7, 25)

    @Test
    fun parsesHeaderAndCommonDelimiters() {
        val comma = HydrationCsvImporter.readAndParse(
            StringReader("date,ml,goal\n2026-07-24,750,1800\n2026-07-25,1250,2000"),
            today,
        )
        val pipe = HydrationCsvImporter.readAndParse(
            StringReader("2026-07-23 | 500 | 1750\n2026-07-25 | 1500 | 2250"),
            today,
        )

        assertEquals(listOf(750, 1250), comma.map { it.totalMl })
        assertEquals(listOf(1800, 2000), comma.map { it.targetMl })
        assertEquals(listOf(500, 1500), pipe.map { it.totalMl })
        assertEquals(listOf(1750, 2250), pipe.map { it.targetMl })
    }

    @Test
    fun rejectsDuplicateDatesAtomically() {
        val error = runCatching {
            HydrationCsvImporter.readAndParse(
                StringReader("2026-07-25;500;2000\n2026-07-25;750;2000"),
                today,
            )
        }.exceptionOrNull() as HydrationCsvException

        assertEquals(HydrationCsvError.DUPLICATE_DATE, error.reason)
        assertEquals(2, error.lineNumber)
    }

    @Test
    fun rejectsDatesOutsideWatchHistory() {
        val error = runCatching {
            HydrationCsvImporter.readAndParse(
                StringReader("2026-06-24,1000,2000"),
                today,
            )
        }.exceptionOrNull() as HydrationCsvException

        assertEquals(HydrationCsvError.OUT_OF_RANGE, error.reason)
        assertEquals(1, error.lineNumber)
    }

    @Test
    fun acceptsGoalBoundaries() {
        val rows = HydrationCsvImporter.readAndParse(
            StringReader("2026-07-24,1,250\n2026-07-25,99999,10000"),
            today,
        )

        assertEquals(listOf(1, 99999), rows.map { it.totalMl })
        assertEquals(listOf(250, 10000), rows.map { it.targetMl })
    }

    @Test
    fun rejectsGoalsOutsideWatchRange() {
        listOf(249, 10001).forEach { invalidGoal ->
            val error = runCatching {
                HydrationCsvImporter.readAndParse(
                    StringReader("2026-07-25,500,$invalidGoal"),
                    today,
                )
            }.exceptionOrNull() as HydrationCsvException

            assertEquals(HydrationCsvError.INVALID_ROW, error.reason)
            assertEquals(1, error.lineNumber)
        }
    }

    @Test
    fun recoveryWindowRejectsExpiredFutureAndMalformedDates() {
        assertTrue(dateKeyInRecoveryWindow(20260625, today))
        assertTrue(dateKeyInRecoveryWindow(20260725, today))
        assertFalse(dateKeyInRecoveryWindow(20260624, today))
        assertFalse(dateKeyInRecoveryWindow(20260726, today))
        assertFalse(dateKeyInRecoveryWindow(20260230, today))
    }

    @Test
    fun fillModeProtectsExistingNonZeroDays() {
        val empty = day(totalMl = 0)
        val existing = day(totalMl = 750)

        assertTrue(
            shouldImportHydrationRow(
                existing = empty,
                incomingTotalMl = 1250,
                incomingTargetMl = 2250,
                mode = HydrationImportMode.FILL_EMPTY,
            ),
        )
        assertFalse(
            shouldImportHydrationRow(
                existing = existing,
                incomingTotalMl = 1250,
                incomingTargetMl = 2250,
                mode = HydrationImportMode.FILL_EMPTY,
            ),
        )
        assertTrue(
            shouldImportHydrationRow(
                existing = existing,
                incomingTotalMl = 1250,
                incomingTargetMl = 2250,
                mode = HydrationImportMode.REPLACE_MATCHING,
            ),
        )
    }

    @Test
    fun replacingCanUpdateHistoricalGoalWithoutChangingAmount() {
        val existing = day(totalMl = 750)

        assertFalse(
            shouldImportHydrationRow(
                existing = existing,
                incomingTotalMl = 750,
                incomingTargetMl = 2250,
                mode = HydrationImportMode.FILL_EMPTY,
            ),
        )
        assertTrue(
            shouldImportHydrationRow(
                existing = existing,
                incomingTotalMl = 750,
                incomingTargetMl = 2250,
                mode = HydrationImportMode.REPLACE_MATCHING,
            ),
        )
    }

    private fun day(totalMl: Int) = HydrationDay(
        dateKey = 20260725,
        totalMl = totalMl,
        targetMl = 2000,
        watchRevision = 1,
        updatedAt = 1,
    )
}
