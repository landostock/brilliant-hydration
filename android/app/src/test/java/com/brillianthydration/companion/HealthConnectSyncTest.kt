// SPDX-License-Identifier: MPL-2.0

package com.brillianthydration.companion

import org.junit.Assert.assertEquals
import org.junit.Assert.assertFalse
import org.junit.Assert.assertTrue
import org.junit.Test

class HealthConnectSyncTest {
    private val day = HydrationDay(
        dateKey = 20260729,
        totalMl = 650,
        targetMl = 2000,
        watchRevision = 4,
        updatedAt = 1_785_283_200,
        healthVersion = 3,
        healthSyncedVersion = 3,
    )

    @Test
    fun remoteMismatchRepairsDayAlreadyMarkedSynced() {
        assertTrue(needsHealthConnectSync(day, remoteTotalMl = 500))
    }

    @Test
    fun missingRemoteRecordRepairsDayAlreadyMarkedSynced() {
        assertTrue(needsHealthConnectSync(day, remoteTotalMl = null))
    }

    @Test
    fun matchingRemoteRecordDoesNotWriteAgain() {
        assertFalse(needsHealthConnectSync(day, remoteTotalMl = 650))
    }

    @Test
    fun localPendingVersionWritesEvenWhenVolumeMatches() {
        assertTrue(
            needsHealthConnectSync(
                day.copy(healthVersion = 4),
                remoteTotalMl = 650,
            ),
        )
    }

    @Test
    fun remoteVersionAlwaysWinsAfterLocalVersionReset() {
        val remoteVersion = 2_000_000_000_000_000L

        assertEquals(
            remoteVersion + 1L,
            nextHealthConnectClientRecordVersion(
                day = day.copy(healthVersion = 1),
                remoteVersion = remoteVersion,
            ),
        )
    }

    @Test
    fun timestampVersionSurvivesFreshInstallWithoutReadPermission() {
        val version = nextHealthConnectClientRecordVersion(
            day = day.copy(healthVersion = 1),
            remoteVersion = null,
        )

        assertTrue(version > 1_000_000_000_000L)
    }
}
