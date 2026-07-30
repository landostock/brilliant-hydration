// SPDX-License-Identifier: MPL-2.0

function languageOptions(strings) {
  return [
    { label: strings.automatic, value: "0" },
    { label: "English", value: "1" },
    { label: "Deutsch", value: "2" },
    { label: "Español", value: "3" },
    { label: "Français", value: "4" },
    { label: "Italiano", value: "5" },
    { label: "Português", value: "6" },
    { label: "简体中文", value: "7" },
    { label: "繁體中文", value: "8" },
    { label: "Українська", value: "9" },
    { label: "Русский", value: "10" },
    { label: "Esperanto", value: "11" }
  ];
}

function formatMinutes(strings, value) {
  return strings.minutesFormat.replace("{value}", value);
}

module.exports = function(strings) {
  return [
    {
      type: "heading",
      defaultValue: "Brilliant Hydration",
      size: 1
    },
    {
      type: "section",
      items: [
        {
          type: "heading",
          defaultValue: strings.languageSection
        },
        {
          type: "select",
          messageKey: "LANGUAGE",
          defaultValue: "0",
          label: strings.languageLabel,
          options: languageOptions(strings),
          description: strings.languageDescription
        }
      ]
    },
    {
      type: "section",
      items: [
        {
          type: "heading",
          defaultValue: strings.dailyGoal
        },
        {
          type: "select",
          messageKey: "GOAL_MODE",
          defaultValue: "0",
          label: strings.goalModeLabel,
          options: [
            { label: strings.volume, value: "0" },
            { label: strings.numberOfGlasses, value: "1" }
          ]
        },
        {
          type: "input",
          messageKey: "TARGET_ML",
          defaultValue: "2000",
          label: strings.dailyTarget,
          description: "mL",
          attributes: {
            type: "number",
            min: "250",
            max: "10000",
            step: "50"
          }
        },
        {
          type: "input",
          messageKey: "GOAL_GLASSES",
          defaultValue: "8",
          label: strings.dailyTarget,
          description: strings.glasses,
          attributes: {
            type: "number",
            min: "1",
            max: "40",
            step: "1"
          }
        },
        {
          type: "input",
          messageKey: "GLASS_ML",
          defaultValue: "250",
          label: strings.standardGlass,
          description: "mL",
          attributes: {
            type: "number",
            min: "50",
            max: "1000",
            step: "25"
          }
        }
      ]
    },
    {
      type: "section",
      items: [
        {
          type: "heading",
          defaultValue: strings.buttons
        },
        {
          type: "select",
          messageKey: "BUTTON_MODE",
          defaultValue: "0",
          label: strings.buttonLayout,
          options: [
            { label: strings.correctionLayout, value: "0" },
            { label: strings.classicLayout, value: "1" }
          ],
          description: strings.buttonLayoutDescription
        },
        {
          type: "text",
          group: "correction-buttons",
          defaultValue: strings.correctionLayoutHelp
        },
        {
          type: "input",
          messageKey: "ADD_ML",
          group: "correction-buttons",
          defaultValue: "250",
          label: strings.addAmount,
          description: "mL",
          attributes: {
            type: "number",
            min: "25",
            max: "3000",
            step: "25"
          }
        },
        {
          type: "input",
          messageKey: "CORRECTION_ML",
          group: "correction-buttons",
          defaultValue: "50",
          label: strings.correctionAmount,
          description: "mL",
          attributes: {
            type: "number",
            min: "25",
            max: "3000",
            step: "25"
          }
        },
        {
          type: "text",
          group: "classic-buttons",
          defaultValue: strings.classicLayoutHelp
        },
        {
          type: "input",
          messageKey: "SMALL_ML",
          group: "classic-buttons",
          defaultValue: "150",
          label: strings.topButton,
          description: "mL",
          attributes: {
            type: "number",
            min: "25",
            max: "3000",
            step: "25"
          }
        },
        {
          type: "input",
          messageKey: "MEDIUM_ML",
          group: "classic-buttons",
          defaultValue: "250",
          label: strings.middleButton,
          description: "mL",
          attributes: {
            type: "number",
            min: "25",
            max: "3000",
            step: "25"
          }
        },
        {
          type: "input",
          messageKey: "LARGE_ML",
          group: "classic-buttons",
          defaultValue: "500",
          label: strings.bottomButton,
          description: "mL",
          attributes: {
            type: "number",
            min: "25",
            max: "3000",
            step: "25"
          }
        }
      ]
    },
    {
      type: "section",
      items: [
        {
          type: "heading",
          defaultValue: strings.smartReminders
        },
        {
          type: "toggle",
          messageKey: "REMINDERS_ENABLED",
          defaultValue: true,
          label: strings.remindersLabel,
          description: strings.remindersDescription
        },
        {
          type: "select",
          messageKey: "REMINDER_START_MINUTES",
          group: "reminder-details",
          defaultValue: "480",
          label: strings.activeFrom,
          options: [
            { label: "06:00", value: "360" },
            { label: "06:30", value: "390" },
            { label: "07:00", value: "420" },
            { label: "07:30", value: "450" },
            { label: "08:00", value: "480" },
            { label: "08:30", value: "510" },
            { label: "09:00", value: "540" },
            { label: "09:30", value: "570" },
            { label: "10:00", value: "600" }
          ]
        },
        {
          type: "select",
          messageKey: "REMINDER_END_MINUTES",
          group: "reminder-details",
          defaultValue: "1260",
          label: strings.activeUntil,
          options: [
            { label: "18:00", value: "1080" },
            { label: "18:30", value: "1110" },
            { label: "19:00", value: "1140" },
            { label: "19:30", value: "1170" },
            { label: "20:00", value: "1200" },
            { label: "20:30", value: "1230" },
            { label: "21:00", value: "1260" },
            { label: "21:30", value: "1290" },
            { label: "22:00", value: "1320" },
            { label: "22:30", value: "1350" },
            { label: "23:00", value: "1380" }
          ]
        },
        {
          type: "select",
          messageKey: "REMINDER_MODE",
          group: "reminder-details",
          defaultValue: "1",
          label: strings.reminderStyle,
          options: [
            { label: strings.gentleOption, value: "0" },
            { label: strings.balancedOption, value: "1" },
            { label: strings.proactiveOption, value: "2" }
          ],
          description: strings.reminderDescription
        },
        {
          type: "heading",
          group: "reminder-details",
          defaultValue: strings.followUpHeading
        },
        {
          type: "select",
          messageKey: "REMINDER_FOLLOW_UP_MODE",
          group: "reminder-details",
          defaultValue: "1",
          label: strings.followUpMode,
          options: [
            { label: strings.followUpOff, value: "0" },
            { label: strings.followUpOnce, value: "1" },
            { label: strings.followUpPersistent, value: "2" }
          ],
          description: strings.followUpModeDescription
        },
        {
          type: "select",
          messageKey: "REMINDER_FOLLOW_UP_MINUTES",
          group: "follow-up-details",
          defaultValue: "30",
          label: strings.followUpAfter,
          options: [
            { label: formatMinutes(strings, "10"), value: "10" },
            { label: formatMinutes(strings, "15"), value: "15" },
            { label: formatMinutes(strings, "30"), value: "30" },
            { label: formatMinutes(strings, "45"), value: "45" },
            { label: formatMinutes(strings, "60"), value: "60" }
          ]
        },
        {
          type: "select",
          messageKey: "REMINDER_MAX_FOLLOW_UPS",
          group: "persistent-follow-up-details",
          defaultValue: "3",
          label: strings.maximumFollowUps,
          options: [
            { label: "2", value: "2" },
            { label: "3", value: "3" },
            { label: "4", value: "4" }
          ]
        },
        {
          type: "toggle",
          messageKey: "REMINDER_ESCALATE_HAPTIC",
          group: "follow-up-details",
          defaultValue: true,
          label: strings.escalateHaptics,
          description: strings.escalateHapticsDescription
        },
        {
          type: "toggle",
          messageKey: "REMINDER_KEEP_OPEN",
          group: "reminder-details",
          defaultValue: true,
          label: strings.keepReminderVisible,
          description: strings.keepReminderVisibleDescription
        }
      ]
    },
    {
      type: "section",
      items: [
        {
          type: "heading",
          defaultValue: strings.displayFeedback
        },
        {
          type: "select",
          messageKey: "DISPLAY_UNIT",
          defaultValue: "0",
          label: strings.units,
          options: [
            { label: strings.liters, value: "0" },
            { label: strings.milliliters, value: "1" },
            { label: strings.glasses, value: "2" }
          ]
        },
        {
          type: "toggle",
          messageKey: "OVER_GOAL_LAYER",
          defaultValue: true,
          label: strings.overGoalLayer,
          description: strings.overGoalLayerDescription
        },
        {
          type: "toggle",
          messageKey: "VIBRATION",
          defaultValue: true,
          label: strings.hapticFeedback
        }
      ]
    },
    {
      type: "submit",
      defaultValue: strings.saveSettings
    }
  ];
};
