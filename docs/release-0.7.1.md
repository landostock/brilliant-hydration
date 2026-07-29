# Brilliant Hydration 0.7.1

## Reminder update

- Reminders stay open by default instead of disappearing after a few seconds.
- An unanswered reminder remains pending after pressing Back and reappears with its elapsed time
  when Brilliant Hydration is opened again.
- The app launcher shows a localized water-break status while action is still needed.
- Logging any positive drink amount completes the reminder. Subtracting, resetting, and undoing do
  not accidentally mark it as done.
- The default policy sends one follow-up after 30 minutes.
- Settings now offer no extra follow-up, one follow-up, or two to four persistent follow-ups at a
  configurable 10 to 60 minute interval.
- Later follow-ups can use progressively more noticeable haptics.
- Keeping the reminder screen open and haptic escalation can be switched off independently.
- Quiet Time, reaching the daily goal, the end of the active window, and the next day stop stale
  reminder states.
- A current-day increase restored from the phone cancels and recalculates pending follow-ups.

## Updating

Install version 0.7.1 directly over the existing app. The app UUID and persistent storage keys are
unchanged, so a normal update preserves watch data and settings. Do not uninstall the watch app to
update it, because uninstalling removes Pebble's on-watch storage.

## Verification

- Pebble SDK 4.17 clean native build for Emery
- 11 aligned watch and settings languages
- 31 unique AppMessage keys
- 31,996 byte RAM footprint with 99,076 bytes of heap available
- Emulator package installation successful
