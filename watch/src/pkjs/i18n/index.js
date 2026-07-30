// SPDX-License-Identifier: MPL-2.0

var catalogs = {
  en: require("./en.json"),
  de: require("./de.json"),
  es: require("./es.json"),
  fr: require("./fr.json"),
  it: require("./it.json"),
  pt: require("./pt.json"),
  "zh-Hans": require("./zh-Hans.json"),
  "zh-Hant": require("./zh-Hant.json"),
  uk: require("./uk.json"),
  ru: require("./ru.json"),
  eo: require("./eo.json")
};

var LANGUAGE_LOCALES = {
  1: "en",
  2: "de",
  3: "es",
  4: "fr",
  5: "it",
  6: "pt",
  7: "zh-Hans",
  8: "zh-Hant",
  9: "uk",
  10: "ru",
  11: "eo"
};

function normalizeLocale(locale) {
  locale = String(locale || "en").replace(/_/g, "-");
  var lower = locale.toLowerCase();

  if (lower.indexOf("zh") === 0) {
    if (lower.indexOf("tw") !== -1 || lower.indexOf("hk") !== -1 ||
        lower.indexOf("hant") !== -1) {
      return "zh-Hant";
    }
    return "zh-Hans";
  }

  var base = lower.slice(0, 2);
  return catalogs[base] ? base : "en";
}

function localeForPreference(language, automaticLocale) {
  return LANGUAGE_LOCALES[parseInt(language, 10)] || normalizeLocale(automaticLocale);
}

function catalogForPreference(language, automaticLocale) {
  return catalogs[localeForPreference(language, automaticLocale)] || catalogs.en;
}

module.exports = {
  catalogs: catalogs,
  localeForPreference: localeForPreference,
  catalogForPreference: catalogForPreference
};
