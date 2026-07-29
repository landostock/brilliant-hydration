# Brilliant Hydration 0.7.2

## Interaction fixes

- Logging a drink from a reminder no longer closes the app. The reminder is completed, the automatic
  close timer is cancelled, and the normal hydration screen remains open.
- Quick Launch no longer blocks every input for 1.2 seconds.
- Only the button cycle that launched the app is ignored. Other buttons respond immediately, and the
  launch button responds immediately after its carried-over release.
- Back now uses the same raw press ownership as the side buttons, so launching from a Back-button
  shortcut cannot immediately close the app.
- The shortcut guard has a 300 ms capture window only for identifying an inherited button-down
  event. It is not a 300 ms global input lock.

## Updating

Install version 0.7.2 directly over the existing app. Do not uninstall first; a normal update keeps
Pebble's persistent hydration data and settings.
