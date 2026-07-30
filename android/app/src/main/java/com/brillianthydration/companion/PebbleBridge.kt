// SPDX-License-Identifier: MPL-2.0

package com.brillianthydration.companion

import android.content.Context
import io.rebble.pebblekit2.client.DefaultPebbleSender
import io.rebble.pebblekit2.common.model.TransmissionResult
import io.rebble.pebblekit2.common.model.WatchIdentifier
import kotlinx.coroutines.delay

object PebbleBridge {
    suspend fun requestWatchSync(context: Context) {
        val sender = DefaultPebbleSender(context.applicationContext)
        try {
            requireSuccess(sender.startAppOnTheWatch(PebbleProtocol.APP_UUID))
            delay(700)
            requireSuccess(
                sender.sendDataToPebble(
                    PebbleProtocol.APP_UUID,
                    PebbleProtocol.requestSyncMessage(),
                ),
            )
        } finally {
            sender.close()
        }
    }

    suspend fun restoreBackup(
        context: Context,
        watch: WatchIdentifier? = null,
        startWatchApp: Boolean = false,
    ) {
        val sender = DefaultPebbleSender(context.applicationContext)
        val watches = watch?.let(::listOf)
        try {
            if (startWatchApp) {
                requireSuccess(sender.startAppOnTheWatch(PebbleProtocol.APP_UUID, watches))
                delay(700)
            }
            HydrationStore.get(context).recentDays().forEach { day ->
                requireSuccess(
                    sender.sendDataToPebble(
                        PebbleProtocol.APP_UUID,
                        PebbleProtocol.restoreDayMessage(day),
                        watches,
                    ),
                )
            }
            requireSuccess(
                sender.sendDataToPebble(
                    PebbleProtocol.APP_UUID,
                    PebbleProtocol.restoreCompleteMessage(),
                    watches,
                ),
            )
        } finally {
            sender.close()
        }
    }

    private fun requireSuccess(
        results: Map<WatchIdentifier, TransmissionResult>?,
    ) {
        check(!results.isNullOrEmpty() && results.values.all { it is TransmissionResult.Success }) {
            "Pebble transmission failed"
        }
    }
}
