#!/usr/bin/env bash
# SPDX-License-Identifier: MPL-2.0

set -euo pipefail

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
PROJECT_DIR="$(cd "$SCRIPT_DIR/.." && pwd)"
KEYSTORE_FILE="$SCRIPT_DIR/brilliant-hydration-release.jks"
PROPERTIES_FILE="$SCRIPT_DIR/keystore.properties"
VERSION="$(sed -n 's/.*versionName = "\([^"]*\)".*/\1/p' "$SCRIPT_DIR/app/build.gradle.kts")"
OUTPUT_DIR="$PROJECT_DIR/dist"
OUTPUT_FILE="$OUTPUT_DIR/brilliant-hydration-companion-$VERSION.apk"

if [[ ! -f "$KEYSTORE_FILE" || ! -f "$PROPERTIES_FILE" ]]; then
  echo "Create the permanent release key first:"
  echo "./android/create-release-key.sh"
  exit 1
fi

if [[ -d /opt/homebrew/opt/openjdk@17/libexec/openjdk.jdk/Contents/Home ]]; then
  export JAVA_HOME=/opt/homebrew/opt/openjdk@17/libexec/openjdk.jdk/Contents/Home
fi

export GRADLE_USER_HOME="$SCRIPT_DIR/.gradle-user-home"

cd "$SCRIPT_DIR"
./gradlew testDebugUnitTest lintRelease assembleRelease

mkdir -p "$OUTPUT_DIR"
cp "$SCRIPT_DIR/app/build/outputs/apk/release/app-release.apk" "$OUTPUT_FILE"

APKSIGNER="$HOME/Library/Android/sdk/build-tools/36.0.0/apksigner"
if [[ -x "$APKSIGNER" ]]; then
  "$APKSIGNER" verify --verbose --print-certs "$OUTPUT_FILE"
fi

shasum -a 256 "$OUTPUT_FILE"
echo
echo "Signed release ready:"
echo "$OUTPUT_FILE"
