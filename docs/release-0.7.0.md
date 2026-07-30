# Version 0.7.0 release checklist

> Historical planning document. The project now distributes the Android companion through signed
> GitHub Releases rather than Google Play. Follow [publishing.md](publishing.md) for the active
> release process.

## Release order

1. Publish the privacy policy at a stable public HTTPS URL and replace the contact placeholder with
   the real support address.
2. Create the Android app in Google Play Console with package
   `com.brillianthydration.companion`.
3. Complete Google Play's Health apps declaration for hydration read and write access. Health
   Connect access may be rejected at runtime for store builds until this declaration is approved.
4. Create and securely back up a Play upload key. Copy `android/keystore.properties.example` to
   `android/keystore.properties`, enter the real local keystore details, and rebuild `bundleRelease`.
   Neither file nor password belongs in source control.
5. Verify that `android/app/build/outputs/bundle/release/app-release.aab` is signed with the upload
   key, upload it using Play App Signing, and complete the store listing.
6. Add the final Play URL to `pebble.companionApp.android.url` in `watch/package.json`.
7. Rebuild `watch/build/brilliant-hydration.pbw` so the Pebble listing can lead Android users
   directly to the companion.
8. Publish the Pebble update through the app store's normal update path. Do not tell existing users
   to remove the watch app.

Publishing the Android companion before the Pebble update avoids a dead download link and ensures
Health Connect is available when users first see it.

## Existing-user path

- Installing version 0.7.0 as an update preserves existing Pebble totals, history, settings, and undo
  data.
- The first normal launch copies up to 31 days into PebbleKit JS automatically.
- Installing the Android companion is optional. After installation, opening Brilliant Hydration on
  the watch or tapping **Sync now** creates its independent recovery copy.
- Health Connect remains off until the user enables the switch and approves Android's hydration
  permissions.
- A one-time removal and reinstall is neither required nor recommended.

## Store disclosures

The Android listing should state plainly:

- Health Connect synchronization is optional.
- Only hydration read/write permissions are requested.
- Brilliant Hydration reads only records it created itself, for recovery.
- Up to 31 daily totals are held in private local app storage.
- There is no account, advertising, analytics, or developer-operated data server.
- Existing Health Connect records can be viewed or deleted in Health Connect.

## Device checks before production rollout

- Current Pebble Android app, Pebble Time 2, Android 14 or newer.
- Android 13 or lower with the standalone Health Connect provider installed.
- System languages: English, German, Spanish, French, Italian, Portuguese, Simplified Chinese,
  Traditional Chinese, Ukrainian, Russian, and Esperanto.
- Dark and light Android themes at the smallest supported font size and at 200% font size.
- Watch connected, disconnected, and reconnecting during a 31-day restore.
- Update install with existing version 0.6.1 data.
- Watch-app removal and reinstall after a confirmed phone backup.
- Android-companion removal and reinstall with Health Connect records present.
- Permission denial, later grant, and later revocation.

Roll out through a closed Play test first. Promote only after the watch-to-phone, phone-to-watch, and
Health Connect checks have all passed on a physical device.
