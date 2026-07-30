// SPDX-License-Identifier: MPL-2.0

package com.brillianthydration.companion

import android.content.ContentValues
import android.content.Context
import android.database.Cursor
import android.database.sqlite.SQLiteDatabase
import android.database.sqlite.SQLiteOpenHelper
import androidx.core.content.edit
import androidx.core.database.sqlite.transaction
import kotlinx.coroutines.flow.MutableStateFlow
import kotlinx.coroutines.flow.StateFlow
import java.time.Instant
import java.time.LocalDate
import java.time.format.DateTimeFormatter
import kotlin.math.max

class HydrationStore private constructor(context: Context) {
    private val appContext = context.applicationContext
    private val database = HydrationDatabase(appContext)
    private val preferences = appContext.getSharedPreferences(PREFERENCES_NAME, Context.MODE_PRIVATE)

    init {
        sanitizeStoredDays(database.writableDatabase)
    }

    private val mutableSnapshot = MutableStateFlow(loadSnapshot())

    val snapshot: StateFlow<HydrationSnapshot> = mutableSnapshot

    @Synchronized
    fun upsertFromWatch(incoming: HydrationDay): SnapshotMergeResult {
        require(valid(incoming)) { "Invalid hydration snapshot" }

        val writable = database.writableDatabase
        val existing = readDay(writable, incoming.dateKey)
        val result = SnapshotMergePolicy.compare(existing, incoming)
        if (result != SnapshotMergeResult.INSERTED &&
            result != SnapshotMergeResult.UPDATED
        ) {
            return result
        }

        val contentChanged = existing == null ||
            existing.totalMl != incoming.totalMl ||
            existing.targetMl != incoming.targetMl ||
            existing.updatedAt != incoming.updatedAt
        val healthVersion = when {
            existing == null -> 1L
            contentChanged -> existing.healthVersion + 1L
            else -> existing.healthVersion
        }

        writeDay(
            writable,
            incoming.copy(
                healthVersion = healthVersion,
                healthSyncedVersion = existing?.healthSyncedVersion ?: 0,
            ),
        )
        sanitizeStoredDays(writable)
        setLastWatchSync(Instant.now().epochSecond)
        refresh()
        return result
    }

    @Synchronized
    fun upsertFromHealthConnect(day: HydrationDay) {
        require(valid(day)) { "Invalid Health Connect snapshot" }

        val writable = database.writableDatabase
        val existing = readDay(writable, day.dateKey)
        if (existing != null) {
            return
        }
        writeDay(
            writable,
            day.copy(
                watchRevision = maxOf(1, day.watchRevision),
                healthVersion = maxOf(1, day.healthVersion),
                healthSyncedVersion = maxOf(1, day.healthVersion),
            ),
        )
        sanitizeStoredDays(writable)
        refresh()
    }

    @Synchronized
    fun recentDays(limit: Int = 31): List<HydrationDay> =
        readDays(database.readableDatabase, limit)

    @Synchronized
    fun previewCsvImport(
        rows: List<HydrationCsvRow>,
        mode: HydrationImportMode,
    ): HydrationImportResult {
        val readable = database.readableDatabase
        val importable = rows.count { row ->
            shouldImportHydrationRow(
                existing = readDay(readable, row.dateKey),
                incomingTotalMl = row.totalMl,
                incomingTargetMl = row.targetMl,
                mode = mode,
            )
        }
        return HydrationImportResult(
            imported = importable,
            unchanged = rows.size - importable,
        )
    }

    @Synchronized
    fun importCsvRows(
        rows: List<HydrationCsvRow>,
        mode: HydrationImportMode,
    ): HydrationImportResult {
        require(rows.isNotEmpty() && rows.size <= 31)
        require(rows.map { it.dateKey }.distinct().size == rows.size)
        require(
            rows.all {
                it.totalMl in
                    HydrationCsvImporter.MIN_AMOUNT_ML..HydrationCsvImporter.MAX_AMOUNT_ML
            },
        )
        require(
            rows.all {
                it.targetMl in
                    HydrationCsvImporter.MIN_TARGET_ML..HydrationCsvImporter.MAX_TARGET_ML
            },
        )
        val today = LocalDate.now()
        val earliestDate = today.minusDays(30)
        require(
            rows.all { row ->
                val date = runCatching {
                    LocalDate.parse(
                        row.dateKey.toString(),
                        DateTimeFormatter.BASIC_ISO_DATE,
                    )
                }.getOrNull()
                date != null && date >= earliestDate && date <= today
            },
        )

        val writable = database.writableDatabase
        val now = Instant.now().epochSecond
        var imported = 0
        var unchanged = 0

        writable.transaction {
            rows.sortedBy { it.dateKey }.forEach { row ->
                val existing = readDay(this, row.dateKey)
                if (
                    !shouldImportHydrationRow(
                        existing = existing,
                        incomingTotalMl = row.totalMl,
                        incomingTargetMl = row.targetMl,
                        mode = mode,
                    )
                ) {
                    unchanged++
                    return@forEach
                }

                val contentVersion = (existing?.healthVersion ?: 0L) + 1L
                writeDay(
                    this,
                    HydrationDay(
                        dateKey = row.dateKey,
                        totalMl = row.totalMl,
                        targetMl = row.targetMl,
                        watchRevision = (existing?.watchRevision ?: 0) + 1,
                        updatedAt = max(now, (existing?.updatedAt ?: 0L) + 1L),
                        healthVersion = contentVersion,
                        healthSyncedVersion = existing?.healthSyncedVersion ?: 0L,
                    ),
                )
                imported++
            }
            sanitizeStoredDays(this)
        }
        refresh()
        return HydrationImportResult(imported = imported, unchanged = unchanged)
    }

    @Synchronized
    fun pendingHealthConnectDays(): List<HydrationDay> =
        readDays(database.readableDatabase, 31)
            .filter { it.healthVersion > it.healthSyncedVersion }

    @Synchronized
    fun markHealthConnectSynced(dateKey: Int, healthVersion: Long) {
        val writable = database.writableDatabase
        val existing = readDay(writable, dateKey) ?: return
        val syncedVersion = minOf(healthVersion, existing.healthVersion)
        if (syncedVersion <= existing.healthSyncedVersion) {
            return
        }
        val values = ContentValues().apply {
            put(COLUMN_HEALTH_SYNCED_VERSION, syncedVersion)
        }
        writable.update(
            TABLE_DAYS,
            values,
            "$COLUMN_DATE_KEY = ?",
            arrayOf(dateKey.toString()),
        )
        refresh()
    }

    @Synchronized
    fun setLastHealthSync(epochSeconds: Long) {
        preferences.edit { putLong(KEY_LAST_HEALTH_SYNC, epochSeconds) }
        refresh()
    }

    fun setHealthConnectEnabled(enabled: Boolean) {
        preferences.edit { putBoolean(KEY_HEALTH_CONNECT_ENABLED, enabled) }
    }

    fun isHealthConnectEnabled(): Boolean =
        preferences.getBoolean(KEY_HEALTH_CONNECT_ENABLED, false)

    private fun setLastWatchSync(epochSeconds: Long) {
        preferences.edit { putLong(KEY_LAST_WATCH_SYNC, epochSeconds) }
    }

    private fun loadSnapshot(): HydrationSnapshot =
        HydrationSnapshot(
            days = readDays(database.readableDatabase, 31),
            lastWatchSyncAt = preferences.getLong(KEY_LAST_WATCH_SYNC, 0),
            lastHealthSyncAt = preferences.getLong(KEY_LAST_HEALTH_SYNC, 0),
        )

    private fun refresh() {
        mutableSnapshot.value = loadSnapshot()
    }

    private fun readDays(db: SQLiteDatabase, limit: Int): List<HydrationDay> {
        val result = mutableListOf<HydrationDay>()
        db.query(
            TABLE_DAYS,
            ALL_COLUMNS,
            null,
            null,
            null,
            null,
            "$COLUMN_DATE_KEY DESC",
            limit.coerceIn(1, 31).toString(),
        ).use { cursor ->
            while (cursor.moveToNext()) {
                result += cursor.toDay()
            }
        }
        return result.sortedBy { it.dateKey }
    }

    private fun readDay(db: SQLiteDatabase, dateKey: Int): HydrationDay? {
        db.query(
            TABLE_DAYS,
            ALL_COLUMNS,
            "$COLUMN_DATE_KEY = ?",
            arrayOf(dateKey.toString()),
            null,
            null,
            null,
            "1",
        ).use { cursor ->
            return if (cursor.moveToFirst()) cursor.toDay() else null
        }
    }

    private fun writeDay(db: SQLiteDatabase, day: HydrationDay) {
        val values = ContentValues().apply {
            put(COLUMN_DATE_KEY, day.dateKey)
            put(COLUMN_TOTAL_ML, day.totalMl)
            put(COLUMN_TARGET_ML, day.targetMl)
            put(COLUMN_WATCH_REVISION, day.watchRevision)
            put(COLUMN_UPDATED_AT, day.updatedAt)
            put(COLUMN_HEALTH_VERSION, day.healthVersion)
            put(COLUMN_HEALTH_SYNCED_VERSION, day.healthSyncedVersion)
        }
        db.insertWithOnConflict(
            TABLE_DAYS,
            null,
            values,
            SQLiteDatabase.CONFLICT_REPLACE,
        )
    }

    private fun Cursor.toDay(): HydrationDay =
        HydrationDay(
            dateKey = getInt(getColumnIndexOrThrow(COLUMN_DATE_KEY)),
            totalMl = getInt(getColumnIndexOrThrow(COLUMN_TOTAL_ML)),
            targetMl = getInt(getColumnIndexOrThrow(COLUMN_TARGET_ML)),
            watchRevision = getInt(getColumnIndexOrThrow(COLUMN_WATCH_REVISION)),
            updatedAt = getLong(getColumnIndexOrThrow(COLUMN_UPDATED_AT)),
            healthVersion = getLong(getColumnIndexOrThrow(COLUMN_HEALTH_VERSION)),
            healthSyncedVersion = getLong(getColumnIndexOrThrow(COLUMN_HEALTH_SYNCED_VERSION)),
        )

    private fun valid(day: HydrationDay): Boolean =
        dateKeyInRecoveryWindow(day.dateKey) &&
            day.totalMl in 0..99999 &&
            day.targetMl in 250..10000 &&
            day.watchRevision > 0 &&
            day.updatedAt >= 0

    private fun sanitizeStoredDays(db: SQLiteDatabase) {
        val today = LocalDate.now()
        val earliestDateKey = HydrationDay.dateKey(today.minusDays(30))
        val todayDateKey = HydrationDay.dateKey(today)
        db.delete(
            TABLE_DAYS,
            """
            $COLUMN_DATE_KEY < ? OR $COLUMN_DATE_KEY > ? OR
            $COLUMN_TOTAL_ML < 0 OR $COLUMN_TOTAL_ML > 99999 OR
            $COLUMN_WATCH_REVISION <= 0 OR $COLUMN_UPDATED_AT < 0 OR
            $COLUMN_HEALTH_VERSION < 0 OR $COLUMN_HEALTH_SYNCED_VERSION < 0
            """.trimIndent().replace('\n', ' '),
            arrayOf(earliestDateKey.toString(), todayDateKey.toString()),
        )
        db.execSQL(
            """
            UPDATE $TABLE_DAYS
            SET $COLUMN_TARGET_ML =
                MIN(10000, MAX(250, $COLUMN_TARGET_ML))
            WHERE $COLUMN_TARGET_ML < 250 OR $COLUMN_TARGET_ML > 10000
            """.trimIndent(),
        )
    }

    companion object {
        private const val PREFERENCES_NAME = "brilliant_hydration"
        private const val KEY_LAST_WATCH_SYNC = "last_watch_sync"
        private const val KEY_LAST_HEALTH_SYNC = "last_health_sync"
        private const val KEY_HEALTH_CONNECT_ENABLED = "health_connect_enabled"

        private const val TABLE_DAYS = "hydration_days"
        private const val COLUMN_DATE_KEY = "date_key"
        private const val COLUMN_TOTAL_ML = "total_ml"
        private const val COLUMN_TARGET_ML = "target_ml"
        private const val COLUMN_WATCH_REVISION = "watch_revision"
        private const val COLUMN_UPDATED_AT = "updated_at"
        private const val COLUMN_HEALTH_VERSION = "health_version"
        private const val COLUMN_HEALTH_SYNCED_VERSION = "health_synced_version"
        private val ALL_COLUMNS = arrayOf(
            COLUMN_DATE_KEY,
            COLUMN_TOTAL_ML,
            COLUMN_TARGET_ML,
            COLUMN_WATCH_REVISION,
            COLUMN_UPDATED_AT,
            COLUMN_HEALTH_VERSION,
            COLUMN_HEALTH_SYNCED_VERSION,
        )

        @Volatile
        private var instance: HydrationStore? = null

        fun get(context: Context): HydrationStore =
            instance ?: synchronized(this) {
                instance ?: HydrationStore(context).also { instance = it }
            }
    }

    private class HydrationDatabase(context: Context) :
        SQLiteOpenHelper(context, "hydration.db", null, 1) {
        override fun onCreate(db: SQLiteDatabase) {
            db.execSQL(
                """
                CREATE TABLE $TABLE_DAYS (
                    $COLUMN_DATE_KEY INTEGER PRIMARY KEY,
                    $COLUMN_TOTAL_ML INTEGER NOT NULL,
                    $COLUMN_TARGET_ML INTEGER NOT NULL,
                    $COLUMN_WATCH_REVISION INTEGER NOT NULL,
                    $COLUMN_UPDATED_AT INTEGER NOT NULL,
                    $COLUMN_HEALTH_VERSION INTEGER NOT NULL,
                    $COLUMN_HEALTH_SYNCED_VERSION INTEGER NOT NULL
                )
                """.trimIndent(),
            )
        }

        override fun onUpgrade(db: SQLiteDatabase, oldVersion: Int, newVersion: Int) = Unit
    }
}

internal fun dateKeyInRecoveryWindow(
    dateKey: Int,
    today: LocalDate = LocalDate.now(),
): Boolean {
    val date = runCatching {
        LocalDate.parse(
            dateKey.toString(),
            DateTimeFormatter.BASIC_ISO_DATE,
        )
    }.getOrNull() ?: return false
    return date >= today.minusDays(30) && date <= today
}
