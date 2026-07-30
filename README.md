# Brilliant Hydration

Fast hydration tracking for Pebble, with an optional Android companion for private backup, phone
history, CSV import, and Health Connect.

## Repository structure

- [`watch/`](watch/) contains the complete Pebble watch app: C code, PebbleKit JavaScript, settings,
  translations, fonts, images, and build metadata.
- [`android/`](android/) contains the optional Android companion.
- [`docs/`](docs/) contains the public website, installation guide, privacy policy, architecture
  notes, and release documentation.
- The repository root contains shared licensing and project information.

## Pebble watch behavior

- New installs use Correction-first controls:
  - Up adds the configured drink amount, default `250 mL`.
  - Select opens the 7-day and 30-day statistics view.
  - Down subtracts the configured correction amount, default `50 mL`.
  - Long Select steps backward through recent hydration changes for today.
- Classic controls remain available:
  - Up adds the small drink amount, default `150 mL`.
  - Select adds the normal drink amount, default `250 mL`.
  - Down adds the large drink amount, default `500 mL`.
  - Long Up/Select/Down subtracts the amount assigned to that button.
- Holding Up and Down together resets today's total to `0 mL`.
- In Classic controls, holding Up and Select together for about 0.7 seconds opens the statistics
  view when the buttons are released.
- Back exits the app.
- The water level represents today's progress against the configured target.
- Progress, yesterday's total, and settings are persisted locally.
- A 31-day local history retains both daily intake and the target active on that day.
- The statistics view has quiet liter-based grid labels plus a Select-driven day focus that shows
  the selected date and intake with a short haptic tick.
- Statistics only show the day marker while day focus is active, keeping the default chart calm.
- Goal marks on the main screen use rounded intake steps such as `500 mL` instead of arbitrary
  percentage slices.
- Intake above the daily goal is shown as a second, darker blue water layer by default.
- The daily total resets automatically when the local date changes.
- Adaptive pace reminders only appear when progress falls behind the configured day plan.
- A reminder stays visible by default, remains pending after Back, and is completed only by a
  positive drink entry.
- The app launcher shows a localized water-break status while a reminder remains unanswered.
- By default one additional reminder follows after 30 minutes. Optional persistent follow-ups,
  their interval, maximum count, stronger later haptics, and automatic screen closing are
  configurable.
- Pebble Quiet Time suppresses reminder haptics and closes a wakeup prompt immediately.
- Quick add and subtract actions merge into one net change while the bottom feedback label is
  visible, so `+250 mL`, `-50 mL`, `-50 mL` becomes `+150 mL`.
- Quick Launch guards only the carried-over launch-button cycle. Other buttons work immediately,
  and the launch button works as soon as it is released.
- Existing users see a one-time update card and can choose Correction-first or Classic controls
  without reinstalling. Pebble persistent storage is retained across app updates.
- Up to 31 daily totals are copied automatically to the Pebble phone runtime whenever the watch app
  is opened or changed. A freshly installed watch app asks for that copy before publishing an empty
  history.
- The optional Android companion keeps the same 31-day recovery copy, can restore it to the Pebble,
  and can sync Brilliant Hydration's daily water totals to Health Connect.

## Pebble watch settings

Open the app settings in the Pebble companion app to configure:

- daily target in milliliters or by number of glasses
- standard glass size
- Correction-first button layout with separate add and correction amounts
- Classic button layout with three independent add amounts
- haptic feedback on/off
- display unit: liters, milliliters, or glasses
- darker over-goal water layer on/off
- adaptive reminders on/off
- reminder active hours and style
- unanswered-reminder policy, interval, repeat limit, haptic escalation, and screen persistence
- app language or automatic watch-language matching

## Languages

The watch UI and companion settings support English, German, Spanish, French, Italian, Portuguese,
Simplified Chinese, Traditional Chinese, Ukrainian, Russian, and Esperanto. Automatic mode uses the
watch language for the watch UI and the phone language for the settings page. The app bundles compact
regional Chinese, Cyrillic, and Esperanto glyph subsets, so these languages do not depend on optional
watch language packs.

The Android companion uses the phone's system language and supports the same eleven languages.

## Install

- Pebble users install Brilliant Hydration from the Pebble appstore.
- The optional Android companion is distributed through
  [official GitHub releases](https://github.com/landostock/brilliant-hydration/releases).
- See the [Android installation guide](docs/install-android.md) for the one-time sideloading step
  and update behavior.
- Existing watch and phone apps must be updated in place. Removing either app first deletes its
  private local storage.

## Data safety and Health Connect

- A normal Pebble app update keeps watch settings, today's total, undo history, and statistics.
- Removing the watch app deletes its on-watch storage. After at least one successful phone sync,
  Brilliant Hydration can restore up to 31 days automatically on the next installation.
- Incoming and outgoing copies are idempotent: repeats are harmless, and an older copy cannot replace
  a newer edit made after reinstalling the watch app.
- Health Connect is off by default. Enabling it requests only hydration read/write access.
- Brilliant Hydration writes one cumulative water record per day and reads only records created by
  Brilliant Hydration itself for recovery. It never reads unrelated hydration or other health data.
- There is no Brilliant Hydration account, analytics SDK, advertising SDK, or developer server.
- Health Connect requires a current Pebble Android client with PebbleKitAndroid2 multi-companion
  routing. Older phone clients continue to use the independent PebbleKit JS recovery copy.

See [sync-and-health-connect.md](docs/sync-and-health-connect.md) for the recovery protocol and
[privacy-policy.md](docs/privacy-policy.md) for the publishable privacy disclosure.

The Android companion checks the public GitHub Releases API at most once per day while in use. It
shows an available version inside the app and leaves download and installation under Android's
control.

## Build the Pebble app

```bash
cd watch
pebble build
```

Target platform is `emery`.

## Install in emulator

```bash
cd watch
pebble install --emulator emery
```

## Install on Pebble

```bash
cd watch
pebble install --cloudpebble build/brilliant-hydration.pbw
```

## Build the Android companion

Set `ANDROID_HOME` to an Android SDK containing API 36, then run:

```bash
cd android
./gradlew lintDebug testDebugUnitTest assembleDebug
```

The debug APK is written to `android/app/build/outputs/apk/debug/app-debug.apk`.

## Contributing

Please open an [issue](https://github.com/landostock/brilliant-hydration/issues/new/choose) before
proposing code. Unsolicited external pull requests are closed automatically. See
[CONTRIBUTING.md](CONTRIBUTING.md) for the contribution process and [SECURITY.md](SECURITY.md) for
private vulnerability reporting.

## License

The original Brilliant Hydration source code is available under the
[Mozilla Public License 2.0](LICENSE). Copyright (c) 2026 Lando Stock.

The Brilliant Hydration name, logo, app icons, screenshots, and official visual identity are not
licensed under the MPL 2.0. See [NOTICE.md](NOTICE.md) and [TRADEMARKS.md](TRADEMARKS.md) for the
exact scope. Third-party components remain under their respective licenses.
