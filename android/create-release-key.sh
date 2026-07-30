#!/usr/bin/env bash
# SPDX-License-Identifier: MPL-2.0

set -euo pipefail

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
KEYSTORE_FILE="$SCRIPT_DIR/brilliant-hydration-release.jks"
PROPERTIES_FILE="$SCRIPT_DIR/keystore.properties"
KEY_ALIAS="brilliant-hydration-release"

umask 077

if [[ -e "$KEYSTORE_FILE" || -e "$PROPERTIES_FILE" ]]; then
  echo "A Brilliant Hydration release key already exists. Nothing was changed."
  exit 1
fi

if [[ -x /opt/homebrew/opt/openjdk@17/bin/keytool ]]; then
  KEYTOOL=/opt/homebrew/opt/openjdk@17/bin/keytool
else
  KEYTOOL="$(command -v keytool || true)"
fi

if [[ -z "$KEYTOOL" ]]; then
  echo "Java 17 is required before creating the release key."
  exit 1
fi

read -r -s -p "Choose a permanent release-key password: " STORE_PASSWORD
echo
read -r -s -p "Repeat the password: " CONFIRM_PASSWORD
echo

if [[ "$STORE_PASSWORD" != "$CONFIRM_PASSWORD" ]]; then
  echo "The passwords do not match. Nothing was created."
  exit 1
fi

if [[ ${#STORE_PASSWORD} -lt 12 ]]; then
  echo "Use at least 12 characters. Nothing was created."
  exit 1
fi

"$KEYTOOL" -genkeypair \
  -keystore "$KEYSTORE_FILE" \
  -storepass "$STORE_PASSWORD" \
  -alias "$KEY_ALIAS" \
  -keypass "$STORE_PASSWORD" \
  -keyalg RSA \
  -keysize 4096 \
  -validity 10000 \
  -dname "CN=Lando Stock, O=Brilliant Hydration"

{
  echo "storeFile=brilliant-hydration-release.jks"
  echo "storePassword=$STORE_PASSWORD"
  echo "keyAlias=$KEY_ALIAS"
  echo "keyPassword=$STORE_PASSWORD"
} > "$PROPERTIES_FILE"

unset STORE_PASSWORD CONFIRM_PASSWORD

echo
echo "Release key created."
echo "Back up this file securely and never publish it:"
echo "$KEYSTORE_FILE"
