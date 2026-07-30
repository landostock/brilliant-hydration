# Brilliant Hydration for Pebble

This directory is the complete Pebble watch app. It contains the native C application, PebbleKit
JavaScript companion, localized settings, fonts, images, and Pebble build metadata.

## Build

From the repository root:

```bash
cd watch
npm ci
pebble build
```

The finished package is written to `watch/build/brilliant-hydration.pbw`.

## Install

With an Emery emulator running:

```bash
cd watch
pebble install --emulator emery
```

On a physical watch connected through the Pebble mobile app:

```bash
cd watch
pebble install --cloudpebble build/brilliant-hydration.pbw
```

The stable app UUID and Pebble version are defined in `package.json`. Do not change the UUID:
Pebble uses it to recognize updates and preserve the app's persistent storage.
