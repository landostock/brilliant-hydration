// SPDX-License-Identifier: MPL-2.0

var Clay = require("@rebble/clay");
var buildConfig = require("./config");
var customClay = require("./custom-clay");
var i18n = require("./i18n");
var messageKeys = require("message_keys");

var LEGACY_SETTINGS_KEY = "brilliant-hydration:settings";
var CLAY_SETTINGS_KEY = "clay-settings";
var HYDRATION_BACKUP_KEY = "brilliant-hydration:hydration-backup-v1";
var SYNC_PROTOCOL_VERSION = 1;
var SYNC_COMMAND_WATCH_HELLO = 1;
var SYNC_COMMAND_WATCH_DAY = 2;
var SYNC_COMMAND_WATCH_COMPLETE = 3;
var SYNC_COMMAND_PHONE_RESTORE_DAY = 10;
var SYNC_COMMAND_PHONE_RESTORE_COMPLETE = 11;
var PHONE_MESSAGE_MAX_ATTEMPTS = 4;
var phoneMessageQueue = [];
var phoneMessageSending = false;

var DEFAULT_SETTINGS = {
  TARGET_ML: 2000,
  GLASS_ML: 250,
  SMALL_ML: 150,
  MEDIUM_ML: 250,
  LARGE_ML: 500,
  ADD_ML: 250,
  CORRECTION_ML: 50,
  BUTTON_MODE: 0,
  VIBRATION: true,
  DISPLAY_UNIT: 0,
  OVER_GOAL_LAYER: true,
  REMINDERS_ENABLED: true,
  REMINDER_START_MINUTES: 480,
  REMINDER_END_MINUTES: 1260,
  REMINDER_MODE: 1,
  REMINDER_FOLLOW_UP_MODE: 1,
  REMINDER_FOLLOW_UP_MINUTES: 30,
  REMINDER_MAX_FOLLOW_UPS: 3,
  REMINDER_KEEP_OPEN: true,
  REMINDER_ESCALATE_HAPTIC: true,
  GOAL_GLASSES: 8,
  GOAL_MODE: 0,
  LANGUAGE: 0
};

function hasOwn(object, key) {
  return Object.prototype.hasOwnProperty.call(object, key);
}

function sendNextPhoneMessage() {
  if (phoneMessageSending || phoneMessageQueue.length === 0) {
    return;
  }

  phoneMessageSending = true;
  var queued = phoneMessageQueue[0];
  Pebble.sendAppMessage(queued.message, function() {
    phoneMessageQueue.shift();
    phoneMessageSending = false;
    sendNextPhoneMessage();
  }, function() {
    queued.attempts++;
    phoneMessageSending = false;
    if (queued.attempts >= PHONE_MESSAGE_MAX_ATTEMPTS) {
      phoneMessageQueue.shift();
      sendNextPhoneMessage();
      return;
    }
    setTimeout(sendNextPhoneMessage, queued.attempts * 250);
  });
}

function queuePhoneMessage(message) {
  phoneMessageQueue.push({
    message: message,
    attempts: 0
  });
  sendNextPhoneMessage();
}

function clampInt(value, min, max, fallback) {
  var number = parseInt(value, 10);
  if (isNaN(number)) {
    number = fallback;
  }

  return Math.max(min, Math.min(max, number));
}

function normalizeLanguage(value) {
  var language = parseInt(value, 10);
  if (language >= 0 && language <= 11) {
    return language;
  }
  return 0;
}

function readRawStoredSettings() {
  try {
    return JSON.parse(localStorage.getItem(CLAY_SETTINGS_KEY)) || {};
  } catch (error) {
    return {};
  }
}

function readStoredSettings() {
  var stored = readRawStoredSettings();

  var result = {};
  Object.keys(DEFAULT_SETTINGS).forEach(function(key) {
    result[key] = typeof stored[key] === "undefined" ? DEFAULT_SETTINGS[key] : stored[key];
  });
  result.LANGUAGE = normalizeLanguage(result.LANGUAGE);
  return result;
}

function migrateLegacySettings() {
  if (localStorage.getItem(CLAY_SETTINGS_KEY)) {
    return;
  }

  try {
    var legacy = JSON.parse(localStorage.getItem(LEGACY_SETTINGS_KEY));
    if (!legacy) {
      return;
    }

    localStorage.setItem(CLAY_SETTINGS_KEY, JSON.stringify({
      TARGET_ML: legacy.targetMl,
      GLASS_ML: legacy.glassMl,
      SMALL_ML: legacy.smallMl,
      MEDIUM_ML: legacy.mediumMl,
      LARGE_ML: legacy.largeMl,
      ADD_ML: legacy.mediumMl || 250,
      CORRECTION_ML: 50,
      BUTTON_MODE: 1,
      VIBRATION: legacy.vibration,
      DISPLAY_UNIT: legacy.displayUnit,
      OVER_GOAL_LAYER: true,
      REMINDERS_ENABLED: true,
      REMINDER_START_MINUTES: 480,
      REMINDER_END_MINUTES: 1260,
      REMINDER_MODE: 1,
      REMINDER_FOLLOW_UP_MODE: 1,
      REMINDER_FOLLOW_UP_MINUTES: 30,
      REMINDER_MAX_FOLLOW_UPS: 3,
      REMINDER_KEEP_OPEN: true,
      REMINDER_ESCALATE_HAPTIC: true,
      GOAL_GLASSES: legacy.goalGlasses,
      GOAL_MODE: legacy.goalMode === "glasses" ? 1 : 0,
      LANGUAGE: 0
    }));
  } catch (error) {
  }
}

function normalizedMessage() {
  var stored = readRawStoredSettings();
  var settings = readStoredSettings();
  var message = {};

  message[messageKeys.TARGET_ML] = clampInt(settings.TARGET_ML, 250, 10000, 2000);
  message[messageKeys.GLASS_ML] = clampInt(settings.GLASS_ML, 50, 1000, 250);
  message[messageKeys.SMALL_ML] = clampInt(settings.SMALL_ML, 25, 3000, 150);
  message[messageKeys.MEDIUM_ML] = clampInt(settings.MEDIUM_ML, 25, 3000, 250);
  message[messageKeys.LARGE_ML] = clampInt(settings.LARGE_ML, 25, 3000, 500);
  if (hasOwn(stored, "ADD_ML") || hasOwn(stored, "CORRECTION_ML") ||
      hasOwn(stored, "BUTTON_MODE")) {
    message[messageKeys.ADD_ML] = clampInt(settings.ADD_ML, 25, 3000, 250);
    message[messageKeys.CORRECTION_ML] = clampInt(
      settings.CORRECTION_ML, 25, 3000, 50);
    message[messageKeys.BUTTON_MODE] = clampInt(settings.BUTTON_MODE, 0, 1, 0);
  }
  message[messageKeys.VIBRATION] = settings.VIBRATION === false || settings.VIBRATION === "false" ? 0 : 1;
  message[messageKeys.DISPLAY_UNIT] = clampInt(settings.DISPLAY_UNIT, 0, 2, 0);
  message[messageKeys.OVER_GOAL_LAYER] = settings.OVER_GOAL_LAYER === true ||
    settings.OVER_GOAL_LAYER === "true" ? 1 : 0;
  message[messageKeys.REMINDERS_ENABLED] = settings.REMINDERS_ENABLED === false ||
    settings.REMINDERS_ENABLED === "false" ? 0 : 1;
  message[messageKeys.REMINDER_START_MINUTES] = clampInt(
    settings.REMINDER_START_MINUTES, 0, 1439, 480);
  message[messageKeys.REMINDER_END_MINUTES] = clampInt(
    settings.REMINDER_END_MINUTES, 0, 1439, 1260);
  message[messageKeys.REMINDER_MODE] = clampInt(settings.REMINDER_MODE, 0, 2, 1);
  message[messageKeys.REMINDER_FOLLOW_UP_MODE] = clampInt(
    settings.REMINDER_FOLLOW_UP_MODE, 0, 2, 1);
  message[messageKeys.REMINDER_FOLLOW_UP_MINUTES] = clampInt(
    settings.REMINDER_FOLLOW_UP_MINUTES, 10, 60, 30);
  message[messageKeys.REMINDER_MAX_FOLLOW_UPS] = clampInt(
    settings.REMINDER_MAX_FOLLOW_UPS, 1, 4, 3);
  message[messageKeys.REMINDER_KEEP_OPEN] =
    settings.REMINDER_KEEP_OPEN === false ||
    settings.REMINDER_KEEP_OPEN === "false" ? 0 : 1;
  message[messageKeys.REMINDER_ESCALATE_HAPTIC] =
    settings.REMINDER_ESCALATE_HAPTIC === false ||
    settings.REMINDER_ESCALATE_HAPTIC === "false" ? 0 : 1;
  message[messageKeys.GOAL_GLASSES] = clampInt(settings.GOAL_GLASSES, 1, 40, 8);
  message[messageKeys.GOAL_MODE] = clampInt(settings.GOAL_MODE, 0, 1, 0);
  message[messageKeys.LANGUAGE] = normalizeLanguage(settings.LANGUAGE);

  return message;
}

function payloadValue(payload, name) {
  if (typeof payload[name] !== "undefined") {
    return payload[name];
  }

  var numericKey = messageKeys[name];
  if (typeof payload[numericKey] !== "undefined") {
    return payload[numericKey];
  }

  return undefined;
}

function readHydrationBackup() {
  try {
    var parsed = JSON.parse(localStorage.getItem(HYDRATION_BACKUP_KEY));
    if (parsed && parsed.schema === 1 && parsed.days) {
      return parsed;
    }
  } catch (error) {
  }

  return {
    schema: 1,
    days: {},
    lastWatchSync: 0
  };
}

function writeHydrationBackup(backup) {
  var keys = Object.keys(backup.days).sort(function(a, b) {
    return parseInt(b, 10) - parseInt(a, 10);
  });
  for (var index = 31; index < keys.length; index++) {
    delete backup.days[keys[index]];
  }
  localStorage.setItem(HYDRATION_BACKUP_KEY, JSON.stringify(backup));
}

function normalizedSyncDay(payload) {
  var dateKey = parseInt(payloadValue(payload, "SYNC_DATE_KEY"), 10);
  var totalMl = parseInt(payloadValue(payload, "SYNC_TOTAL_ML"), 10);
  var targetMl = parseInt(payloadValue(payload, "SYNC_TARGET_ML"), 10);
  var revision = parseInt(payloadValue(payload, "SYNC_REVISION"), 10);
  var updatedAt = parseInt(payloadValue(payload, "SYNC_UPDATED_AT"), 10);

  if (isNaN(dateKey) || dateKey < 20000101 || dateKey > 29991231 ||
      isNaN(totalMl) || totalMl < 0 || totalMl > 99999 ||
      isNaN(targetMl) || targetMl < 250 || targetMl > 10000 ||
      isNaN(revision) || revision <= 0 ||
      isNaN(updatedAt) || updatedAt < 0) {
    return null;
  }

  return {
    dateKey: dateKey,
    totalMl: totalMl,
    targetMl: targetMl,
    revision: revision,
    updatedAt: updatedAt
  };
}

function storeWatchDay(payload) {
  var incoming = normalizedSyncDay(payload);
  if (!incoming) {
    return;
  }

  var backup = readHydrationBackup();
  var key = String(incoming.dateKey);
  var existing = backup.days[key];
  var incomingIsNewer = !existing ||
    incoming.updatedAt > existing.updatedAt ||
    (incoming.updatedAt === existing.updatedAt &&
     incoming.revision > existing.revision);

  if (incomingIsNewer) {
    backup.days[key] = incoming;
    backup.lastWatchSync = Math.floor(Date.now() / 1000);
    writeHydrationBackup(backup);
  }
}

function queueRestoreDay(day) {
  var message = {};
  message[messageKeys.SYNC_COMMAND] = SYNC_COMMAND_PHONE_RESTORE_DAY;
  message[messageKeys.SYNC_PROTOCOL] = SYNC_PROTOCOL_VERSION;
  message[messageKeys.SYNC_DATE_KEY] = day.dateKey;
  message[messageKeys.SYNC_TOTAL_ML] = day.totalMl;
  message[messageKeys.SYNC_TARGET_ML] = day.targetMl;
  message[messageKeys.SYNC_REVISION] = day.revision;
  message[messageKeys.SYNC_UPDATED_AT] = day.updatedAt;
  queuePhoneMessage(message);
}

function restoreBackupToWatch() {
  var backup = readHydrationBackup();
  Object.keys(backup.days).sort(function(a, b) {
    return parseInt(a, 10) - parseInt(b, 10);
  }).forEach(function(key) {
    queueRestoreDay(backup.days[key]);
  });

  var completeMessage = {};
  completeMessage[messageKeys.SYNC_COMMAND] =
    SYNC_COMMAND_PHONE_RESTORE_COMPLETE;
  completeMessage[messageKeys.SYNC_PROTOCOL] = SYNC_PROTOCOL_VERSION;
  queuePhoneMessage(completeMessage);
}

function handleWatchSync(payload) {
  var command = parseInt(payloadValue(payload, "SYNC_COMMAND"), 10);
  var protocol = parseInt(payloadValue(payload, "SYNC_PROTOCOL"), 10);
  if (isNaN(command) || protocol !== SYNC_PROTOCOL_VERSION) {
    return;
  }

  if (command === SYNC_COMMAND_WATCH_HELLO) {
    var restoreNeeded = parseInt(
      payloadValue(payload, "SYNC_RESTORE_NEEDED"), 10);
    if (restoreNeeded === 1) {
      restoreBackupToWatch();
    }
    return;
  }

  if (command === SYNC_COMMAND_WATCH_DAY) {
    storeWatchDay(payload);
    return;
  }

  if (command === SYNC_COMMAND_WATCH_COMPLETE) {
    var backup = readHydrationBackup();
    backup.lastWatchSync = Math.floor(Date.now() / 1000);
    writeHydrationBackup(backup);
  }
}

function storeInteractionSettings(payload) {
  var addMl = payloadValue(payload, "ADD_ML");
  var correctionMl = payloadValue(payload, "CORRECTION_ML");
  var buttonMode = payloadValue(payload, "BUTTON_MODE");

  if (typeof addMl === "undefined" &&
      typeof correctionMl === "undefined" &&
      typeof buttonMode === "undefined") {
    return;
  }

  var stored = readRawStoredSettings();
  if (typeof addMl !== "undefined") {
    stored.ADD_ML = clampInt(addMl, 25, 3000, 250);
  }
  if (typeof correctionMl !== "undefined") {
    stored.CORRECTION_ML = clampInt(correctionMl, 25, 3000, 50);
  }
  if (typeof buttonMode !== "undefined") {
    stored.BUTTON_MODE = clampInt(buttonMode, 0, 1, 0);
  }
  localStorage.setItem(CLAY_SETTINGS_KEY, JSON.stringify(stored));
}

migrateLegacySettings();

function phoneLocale() {
  if (typeof navigator !== "undefined" && navigator.language) {
    return navigator.language;
  }
  return "en";
}

function localizedConfig() {
  var settings = readStoredSettings();
  var strings = i18n.catalogForPreference(settings.LANGUAGE, phoneLocale());
  return buildConfig(strings);
}

var clay = new Clay(localizedConfig(), customClay, { autoHandleEvents: false });

Pebble.addEventListener("ready", function() {
  queuePhoneMessage(normalizedMessage());
});

Pebble.addEventListener("appmessage", function(event) {
  if (event && event.payload) {
    handleWatchSync(event.payload);
    storeInteractionSettings(event.payload);
  }
});

Pebble.addEventListener("showConfiguration", function() {
  clay.config = localizedConfig();
  Pebble.openURL(clay.generateUrl());
});

Pebble.addEventListener("webviewclosed", function(event) {
  if (!event || !event.response) {
    return;
  }

  try {
    clay.getSettings(event.response);
    queuePhoneMessage(normalizedMessage());
  } catch (error) {
  }
});
