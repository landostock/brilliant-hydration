# Sync and Health Connect

## User promise

Brilliant Hydration saves locally first. Tracking on the watch never depends on a phone, network,
account, or health service. When a compatible phone runtime is reachable, the most recent 31 daily
totals are copied for recovery.

A normal app update preserves Pebble persistent storage. Removing the watch app clears that storage.
Recovery after removal is possible only after the watch has completed at least one phone sync.

## Recovery layers

1. The Pebble stores today's state and a 31-day ring history in persistent watch storage.
2. PebbleKit JS mirrors the same days in its private `localStorage`. This works with the standard
   Pebble phone runtime and does not require the native companion.
3. The optional Android companion stores the snapshots in a private SQLite database included in
   Android backup when the user's system settings allow it.
4. If explicitly enabled, Health Connect receives one cumulative hydration record per day. Records
   created by Brilliant Hydration can seed an empty Android database after reinstallation.

No layer is treated as a blind overwrite source.

The current official Pebble Android app can route the same watch AppMessage to PebbleKit JS and
PebbleKitAndroid2. The native receiver acknowledges unrelated settings messages without interpreting
them, so the two companions do not interfere. On older phone clients that route only to JavaScript,
the JavaScript recovery layer still works and Health Connect remains unavailable.

## Fresh-install flow

1. A watch install with no hydration state sends a restore request instead of immediately publishing
   its empty current day.
2. PebbleKit JS and the Android companion may both answer. Repeated days are intentionally harmless.
3. Settings received during this window are applied without pretending that a drink was changed, so
   a target update cannot block restoration of today's water total.
4. The watch accepts only a strictly newer snapshot for each calendar day. A real button input made
   during restoration is timestamped normally and therefore remains protected.
5. After a short settle window, the watch publishes the merged 31-day state back to every reachable
   phone layer.
6. If no backup exists, the watch continues normally and publishes its new empty state.

This ordering prevents the common failure where a newly installed watch erases the phone copy before
the phone has a chance to restore it.

## Conflict rule

Each day carries:

- local calendar date
- total water in milliliters
- target active for that day
- last-change timestamp
- monotonic revision within the current watch installation

The last-change timestamp is compared first. The revision breaks ties and handles legacy snapshots
without a timestamp. This order matters because a Pebble app reinstallation restarts its local
revision counter. It ensures that a new post-install drink cannot be overwritten by an older backup
with a numerically larger pre-install revision.

Exact replays do nothing. Failed watch transmissions remain retryable, and the Android UI reports
success only after PebbleKit confirms delivery. Phone-to-watch recovery retries in order; Android
repeats the complete idempotent batch after a partial failure.

## Health Connect behavior

Health Connect is opt-in and requests only:

- `READ_HYDRATION`
- `WRITE_HYDRATION`

Brilliant Hydration writes a deterministic record named
`brilliant-hydration-day-YYYYMMDD`. Updating a day advances the Health Connect client-record version,
so retries update rather than duplicate the daily total. Correcting a total to zero removes that
record if one was previously synchronized.

Recovery reads only records whose data origin is the Brilliant Hydration Android package. Hydration
entered by another app is never imported into the Pebble total, avoiding hidden additions and
feedback loops. Other health categories are never requested.

Turning synchronization off stops future writes but does not silently delete existing Health Connect
records. The companion links directly to Health Connect's data management so the user can inspect or
delete them.

## Failure matrix

| Situation | Result |
| --- | --- |
| Phone unavailable | Watch saves immediately and retries on a later app session |
| Same message delivered twice | Second copy is ignored |
| Old phone copy arrives late | Newer watch day remains unchanged |
| Watch app reinstalled | Fresh install asks for restore before publishing empty history |
| User logs water before restore finishes | New timestamp protects the new input |
| PebbleKit JS and Android both restore | Their days merge idempotently |
| Health Connect unavailable or denied | Watch and local backup continue without it |
| Android app reinstalled | Android backup or the app's own Health Connect records can repopulate it |

## Manual release checks

- Update the Pebble app in place and verify totals and settings remain.
- Create a phone backup, remove only the watch app, reinstall it, and verify automatic recovery.
- During a fresh restore, add water immediately and verify the new total is not replaced.
- Repeat the same restore twice and verify totals do not double.
- Disconnect the watch and verify Android actions are disabled or report a confirmed failure.
- Enable Health Connect, change a total repeatedly, and verify there is one Brilliant Hydration
  record for the day with the final amount.
- Revoke Health Connect access and verify watch backup still works.
