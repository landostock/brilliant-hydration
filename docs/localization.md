# Localization

Localization is split by runtime so language work does not touch hydration behavior.

## Watch

`watch/src/c/i18n.h` defines the stable language IDs and the semantic watch strings.
`watch/src/c/i18n.c` contains the compact translation table, automatic Pebble-locale resolution,
decimal separators, and language-aware glass plural selection. `watch/src/c/main.c` only asks for
semantic strings. Embedded Roboto subsets provide Cyrillic and Esperanto glyphs; separate regional
Noto Sans CJK subsets provide simplified and traditional Chinese glyphs. None of these languages
depends on watch language packs.

## Companion settings

Each language has one catalog in `watch/src/pkjs/i18n/`. `watch/src/pkjs/i18n/index.js` resolves
explicit and automatic locales. `watch/src/pkjs/config.js` owns only the Clay form structure and
builds it from the selected catalog.

## Android companion

Android resources live in `android/app/src/main/res/values-*/strings.xml`. The default English file
defines the complete key set; every supported locale must define the same set, including plurals.
The companion follows the Android system language because it is a phone-level backup and
Health Connect surface, independent of the watch's explicit display-language override.

## Stable IDs

- `0`: Automatic
- `1`: English
- `2`: German
- `3`: Spanish
- `4`: French
- `5`: Italian
- `6`: Portuguese
- `7`: Simplified Chinese
- `8`: Traditional Chinese
- `9`: Ukrainian
- `10`: Russian
- `11`: Esperanto

These IDs are persisted on the watch and phone and must not be reordered. Add a new language at the
end, add its watch strings and settings catalog, then extend both locale resolvers, the language
menu, Android resources, and any required embedded glyph subset.
