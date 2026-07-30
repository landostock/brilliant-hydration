# Publishing Brilliant Hydration

This project uses two independent release channels:

- RePebble distributes the Pebble watch app.
- GitHub Releases distributes the optional Android companion.

## One-time setup

1. Run `./android/create-release-key.sh` once and choose a permanent password of at least 12
   characters.
2. Back up `android/brilliant-hydration-release.jks` and its password in two secure locations.
   Losing either one makes compatible companion updates impossible.
3. Never commit the keystore or `android/keystore.properties`; both are ignored by Git.
4. In the GitHub repository, enable Pages from the `main` branch and `/docs` folder.
5. Confirm that `https://landostock.github.io/brilliant-hydration/privacy-policy.html` and
   `https://landostock.github.io/brilliant-hydration/install-android.html` are public.
6. Confirm that `https://landostock.github.io/brilliant-hydration/software-license.html` is public
   and that release descriptions link to it.

## Android release

1. Set `versionName` and increment `versionCode` in `android/app/build.gradle.kts`.
2. Run the complete test and lint suite.
3. Run `./android/build-signed-release.sh`.
4. Verify the APK signature and test an update over the previous public companion.
5. Use the generated `dist/brilliant-hydration-companion-VERSION.apk`.
6. Create GitHub release tag `vVERSION`, paste the English release notes, and attach the APK.
7. Verify that the app's update check discovers the release and opens the correct page.

The permanent signing certificate SHA-256 is:

`6D:5F:46:1A:6F:C6:60:C5:B4:E6:03:9A:8E:82:8D:42:A0:58:08:22:B2:DF:D4:9F:B9:FF:0F:12:4D:50:AA:1C`

Never publish a debug APK. Debug and release builds use different signatures, forcing users to
remove the app before switching and thereby losing its private local backup.

## Pebble release

1. Keep the existing Brilliant Hydration UUID unchanged.
2. Increment the Pebble version in `watch/package.json`.
3. Run `cd watch && pebble build` and validate the final PBW.
4. Open the existing Brilliant Hydration entry at
   [developer.repebble.com](https://developer.repebble.com/dashboard).
5. Add a release to the existing app; do not create a second app.
6. Upload `watch/build/brilliant-hydration.pbw` and paste the English release notes.
7. Confirm that the Android companion URL points to the public installation page.

Tell existing users to install the update directly. Removing the watch app first clears its
on-watch data. The first launch after updating creates the new phone-side recovery copy.

## Release gate

A release is ready only after:

- an update from watch version 0.6.0 preserves existing data
- an Android update over the previous signed APK preserves its local backup
- the latest GitHub release is discovered by the in-app update check
- phone-to-watch backup and restore work on a physical Pebble
- Health Connect denial, grant, sync, revocation, and unavailable states behave correctly
- all Android resource locales contain the same strings
- the public privacy, installation, and software-license URLs work
- Android cloud backup is limited to devices with encryption capability
- GitHub dependency alerts and weekly Dependabot checks are enabled
