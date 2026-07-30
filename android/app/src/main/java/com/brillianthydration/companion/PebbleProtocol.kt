// SPDX-License-Identifier: MPL-2.0

package com.brillianthydration.companion

import io.rebble.pebblekit2.common.model.PebbleDictionary
import io.rebble.pebblekit2.common.model.PebbleDictionaryItem
import java.util.UUID

object PebbleProtocol {
    val APP_UUID: UUID = UUID.fromString("47672faa-3650-4aa4-b622-e1bdbd5d8ea7")

    const val PROTOCOL_VERSION = 1

    const val COMMAND_WATCH_HELLO = 1
    const val COMMAND_WATCH_DAY = 2
    const val COMMAND_WATCH_COMPLETE = 3
    const val COMMAND_PHONE_RESTORE_DAY = 10
    const val COMMAND_PHONE_RESTORE_COMPLETE = 11
    const val COMMAND_PHONE_REQUEST_SYNC = 12

    val KEY_COMMAND: UInt = 19u
    val KEY_PROTOCOL: UInt = 20u
    val KEY_DATE_KEY: UInt = 21u
    val KEY_TOTAL_ML: UInt = 22u
    val KEY_TARGET_ML: UInt = 23u
    val KEY_REVISION: UInt = 24u
    val KEY_UPDATED_AT: UInt = 25u
    val KEY_RESTORE_NEEDED: UInt = 26u

    fun intValue(data: PebbleDictionary, key: UInt): Int? =
        when (val item = data[key]) {
            is PebbleDictionaryItem.Int32 -> item.value
            is PebbleDictionaryItem.UInt32 -> item.value.toInt()
            is PebbleDictionaryItem.Int16 -> item.value.toInt()
            is PebbleDictionaryItem.UInt16 -> item.value.toInt()
            is PebbleDictionaryItem.Int8 -> item.value.toInt()
            is PebbleDictionaryItem.UInt8 -> item.value.toInt()
            else -> null
        }

    fun parseDay(data: PebbleDictionary): HydrationDay? {
        val dateKey = intValue(data, KEY_DATE_KEY) ?: return null
        val totalMl = intValue(data, KEY_TOTAL_ML) ?: return null
        val targetMl = intValue(data, KEY_TARGET_ML) ?: return null
        val revision = intValue(data, KEY_REVISION) ?: return null
        val updatedAt = intValue(data, KEY_UPDATED_AT) ?: return null
        if (dateKey !in 20000101..29991231 ||
            totalMl !in 0..99999 ||
            targetMl !in 250..10000 ||
            revision <= 0 ||
            updatedAt < 0
        ) {
            return null
        }
        return HydrationDay(
            dateKey = dateKey,
            totalMl = totalMl,
            targetMl = targetMl,
            watchRevision = revision,
            updatedAt = updatedAt.toLong(),
        )
    }

    fun requestSyncMessage(): PebbleDictionary =
        mapOf(
            KEY_COMMAND to PebbleDictionaryItem.Int32(COMMAND_PHONE_REQUEST_SYNC),
            KEY_PROTOCOL to PebbleDictionaryItem.Int32(PROTOCOL_VERSION),
        )

    fun restoreDayMessage(day: HydrationDay): PebbleDictionary =
        mapOf(
            KEY_COMMAND to PebbleDictionaryItem.Int32(COMMAND_PHONE_RESTORE_DAY),
            KEY_PROTOCOL to PebbleDictionaryItem.Int32(PROTOCOL_VERSION),
            KEY_DATE_KEY to PebbleDictionaryItem.Int32(day.dateKey),
            KEY_TOTAL_ML to PebbleDictionaryItem.Int32(day.totalMl),
            KEY_TARGET_ML to PebbleDictionaryItem.Int32(day.targetMl),
            KEY_REVISION to PebbleDictionaryItem.Int32(day.watchRevision),
            KEY_UPDATED_AT to PebbleDictionaryItem.Int32(
                day.updatedAt.coerceIn(0, Int.MAX_VALUE.toLong()).toInt(),
            ),
        )

    fun restoreCompleteMessage(): PebbleDictionary =
        mapOf(
            KEY_COMMAND to PebbleDictionaryItem.Int32(COMMAND_PHONE_RESTORE_COMPLETE),
            KEY_PROTOCOL to PebbleDictionaryItem.Int32(PROTOCOL_VERSION),
        )
}
