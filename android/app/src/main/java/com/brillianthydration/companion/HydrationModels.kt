// SPDX-License-Identifier: MPL-2.0

package com.brillianthydration.companion

import java.time.LocalDate
import java.time.format.DateTimeFormatter

data class HydrationDay(
    val dateKey: Int,
    val totalMl: Int,
    val targetMl: Int,
    val watchRevision: Int,
    val updatedAt: Long,
    val healthVersion: Long = 0,
    val healthSyncedVersion: Long = 0,
    val isPlaceholder: Boolean = false,
) {
    val date: LocalDate
        get() = LocalDate.parse(dateKey.toString(), DATE_FORMAT)

    val goalFraction: Float
        get() = if (targetMl <= 0) 0f else totalMl.toFloat() / targetMl.toFloat()

    companion object {
        private val DATE_FORMAT = DateTimeFormatter.BASIC_ISO_DATE

        fun dateKey(date: LocalDate): Int =
            date.format(DATE_FORMAT).toInt()
    }
}

data class HydrationSnapshot(
    val days: List<HydrationDay> = emptyList(),
    val lastWatchSyncAt: Long = 0,
    val lastHealthSyncAt: Long = 0,
) {
    val today: HydrationDay?
        get() {
            val todayKey = HydrationDay.dateKey(LocalDate.now())
            return days.firstOrNull { it.dateKey == todayKey }
        }

    val recentWeek: List<HydrationDay>
        get() = recentDays(7)

    fun recentDays(
        count: Int,
        through: LocalDate = LocalDate.now(),
    ): List<HydrationDay> {
        require(count in 1..31)
        val byDate = days.associateBy { it.date }
        val fallbackTarget = byDate[through]?.targetMl ?: today?.targetMl ?: 2000
        return (count - 1 downTo 0).map { offset ->
            val date = through.minusDays(offset.toLong())
            byDate[date] ?: HydrationDay(
                dateKey = HydrationDay.dateKey(date),
                totalMl = 0,
                targetMl = fallbackTarget,
                watchRevision = 1,
                updatedAt = 0,
                isPlaceholder = true,
            )
        }
    }
}

enum class SnapshotMergeResult {
    INSERTED,
    UPDATED,
    UNCHANGED,
    STALE,
}

object SnapshotMergePolicy {
    fun compare(existing: HydrationDay?, incoming: HydrationDay): SnapshotMergeResult {
        if (existing == null) {
            return SnapshotMergeResult.INSERTED
        }
        if (incoming.updatedAt > existing.updatedAt) {
            return SnapshotMergeResult.UPDATED
        }
        if (incoming.updatedAt < existing.updatedAt) {
            return SnapshotMergeResult.STALE
        }
        if (incoming.watchRevision > existing.watchRevision) {
            return SnapshotMergeResult.UPDATED
        }
        if (incoming.watchRevision < existing.watchRevision) {
            return SnapshotMergeResult.STALE
        }
        if (incoming == existing.copy(
                healthVersion = incoming.healthVersion,
                healthSyncedVersion = incoming.healthSyncedVersion,
            )
        ) {
            return SnapshotMergeResult.UNCHANGED
        }
        return SnapshotMergeResult.STALE
    }
}
