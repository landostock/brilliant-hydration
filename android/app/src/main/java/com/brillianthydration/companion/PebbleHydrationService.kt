// SPDX-License-Identifier: MPL-2.0

package com.brillianthydration.companion

import io.rebble.pebblekit2.client.BasePebbleListenerService
import io.rebble.pebblekit2.common.model.PebbleDictionary
import io.rebble.pebblekit2.common.model.ReceiveResult
import io.rebble.pebblekit2.common.model.WatchIdentifier
import kotlinx.coroutines.Job
import kotlinx.coroutines.delay
import kotlinx.coroutines.launch
import java.util.UUID

class PebbleHydrationService : BasePebbleListenerService() {
    private var pendingHealthSync: Job? = null

    override suspend fun onMessageReceived(
        watchappUUID: UUID,
        data: PebbleDictionary,
        watch: WatchIdentifier,
    ): ReceiveResult {
        if (watchappUUID != PebbleProtocol.APP_UUID) {
            return ReceiveResult.Nack
        }

        if (PebbleProtocol.intValue(data, PebbleProtocol.KEY_PROTOCOL) !=
            PebbleProtocol.PROTOCOL_VERSION
        ) {
            // The same AppMessage may also belong to PebbleKit JS settings.
            return ReceiveResult.Ack
        }

        when (PebbleProtocol.intValue(data, PebbleProtocol.KEY_COMMAND)) {
            PebbleProtocol.COMMAND_WATCH_HELLO -> {
                if (PebbleProtocol.intValue(
                        data,
                        PebbleProtocol.KEY_RESTORE_NEEDED,
                    ) == 1
                ) {
                    coroutineScope.launch {
                        repeat(3) { attempt ->
                            val sent = runCatching {
                                PebbleBridge.restoreBackup(
                                    applicationContext,
                                    watch = watch,
                                )
                            }.isSuccess
                            if (sent) return@launch
                            if (attempt < 2) {
                                delay((attempt + 1) * 400L)
                            }
                        }
                    }
                }
            }

            PebbleProtocol.COMMAND_WATCH_DAY -> {
                val day = PebbleProtocol.parseDay(data)
                    ?: return ReceiveResult.Nack
                val mergeResult =
                    HydrationStore.get(applicationContext).upsertFromWatch(day)
                if (
                    mergeResult == SnapshotMergeResult.INSERTED ||
                    mergeResult == SnapshotMergeResult.UPDATED
                ) {
                    scheduleHealthSync()
                }
            }

            PebbleProtocol.COMMAND_WATCH_COMPLETE -> {
                scheduleHealthSync(delayMillis = 0)
            }

            else -> Unit
        }

        return ReceiveResult.Ack
    }

    private fun scheduleHealthSync(delayMillis: Long = HEALTH_SYNC_DEBOUNCE_MS) {
        pendingHealthSync?.cancel()
        pendingHealthSync = coroutineScope.launch {
            if (delayMillis > 0) {
                delay(delayMillis)
            }
            HealthConnectSync.syncPending(applicationContext)
        }
    }

    private companion object {
        const val HEALTH_SYNC_DEBOUNCE_MS = 350L
    }
}
