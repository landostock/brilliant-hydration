// SPDX-License-Identifier: MPL-2.0

package com.brillianthydration.companion

import org.junit.Assert.assertEquals
import org.junit.Test

class SnapshotMergePolicyTest {
    private val existing = HydrationDay(
        dateKey = 20260725,
        totalMl = 1500,
        targetMl = 2000,
        watchRevision = 8,
        updatedAt = 1000,
        healthVersion = 4,
        healthSyncedVersion = 4,
    )

    @Test
    fun newerRevisionWins() {
        val incoming = existing.copy(
            totalMl = 1750,
            watchRevision = 9,
            updatedAt = 1001,
            healthVersion = 0,
            healthSyncedVersion = 0,
        )

        assertEquals(
            SnapshotMergeResult.UPDATED,
            SnapshotMergePolicy.compare(existing, incoming),
        )
    }

    @Test
    fun staleRevisionCannotEraseBackup() {
        val freshInstallSnapshot = existing.copy(
            totalMl = 0,
            watchRevision = 1,
            updatedAt = 0,
            healthVersion = 0,
            healthSyncedVersion = 0,
        )

        assertEquals(
            SnapshotMergeResult.STALE,
            SnapshotMergePolicy.compare(existing, freshInstallSnapshot),
        )
    }

    @Test
    fun exactReplayIsIdempotent() {
        val replay = existing.copy(
            healthVersion = 0,
            healthSyncedVersion = 0,
        )

        assertEquals(
            SnapshotMergeResult.UNCHANGED,
            SnapshotMergePolicy.compare(existing, replay),
        )
    }

    @Test
    fun newerTimestampWinsAfterRevisionReset() {
        val recovered = existing.copy(
            totalMl = 1450,
            watchRevision = 2,
            updatedAt = 1002,
            healthVersion = 0,
            healthSyncedVersion = 0,
        )

        assertEquals(
            SnapshotMergeResult.UPDATED,
            SnapshotMergePolicy.compare(existing, recovered),
        )
    }

    @Test
    fun olderHighRevisionCannotOverwriteNewPostInstallInput() {
        val newPostInstallInput = existing.copy(
            totalMl = 250,
            watchRevision = 2,
            updatedAt = 2000,
        )
        val oldBackup = existing.copy(
            totalMl = 1800,
            watchRevision = 50,
            updatedAt = 1500,
            healthVersion = 0,
            healthSyncedVersion = 0,
        )

        assertEquals(
            SnapshotMergeResult.STALE,
            SnapshotMergePolicy.compare(newPostInstallInput, oldBackup),
        )
    }
}
