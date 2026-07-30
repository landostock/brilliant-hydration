// SPDX-License-Identifier: MPL-2.0

module.exports = function() {
  var clayConfig = this;

  function syncGoalFields() {
    var goalMode = clayConfig.getItemByMessageKey("GOAL_MODE").get();
    var targetMl = clayConfig.getItemByMessageKey("TARGET_ML");
    var goalGlasses = clayConfig.getItemByMessageKey("GOAL_GLASSES");

    if (goalMode === "1") {
      targetMl.hide();
      goalGlasses.show();
    } else {
      targetMl.show();
      goalGlasses.hide();
    }
  }

  function syncReminderFields() {
    var enabled = clayConfig.getItemByMessageKey("REMINDERS_ENABLED").get();
    var details = clayConfig.getItemsByGroup("reminder-details");

    details.forEach(function(item) {
      if (enabled) {
        item.show();
      } else {
        item.hide();
      }
    });
    syncFollowUpFields();
  }

  function syncFollowUpFields() {
    var enabled = clayConfig.getItemByMessageKey("REMINDERS_ENABLED").get();
    var mode = clayConfig.getItemByMessageKey(
      "REMINDER_FOLLOW_UP_MODE").get();
    var details = clayConfig.getItemsByGroup("follow-up-details");
    var persistentDetails =
      clayConfig.getItemsByGroup("persistent-follow-up-details");

    details.forEach(function(item) {
      if (enabled && mode !== "0") {
        item.show();
      } else {
        item.hide();
      }
    });

    persistentDetails.forEach(function(item) {
      if (enabled && mode === "2") {
        item.show();
      } else {
        item.hide();
      }
    });
  }

  function syncButtonFields() {
    var buttonMode = clayConfig.getItemByMessageKey("BUTTON_MODE").get();
    var correctionButtons = clayConfig.getItemsByGroup("correction-buttons");
    var classicButtons = clayConfig.getItemsByGroup("classic-buttons");

    correctionButtons.forEach(function(item) {
      if (buttonMode === "1") {
        item.hide();
      } else {
        item.show();
      }
    });

    classicButtons.forEach(function(item) {
      if (buttonMode === "1") {
        item.show();
      } else {
        item.hide();
      }
    });
  }

  clayConfig.on(clayConfig.EVENTS.AFTER_BUILD, function() {
    var goalMode = clayConfig.getItemByMessageKey("GOAL_MODE");
    var reminders = clayConfig.getItemByMessageKey("REMINDERS_ENABLED");
    var followUpMode =
      clayConfig.getItemByMessageKey("REMINDER_FOLLOW_UP_MODE");
    var buttonMode = clayConfig.getItemByMessageKey("BUTTON_MODE");

    syncGoalFields();
    syncReminderFields();
    syncButtonFields();
    goalMode.on("change", syncGoalFields);
    reminders.on("change", syncReminderFields);
    followUpMode.on("change", syncFollowUpFields);
    buttonMode.on("change", syncButtonFields);
  });
};
