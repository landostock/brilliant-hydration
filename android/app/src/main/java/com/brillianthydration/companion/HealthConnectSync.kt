// SPDX-License-Identifier: MPL-2.0

package com.brillianthydration.companion

import android.content.Context
import androidx.health.connect.client.HealthConnectClient
import androidx.health.connect.client.PermissionController
import androidx.health.connect.client.deleteRecords
import androidx.health.connect.client.permission.HealthPermission
import androidx.health.connect.client.records.HydrationRecord
import androidx.health.connect.client.records.metadata.DataOrigin
import androidx.health.connect.client.records.metadata.Device
import androidx.health.connect.client.records.metadata.Metadata
import androidx.health.connect.client.request.ReadRecordsRequest
import androidx.health.connect.client.time.TimeRangeFilter
import androidx.health.connect.client.units.Volume
import java.time.Instant
import java.time.LocalDate
import java.time.LocalTime
import java.time.ZoneId
import kotlinx.coroutines.sync.Mutex
import kotlinx.coroutines.sync.withLock
import kotlin.math.roundToInt

data class HealthConnectStatus(
    val available: Boolean,
    val enabled: Boolean,
    val canWrite: Boolean,
    val canRestore: Boolean,
    val needsProviderUpdate: Boolean,
)

data class HealthSyncResult(
    val synced: Int = 0,
    val failed: Int = 0,
    val skipped: Boolean = false,
)

object HealthConnectSync {
    private val syncMutex = Mutex()

    val readPermission: String =
        HealthPermission.getReadPermission(HydrationRecord::class)
    val writePermission: String =
        HealthPermission.getWritePermission(HydrationRecord::class)
    val requestedPermissions: Set<String> =
        setOf(readPermission, writePermission)
    val permissionContract = PermissionController.createRequestPermissionResultContract()

    fun sdkStatus(context: Context): Int =
        HealthConnectClient.getSdkStatus(context)

    suspend fun status(context: Context): HealthConnectStatus {
        val sdkStatus = sdkStatus(context)
        val available = sdkStatus == HealthConnectClient.SDK_AVAILABLE
        val granted = if (available) {
            runCatching {
                HealthConnectClient.getOrCreate(context)
                    .permissionController
                    .getGrantedPermissions()
            }.getOrDefault(emptySet())
        } else {
            emptySet()
        }
        return HealthConnectStatus(
            available = available,
            enabled = HydrationStore.get(context).isHealthConnectEnabled(),
            canWrite = writePermission in granted,
            canRestore = readPermission in granted,
            needsProviderUpdate =
                sdkStatus == HealthConnectClient.SDK_UNAVAILABLE_PROVIDER_UPDATE_REQUIRED,
        )
    }

    suspend fun syncPending(context: Context): HealthSyncResult =
        syncMutex.withLock {
            syncPendingLocked(context)
        }

    private suspend fun syncPendingLocked(context: Context): HealthSyncResult {
        val store = HydrationStore.get(context)
        if (!store.isHealthConnectEnabled() ||
            sdkStatus(context) != HealthConnectClient.SDK_AVAILABLE
        ) {
            return HealthSyncResult(skipped = true)
        }

        val client = HealthConnectClient.getOrCreate(context)
        val granted = client.permissionController.getGrantedPermissions()
        if (writePermission !in granted) {
            return HealthSyncResult(skipped = true)
        }

        val remoteRecords = if (readPermission in granted) {
            runCatching { readOwnRecords(context, client) }.getOrNull()
        } else {
            null
        }
        val remoteByClientId = remoteRecords
            ?.mapNotNull { record ->
                record.metadata.clientRecordId?.let { it to record }
            }
            ?.toMap()
        val daysToSync = if (remoteByClientId != null) {
            store.recentDays(31).filter { day ->
                val remoteTotalMl = remoteByClientId[clientRecordId(day)]
                    ?.volume
                    ?.inMilliliters
                    ?.roundToInt()
                needsHealthConnectSync(day, remoteTotalMl)
            }
        } else {
            store.pendingHealthConnectDays()
        }

        var synced = 0
        var failed = 0
        daysToSync.forEach { day ->
            val result = runCatching {
                writeDay(
                    client = client,
                    day = day,
                    remoteRecord = remoteByClientId?.get(clientRecordId(day)),
                    remoteStateKnown = remoteByClientId != null,
                )
                store.markHealthConnectSynced(day.dateKey, day.healthVersion)
            }
            if (result.isSuccess) {
                synced++
            } else {
                failed++
            }
        }

        if (failed == 0) {
            store.setLastHealthSync(Instant.now().epochSecond)
        }
        return HealthSyncResult(synced = synced, failed = failed)
    }

    suspend fun restoreOwnRecords(context: Context): Int {
        if (sdkStatus(context) != HealthConnectClient.SDK_AVAILABLE) {
            return 0
        }

        val client = HealthConnectClient.getOrCreate(context)
        val granted = client.permissionController.getGrantedPermissions()
        if (readPermission !in granted) {
            return 0
        }

        var restored = 0
        val store = HydrationStore.get(context)
        // Health Connect has no hydration-goal field. Missing days inherit the
        // current local goal; existing Brilliant Hydration goals are never replaced.
        val fallbackTargetMl = store.snapshot.value.today?.targetMl
            ?: store.recentDays(1).firstOrNull()?.targetMl
            ?: 2000
        readOwnRecords(context, client).forEach { record ->
            val clientId = record.metadata.clientRecordId ?: return@forEach
            val dateKey = clientId
                .removePrefix(CLIENT_RECORD_PREFIX)
                .takeIf { it.length == 8 }
                ?.toIntOrNull()
                ?: return@forEach
            val totalMl = record.volume.inMilliliters.roundToInt()
            val day = HydrationDay(
                dateKey = dateKey,
                totalMl = totalMl.coerceIn(0, 99999),
                targetMl = fallbackTargetMl,
                watchRevision = 1,
                updatedAt = record.endTime.epochSecond,
                healthVersion = maxOf(1, record.metadata.clientRecordVersion),
                healthSyncedVersion = maxOf(1, record.metadata.clientRecordVersion),
            )
            store.upsertFromHealthConnect(day)
            restored++
        }
        return restored
    }

    private suspend fun writeDay(
        client: HealthConnectClient,
        day: HydrationDay,
        remoteRecord: HydrationRecord?,
        remoteStateKnown: Boolean,
    ) {
        val clientRecordId = clientRecordId(day)
        if (day.totalMl <= 0) {
            if (remoteRecord != null) {
                client.deleteRecords<HydrationRecord>(
                    recordIdsList = listOf(remoteRecord.metadata.id),
                    clientRecordIdsList = emptyList(),
                )
            } else if (!remoteStateKnown && day.healthSyncedVersion > 0) {
                client.deleteRecords<HydrationRecord>(
                    recordIdsList = emptyList(),
                    clientRecordIdsList = listOf(clientRecordId),
                )
            }
            return
        }

        val end = recordTime(day)
        val zoneOffset = ZoneId.systemDefault().rules.getOffset(end)
        val record = HydrationRecord(
            startTime = end.minusSeconds(1),
            startZoneOffset = zoneOffset,
            endTime = end,
            endZoneOffset = zoneOffset,
            volume = Volume.milliliters(day.totalMl.toDouble()),
            metadata = Metadata.manualEntry(
                clientRecordId = clientRecordId,
                clientRecordVersion = nextHealthConnectClientRecordVersion(
                    day = day,
                    remoteVersion = remoteRecord?.metadata?.clientRecordVersion,
                ),
                device = Device(
                    type = Device.TYPE_WATCH,
                    manufacturer = "Pebble",
                    model = "Pebble",
                ),
            ),
        )
        val response = client.insertRecords(listOf(record))
        check(response.recordIdsList.size == 1) {
            "Health Connect did not confirm the hydration record"
        }
    }

    private suspend fun readOwnRecords(
        context: Context,
        client: HealthConnectClient,
    ): List<HydrationRecord> {
        // This is only the active reconciliation window. Older Health Connect
        // records remain untouched and available according to the user's settings.
        val end = Instant.now().plusSeconds(60)
        val start = LocalDate.now()
            .minusDays(31)
            .atStartOfDay(ZoneId.systemDefault())
            .toInstant()
        return client.readRecords(
            ReadRecordsRequest(
                recordType = HydrationRecord::class,
                timeRangeFilter = TimeRangeFilter.between(start, end),
                dataOriginFilter = setOf(DataOrigin(context.packageName)),
            ),
        ).records
    }

    private fun recordTime(day: HydrationDay): Instant {
        if (day.updatedAt > 0) {
            val updated = Instant.ofEpochSecond(day.updatedAt)
            val updatedDate = updated.atZone(ZoneId.systemDefault()).toLocalDate()
            if (updatedDate == day.date) {
                return updated
            }
        }
        return day.date
            .atTime(LocalTime.NOON)
            .atZone(ZoneId.systemDefault())
            .toInstant()
    }

    private const val CLIENT_RECORD_PREFIX = "brilliant-hydration-day-"

    private fun clientRecordId(day: HydrationDay): String =
        "$CLIENT_RECORD_PREFIX${day.dateKey}"
}

internal fun needsHealthConnectSync(
    day: HydrationDay,
    remoteTotalMl: Int?,
): Boolean =
    day.healthVersion > day.healthSyncedVersion ||
        if (day.totalMl <= 0) {
            remoteTotalMl != null
        } else {
            remoteTotalMl != day.totalMl
        }

internal fun nextHealthConnectClientRecordVersion(
    day: HydrationDay,
    remoteVersion: Long?,
): Long {
    val localVersion = day.healthVersion.coerceAtLeast(1L)
    val maxTimestamp = (Long.MAX_VALUE - VERSION_SEQUENCE_SIZE) /
        VERSION_SEQUENCE_SIZE
    val timestampBase = day.updatedAt
        .coerceIn(0L, maxTimestamp) * VERSION_SEQUENCE_SIZE
    val sequence = ((localVersion - 1L) % VERSION_SEQUENCE_SIZE) + 1L
    val localCandidate = maxOf(localVersion, timestampBase + sequence)

    if (remoteVersion == null) {
        return localCandidate
    }
    check(remoteVersion < Long.MAX_VALUE) {
        "Health Connect client record version is exhausted"
    }
    return maxOf(localCandidate, remoteVersion + 1L)
}

private const val VERSION_SEQUENCE_SIZE = 1_000_000L
