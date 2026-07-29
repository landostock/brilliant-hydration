# Publishing Brilliant Hydration

This project uses two independent release channels:

- RePebble distributes the Pebble watch app.
- GitHub Releases distributes the optional Android companion.

## One-time setup

1. Keep the permanent Android release keystore outside version control and back it up securely.
2. Copy `android/keystore.properties.example` to `android/keystore.properties`.
3. Enter the local keystore path, alias, and passwords. Never commit this file.
4. In the GitHub repository, enable Pages from the `main` branch and `/docs` folder.
5. Confirm that `https://landostock.github.io/brilliant-hydration/privacy-policy.html` and
   `https://landostock.github.io/brilliant-hydration/install-android.html` are public.

## Android release

1. Set `versionName` and increment `versionCode` in `android/app/build.gradle.kts`.
2. Run the complete test and lint suite.
3. Build `assembleRelease`.
4. Verify the APK signature and test an update over the previous public companion.
5. Rename the APK to `brilliant-hydration-companion-VERSION.apk`.
6. Create GitHub release tag `vVERSION`, paste the English release notes, and attach the APK.
7. Verify that the app's update check discovers the release and opens the correct page.

Never publish a debug APK. Debug and release builds use different signatures, forcing users to
remove the app before switching and thereby losing its private local backup.

## Pebble release

1. Keep the existing Brilliant Hydration UUID unchanged.
2. Increment the Pebble version in `package.json`.
3. Build and validate the final PBW.
4. Open the existing Brilliant Hydration entry at
   [developer.repebble.com](https://developer.repebble.com/dashboard).
5. Add a release to the existing app; do not create a second app.
6. Upload `build/brilliant-hydration.pbw` and paste the English release notes.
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
- the public privacy and installation URLs work
