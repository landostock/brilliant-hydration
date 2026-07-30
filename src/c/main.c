// SPDX-License-Identifier: MPL-2.0

#include <pebble.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

#include "history.h"
#include "i18n.h"

#define DEFAULT_TARGET_ML 2000
#define DEFAULT_GLASS_ML 250
#define DEFAULT_SMALL_ML 150
#define DEFAULT_MEDIUM_ML 250
#define DEFAULT_LARGE_ML 500
#define DEFAULT_ADD_ML 250
#define DEFAULT_CORRECTION_ML 50
#define DEFAULT_GOAL_GLASSES 8
#define DEFAULT_REMINDER_START_MINUTES (8 * MINUTES_PER_HOUR)
#define DEFAULT_REMINDER_END_MINUTES (21 * MINUTES_PER_HOUR)
#define DEFAULT_REMINDER_MODE 1
#define DEFAULT_REMINDER_FOLLOW_UP_MODE 1
#define DEFAULT_REMINDER_FOLLOW_UP_MINUTES 30
#define DEFAULT_REMINDER_MAX_FOLLOW_UPS 3
#define DEFAULT_REMINDER_KEEP_OPEN true
#define DEFAULT_REMINDER_ESCALATE_HAPTIC true

#define MIN_TARGET_ML 250
#define MAX_TARGET_ML 10000
#define MIN_GLASS_ML 50
#define MAX_GLASS_ML 1000
#define MIN_BUTTON_ML 25
#define MAX_BUTTON_ML 3000
#define MAX_TOTAL_ML 99999

#define PERSIST_KEY_TOTAL_ML 1
#define PERSIST_KEY_DAY_KEY 2
#define PERSIST_KEY_PREVIOUS_DAY_ML 3
#define PERSIST_KEY_TARGET_ML 10
#define PERSIST_KEY_GLASS_ML 11
#define PERSIST_KEY_SMALL_ML 12
#define PERSIST_KEY_MEDIUM_ML 13
#define PERSIST_KEY_LARGE_ML 14
#define PERSIST_KEY_VIBRATION 15
#define PERSIST_KEY_DISPLAY_UNIT 16
#define PERSIST_KEY_REMINDERS_ENABLED 17
#define PERSIST_KEY_REMINDER_START_MINUTES 18
#define PERSIST_KEY_REMINDER_END_MINUTES 19
#define PERSIST_KEY_REMINDER_MODE 20
#define PERSIST_KEY_WAKEUP_ID 21
#define PERSIST_KEY_LAST_DRINK_TIME 22
#define PERSIST_KEY_LAST_REMINDER_TIME 23
#define PERSIST_KEY_GOAL_GLASSES 24
#define PERSIST_KEY_GOAL_MODE 25
#define PERSIST_KEY_LANGUAGE 26
#define PERSIST_KEY_DAY_TARGET_ML 27
#define PERSIST_KEY_ADD_ML 28
#define PERSIST_KEY_CORRECTION_ML 29
#define PERSIST_KEY_BUTTON_MODE 30
#define PERSIST_KEY_UPDATE_INTRO_VERSION 31
#define PERSIST_KEY_UNDO_DAY_KEY 32
#define PERSIST_KEY_UNDO_FROM_ML 33
#define PERSIST_KEY_UNDO_TO_ML 34
#define PERSIST_KEY_UNDO_LAST_DRINK_TIME 35
#define PERSIST_KEY_UNDO_STACK 36
#define PERSIST_KEY_OVER_GOAL_LAYER 37
#define PERSIST_KEY_DAY_REVISION 38
#define PERSIST_KEY_DAY_UPDATED_AT 39
#define PERSIST_KEY_SYNC_INITIALIZED 40
#define PERSIST_KEY_REMINDER_PENDING_SINCE 41
#define PERSIST_KEY_REMINDER_PENDING_DAY_KEY 42
#define PERSIST_KEY_REMINDER_FOLLOW_UP_COUNT 43
#define PERSIST_KEY_REMINDER_FOLLOW_UP_MODE 44
#define PERSIST_KEY_REMINDER_FOLLOW_UP_MINUTES 45
#define PERSIST_KEY_REMINDER_MAX_FOLLOW_UPS 46
#define PERSIST_KEY_REMINDER_KEEP_OPEN 47
#define PERSIST_KEY_REMINDER_ESCALATE_HAPTIC 48

#define ANIMATION_INTERVAL_MS 40
#define WATER_ANIMATION_FRAMES 15
#define WATER_RETARGET_ANIMATION_FRAMES 10
#define WATER_SMALL_ANIMATION_FRAMES 9
#define MESSAGE_FRAMES 34
#define GOAL_FRAMES 42
#define EFFECT_FRAMES 18
#define WATER_STRIP_WIDTH 2
#define RIGHT_LONG_PRESS_MS 700
#define RESET_COMBO_PRESS_MS 700
#define STATS_COMBO_PRESS_MS 700
#define STATS_SELECT_REPEAT_START_MS 420
#define STATS_SELECT_REPEAT_MS 160
#define QUICK_LAUNCH_CAPTURE_MS 300
#define UPDATE_INTRO_VERSION 1
#define UNDO_STACK_CAPACITY 8
#define REMINDER_WAKEUP_COOKIE 0x48594452
#define REMINDER_FOLLOW_UP_WAKEUP_COOKIE 0x48594655
#define REMINDER_BRIEF_DISMISS_MS 15000
#define REMINDER_QUIET_DISMISS_MS 100
#define SYNC_PROTOCOL_VERSION 1
#define SYNC_RETRY_MS 900
#define SYNC_RESTORE_SETTLE_MS 1800
#define SYNC_RESTORE_TIMEOUT_MS 3200
#define MIN_REMINDER_WINDOW_MINUTES (4 * MINUTES_PER_HOUR)
#define LAST_REMINDER_BEFORE_END_MINUTES 30

typedef enum {
  DISPLAY_UNIT_LITERS = 0,
  DISPLAY_UNIT_MILLILITERS = 1,
  DISPLAY_UNIT_GLASSES = 2,
} DisplayUnit;

typedef enum {
  REMINDER_MODE_GENTLE = 0,
  REMINDER_MODE_BALANCED = 1,
  REMINDER_MODE_ATTENTIVE = 2,
} ReminderMode;

typedef enum {
  REMINDER_FOLLOW_UP_OFF = 0,
  REMINDER_FOLLOW_UP_ONCE = 1,
  REMINDER_FOLLOW_UP_PERSISTENT = 2,
} ReminderFollowUpMode;

typedef enum {
  GOAL_MODE_MILLILITERS = 0,
  GOAL_MODE_GLASSES = 1,
} GoalMode;

typedef enum {
  BUTTON_MODE_CORRECTION = 0,
  BUTTON_MODE_CLASSIC = 1,
} ButtonMode;

typedef enum {
  STATS_VIEW_WEEK = 0,
  STATS_VIEW_MONTH = 1,
} StatsView;

typedef enum {
  SYNC_COMMAND_WATCH_HELLO = 1,
  SYNC_COMMAND_WATCH_DAY = 2,
  SYNC_COMMAND_WATCH_COMPLETE = 3,
  SYNC_COMMAND_PHONE_RESTORE_DAY = 10,
  SYNC_COMMAND_PHONE_RESTORE_COMPLETE = 11,
  SYNC_COMMAND_PHONE_REQUEST_SYNC = 12,
} SyncCommand;

typedef enum {
  SYNC_OUTBOX_IDLE = 0,
  SYNC_OUTBOX_HELLO = 1,
  SYNC_OUTBOX_DAY = 2,
  SYNC_OUTBOX_COMPLETE = 3,
} SyncOutboxState;

typedef struct {
  int date_key;
  int total_ml;
  int target_ml;
  int day_of_month;
  bool tracked;
  bool today;
} StatsSample;

typedef struct {
  int32_t day_key;
  int32_t from_ml;
  int32_t to_ml;
  int32_t previous_last_drink_time;
} UndoEntry;

typedef struct {
  int32_t count;
  UndoEntry entries[UNDO_STACK_CAPACITY];
} UndoStackStore;

typedef struct {
  GColor background;
  GColor water;
  GColor water_dark;
  GColor highlight;
  GColor text;
  GColor muted;
  GColor dim;
} Theme;

static Window *s_window;
static Layer *s_canvas_layer;
static Window *s_stats_window;
static Layer *s_stats_layer;
static GFont s_i18n_font_regular_18;
static GFont s_i18n_font_bold_18;
static GFont s_i18n_font_bold_22;
static GFont s_i18n_font_bold_28;
static GFont s_cjk_font_18;
static GFont s_cjk_font_22;
static GFont s_cjk_font_28;
static AppLanguage s_loaded_cjk_language = APP_LANGUAGE_AUTOMATIC;
static AppTimer *s_animation_timer;
static AppTimer *s_up_long_timer;
static AppTimer *s_select_long_timer;
static AppTimer *s_down_long_timer;
static AppTimer *s_reset_combo_timer;
static AppTimer *s_stats_combo_timer;
static AppTimer *s_stats_select_repeat_timer;
static AppTimer *s_reminder_exit_timer;
static AppTimer *s_quick_launch_timer;
static AppTimer *s_sync_retry_timer;
static AppTimer *s_sync_restore_timer;

static int s_total_ml = 0;
static int s_previous_day_ml = 0;
static int s_day_key = 0;
static int s_day_target_ml = DEFAULT_TARGET_ML;
static int s_day_revision = 1;
static int s_day_updated_at = 0;

static int s_target_ml = DEFAULT_TARGET_ML;
static int s_glass_ml = DEFAULT_GLASS_ML;
static int s_small_ml = DEFAULT_SMALL_ML;
static int s_medium_ml = DEFAULT_MEDIUM_ML;
static int s_large_ml = DEFAULT_LARGE_ML;
static int s_add_ml = DEFAULT_ADD_ML;
static int s_correction_ml = DEFAULT_CORRECTION_ML;
static bool s_vibration_enabled = true;
static int s_display_unit = DISPLAY_UNIT_LITERS;
static bool s_reminders_enabled = true;
static int s_reminder_start_minutes = DEFAULT_REMINDER_START_MINUTES;
static int s_reminder_end_minutes = DEFAULT_REMINDER_END_MINUTES;
static int s_reminder_mode = DEFAULT_REMINDER_MODE;
static int s_reminder_follow_up_mode = DEFAULT_REMINDER_FOLLOW_UP_MODE;
static int s_reminder_follow_up_minutes = DEFAULT_REMINDER_FOLLOW_UP_MINUTES;
static int s_reminder_max_follow_ups = DEFAULT_REMINDER_MAX_FOLLOW_UPS;
static bool s_reminder_keep_open = DEFAULT_REMINDER_KEEP_OPEN;
static bool s_reminder_escalate_haptic = DEFAULT_REMINDER_ESCALATE_HAPTIC;
static int s_goal_glasses = DEFAULT_GOAL_GLASSES;
static int s_goal_mode = GOAL_MODE_MILLILITERS;
static int s_button_mode = BUTTON_MODE_CORRECTION;
static int s_language = APP_LANGUAGE_AUTOMATIC;
static bool s_over_goal_layer_enabled = true;
static WakeupId s_wakeup_id = -1;
static time_t s_last_drink_time = 0;
static time_t s_last_reminder_time = 0;
static time_t s_reminder_pending_since = 0;
static int s_reminder_pending_day_key = 0;
static int s_reminder_follow_up_count = 0;
static UndoEntry s_undo_stack[UNDO_STACK_CAPACITY];
static int s_undo_count = 0;

static int s_visual_ml = 0;
static int s_animation_from_ml = 0;
static int s_animation_to_ml = 0;
static int s_animation_frame = 0;
static int s_animation_total_frames = WATER_ANIMATION_FRAMES;
static bool s_is_animating = false;
static bool s_up_is_down = false;
static bool s_select_is_down = false;
static bool s_down_is_down = false;
static bool s_up_long_fired = false;
static bool s_select_long_fired = false;
static bool s_down_long_fired = false;
static bool s_reset_combo_active = false;
static bool s_reset_combo_fired = false;
static bool s_stats_combo_active = false;
static bool s_stats_combo_fired = false;
static bool s_stats_up_pressed = false;
static bool s_stats_down_pressed = false;
static bool s_stats_select_is_down = false;
static bool s_stats_focus_active = false;
static int s_stats_focus_index = -1;
static bool s_launched_by_reminder = false;
static bool s_reminder_prompt_active = false;
static bool s_update_intro_active = false;
static uint8_t s_quick_launch_guard_mask = 0;
static uint8_t s_quick_launch_captured_mask = 0;
static bool s_back_is_down = false;
static int s_wave_phase = 0;
static int s_message_frames = 0;
static bool s_amount_message_is_delta = false;
static int s_amount_message_delta_ml = 0;
static int s_goal_frames = 0;
static int s_effect_frames = 0;
static StatsView s_stats_view = STATS_VIEW_WEEK;
static HydrationHistoryDay s_sync_days[HYDRATION_HISTORY_CAPACITY];
static int s_sync_day_count = 0;
static int s_sync_day_index = 0;
static SyncOutboxState s_sync_outbox_state = SYNC_OUTBOX_IDLE;
static bool s_phone_ready = false;
static bool s_sync_active = false;
static bool s_sync_resync_needed = false;
static bool s_restore_needed = false;
static bool s_restore_hello_sent = false;

static char s_primary_text[64];
static char s_secondary_text[96];
static char s_message_text[48];
static char s_reminder_text[48];
static char s_reminder_status_text[48];

static bool language_uses_roboto(AppLanguage language) {
  return language == APP_LANGUAGE_UKRAINIAN ||
         language == APP_LANGUAGE_RUSSIAN ||
         language == APP_LANGUAGE_ESPERANTO;
}

static bool language_uses_cjk(AppLanguage language) {
  return language == APP_LANGUAGE_CHINESE_SIMPLIFIED ||
         language == APP_LANGUAGE_CHINESE_TRADITIONAL;
}

static void unload_roboto_fonts(void) {
  if (s_i18n_font_regular_18) {
    fonts_unload_custom_font(s_i18n_font_regular_18);
    s_i18n_font_regular_18 = NULL;
  }
  if (s_i18n_font_bold_18) {
    fonts_unload_custom_font(s_i18n_font_bold_18);
    s_i18n_font_bold_18 = NULL;
  }
  if (s_i18n_font_bold_22) {
    fonts_unload_custom_font(s_i18n_font_bold_22);
    s_i18n_font_bold_22 = NULL;
  }
  if (s_i18n_font_bold_28) {
    fonts_unload_custom_font(s_i18n_font_bold_28);
    s_i18n_font_bold_28 = NULL;
  }
}

static void unload_cjk_fonts(void) {
  if (s_cjk_font_18) {
    fonts_unload_custom_font(s_cjk_font_18);
    s_cjk_font_18 = NULL;
  }
  if (s_cjk_font_22) {
    fonts_unload_custom_font(s_cjk_font_22);
    s_cjk_font_22 = NULL;
  }
  if (s_cjk_font_28) {
    fonts_unload_custom_font(s_cjk_font_28);
    s_cjk_font_28 = NULL;
  }
  s_loaded_cjk_language = APP_LANGUAGE_AUTOMATIC;
}

static void load_roboto_fonts(void) {
  if (!s_i18n_font_regular_18) {
    s_i18n_font_regular_18 = fonts_load_custom_font(
      resource_get_handle(RESOURCE_ID_FONT_ROBOTO_I18N_REGULAR_18));
  }
  if (!s_i18n_font_bold_18) {
    s_i18n_font_bold_18 = fonts_load_custom_font(
      resource_get_handle(RESOURCE_ID_FONT_ROBOTO_I18N_BOLD_18));
  }
  if (!s_i18n_font_bold_22) {
    s_i18n_font_bold_22 = fonts_load_custom_font(
      resource_get_handle(RESOURCE_ID_FONT_ROBOTO_I18N_BOLD_22));
  }
  if (!s_i18n_font_bold_28) {
    s_i18n_font_bold_28 = fonts_load_custom_font(
      resource_get_handle(RESOURCE_ID_FONT_ROBOTO_I18N_BOLD_28));
  }
}

static void load_cjk_fonts(AppLanguage language) {
  if (s_loaded_cjk_language == language &&
      s_cjk_font_18 && s_cjk_font_22 && s_cjk_font_28) {
    return;
  }

  unload_cjk_fonts();
  const bool simplified = language == APP_LANGUAGE_CHINESE_SIMPLIFIED;
  const uint32_t resource_18 = simplified
    ? RESOURCE_ID_FONT_CJK_SIMPLIFIED_18
    : RESOURCE_ID_FONT_CJK_TRADITIONAL_18;
  const uint32_t resource_22 = simplified
    ? RESOURCE_ID_FONT_CJK_SIMPLIFIED_22
    : RESOURCE_ID_FONT_CJK_TRADITIONAL_22;
  const uint32_t resource_28 = simplified
    ? RESOURCE_ID_FONT_CJK_SIMPLIFIED_28
    : RESOURCE_ID_FONT_CJK_TRADITIONAL_28;

  s_cjk_font_18 = fonts_load_custom_font(resource_get_handle(resource_18));
  s_cjk_font_22 = fonts_load_custom_font(resource_get_handle(resource_22));
  s_cjk_font_28 = fonts_load_custom_font(resource_get_handle(resource_28));
  s_loaded_cjk_language = language;
}

static void unload_embedded_fonts(void) {
  unload_roboto_fonts();
  unload_cjk_fonts();
}

static void sync_embedded_fonts(void) {
  const AppLanguage language = app_i18n_resolved_language();
  if (language_uses_roboto(language)) {
    unload_cjk_fonts();
    load_roboto_fonts();
  } else if (language_uses_cjk(language)) {
    unload_roboto_fonts();
    load_cjk_fonts(language);
  } else {
    unload_embedded_fonts();
  }
}

static GFont ui_font_regular_18(void) {
  const AppLanguage language = app_i18n_resolved_language();
  if (language_uses_cjk(language) && s_cjk_font_18) {
    return s_cjk_font_18;
  }
  if (language_uses_roboto(language) && s_i18n_font_regular_18) {
    return s_i18n_font_regular_18;
  }
  return fonts_get_system_font(FONT_KEY_GOTHIC_18);
}

static GFont ui_font_bold_18(void) {
  const AppLanguage language = app_i18n_resolved_language();
  if (language_uses_cjk(language) && s_cjk_font_18) {
    return s_cjk_font_18;
  }
  if (language_uses_roboto(language) && s_i18n_font_bold_18) {
    return s_i18n_font_bold_18;
  }
  return fonts_get_system_font(FONT_KEY_GOTHIC_18_BOLD);
}

static GFont ui_font_bold_24(void) {
  const AppLanguage language = app_i18n_resolved_language();
  if (language_uses_cjk(language) && s_cjk_font_22) {
    return s_cjk_font_22;
  }
  if (language_uses_roboto(language) && s_i18n_font_bold_22) {
    return s_i18n_font_bold_22;
  }
  return fonts_get_system_font(FONT_KEY_GOTHIC_24_BOLD);
}

static GFont ui_font_goal(void) {
  const AppLanguage language = app_i18n_resolved_language();
  if (language_uses_cjk(language) && s_cjk_font_22) {
    return s_cjk_font_22;
  }
  if (language_uses_roboto(language) && s_i18n_font_bold_18) {
    return s_i18n_font_bold_18;
  }
  return fonts_get_system_font(FONT_KEY_GOTHIC_24_BOLD);
}

static GFont ui_font_primary(void) {
  const AppLanguage language = app_i18n_resolved_language();
  if (language_uses_cjk(language) && s_cjk_font_28) {
    return s_cjk_font_28;
  }
  if (language_uses_roboto(language)) {
    if (s_display_unit == DISPLAY_UNIT_GLASSES && s_i18n_font_bold_22) {
      return s_i18n_font_bold_22;
    }
    if (s_i18n_font_bold_28) {
      return s_i18n_font_bold_28;
    }
  }

  return fonts_get_system_font(FONT_KEY_GOTHIC_28_BOLD);
}

static int clamp_int(int value, int min_value, int max_value) {
  if (value < min_value) {
    return min_value;
  }

  if (value > max_value) {
    return max_value;
  }

  return value;
}

static int max_int(int first, int second) {
  return first > second ? first : second;
}

static int min_int(int first, int second) {
  return first < second ? first : second;
}

static Theme theme(void) {
#ifdef PBL_COLOR
  return (Theme) {
    .background = GColorBlack,
    .water = GColorBlue,
    .water_dark = GColorDukeBlue,
    .highlight = GColorCyan,
    .text = GColorWhite,
    .muted = GColorLightGray,
    .dim = GColorDarkGray,
  };
#else
  return (Theme) {
    .background = GColorBlack,
    .water = GColorWhite,
    .water_dark = GColorWhite,
    .highlight = GColorWhite,
    .text = GColorWhite,
    .muted = GColorWhite,
    .dim = GColorWhite,
  };
#endif
}

static void mark_dirty(void) {
  if (s_canvas_layer) {
    layer_mark_dirty(s_canvas_layer);
  }
  if (s_stats_layer) {
    layer_mark_dirty(s_stats_layer);
  }
}

static int date_key_for_time(const struct tm *tick_time) {
  return (tick_time->tm_year + 1900) * 10000 +
         (tick_time->tm_mon + 1) * 100 +
         tick_time->tm_mday;
}

static int current_date_key(void) {
  time_t now = time(NULL);
  struct tm *tick_time = localtime(&now);

  if (!tick_time) {
    return 0;
  }

  return date_key_for_time(tick_time);
}

static void request_phone_sync(void);
static void update_reminder_glance(void);

static void save_progress(void) {
  persist_write_int(PERSIST_KEY_TOTAL_ML, s_total_ml);
  persist_write_int(PERSIST_KEY_DAY_KEY, s_day_key);
  persist_write_int(PERSIST_KEY_PREVIOUS_DAY_ML, s_previous_day_ml);
  persist_write_int(PERSIST_KEY_DAY_TARGET_ML, s_day_target_ml);
  persist_write_int(PERSIST_KEY_DAY_REVISION, s_day_revision);
  persist_write_int(PERSIST_KEY_DAY_UPDATED_AT, s_day_updated_at);

  if (s_day_key > 0) {
    hydration_history_store(s_day_key, s_total_ml, s_day_target_ml,
                            s_day_revision, s_day_updated_at);
  }
}

static void mark_day_changed(void) {
  if (s_day_revision < INT32_MAX) {
    s_day_revision++;
  }
  s_day_updated_at = (int32_t)time(NULL);
}

static void save_reminder_state(void) {
  persist_write_int(PERSIST_KEY_WAKEUP_ID, s_wakeup_id);
  persist_write_int(PERSIST_KEY_LAST_DRINK_TIME, (int32_t)s_last_drink_time);
  persist_write_int(PERSIST_KEY_LAST_REMINDER_TIME, (int32_t)s_last_reminder_time);
  persist_write_int(PERSIST_KEY_REMINDER_PENDING_SINCE,
                    (int32_t)s_reminder_pending_since);
  persist_write_int(PERSIST_KEY_REMINDER_PENDING_DAY_KEY,
                    s_reminder_pending_day_key);
  persist_write_int(PERSIST_KEY_REMINDER_FOLLOW_UP_COUNT,
                    s_reminder_follow_up_count);
}

static bool reminder_is_pending(void) {
  return s_reminder_pending_since > 0 &&
         s_reminder_pending_day_key == s_day_key;
}

static void clear_pending_reminder(void) {
  s_reminder_pending_since = 0;
  s_reminder_pending_day_key = 0;
  s_reminder_follow_up_count = 0;
  s_reminder_prompt_active = false;
  save_reminder_state();
  update_reminder_glance();
}

static void delete_legacy_undo_snapshot(void) {
  persist_delete(PERSIST_KEY_UNDO_DAY_KEY);
  persist_delete(PERSIST_KEY_UNDO_FROM_ML);
  persist_delete(PERSIST_KEY_UNDO_TO_ML);
  persist_delete(PERSIST_KEY_UNDO_LAST_DRINK_TIME);
}

static bool undo_entry_is_valid(const UndoEntry *entry) {
  return entry &&
         entry->day_key == s_day_key &&
         entry->from_ml >= 0 && entry->from_ml <= MAX_TOTAL_ML &&
         entry->to_ml >= 0 && entry->to_ml <= MAX_TOTAL_ML &&
         entry->from_ml != entry->to_ml;
}

static void save_undo_snapshot(void) {
  delete_legacy_undo_snapshot();

  if (s_undo_count <= 0) {
    persist_delete(PERSIST_KEY_UNDO_STACK);
    return;
  }

  UndoStackStore store = {
    .count = s_undo_count,
  };
  memcpy(store.entries, s_undo_stack,
         sizeof(UndoEntry) * clamp_int(s_undo_count, 0, UNDO_STACK_CAPACITY));
  persist_write_data(PERSIST_KEY_UNDO_STACK, &store, sizeof(store));
}

static void clear_undo_snapshot(void) {
  memset(s_undo_stack, 0, sizeof(s_undo_stack));
  s_undo_count = 0;
  save_undo_snapshot();
}

static void remember_undo_snapshot(int from_ml, int to_ml,
                                   time_t previous_last_drink_time) {
  if (from_ml == to_ml) {
    return;
  }

  if (s_undo_count >= UNDO_STACK_CAPACITY) {
    memmove(&s_undo_stack[0], &s_undo_stack[1],
            sizeof(UndoEntry) * (UNDO_STACK_CAPACITY - 1));
    s_undo_count = UNDO_STACK_CAPACITY - 1;
  }

  s_undo_stack[s_undo_count++] = (UndoEntry) {
    .day_key = s_day_key,
    .from_ml = clamp_int(from_ml, 0, MAX_TOTAL_ML),
    .to_ml = clamp_int(to_ml, 0, MAX_TOTAL_ML),
    .previous_last_drink_time = (int32_t)previous_last_drink_time,
  };
  save_undo_snapshot();
}

static void load_undo_snapshot(void) {
  memset(s_undo_stack, 0, sizeof(s_undo_stack));
  s_undo_count = 0;

  UndoStackStore store;
  if (persist_get_size(PERSIST_KEY_UNDO_STACK) == (int)sizeof(store) &&
      persist_read_data(PERSIST_KEY_UNDO_STACK, &store, sizeof(store)) ==
        (int)sizeof(store)) {
    const int count = clamp_int(store.count, 0, UNDO_STACK_CAPACITY);
    for (int index = 0; index < count; index++) {
      if (undo_entry_is_valid(&store.entries[index])) {
        s_undo_stack[s_undo_count++] = store.entries[index];
      }
    }
    save_undo_snapshot();
    return;
  }

  UndoEntry legacy = {
    .day_key = persist_exists(PERSIST_KEY_UNDO_DAY_KEY)
      ? persist_read_int(PERSIST_KEY_UNDO_DAY_KEY)
      : 0,
    .from_ml = persist_exists(PERSIST_KEY_UNDO_FROM_ML)
      ? persist_read_int(PERSIST_KEY_UNDO_FROM_ML)
      : -1,
    .to_ml = persist_exists(PERSIST_KEY_UNDO_TO_ML)
      ? persist_read_int(PERSIST_KEY_UNDO_TO_ML)
      : -1,
    .previous_last_drink_time = persist_exists(PERSIST_KEY_UNDO_LAST_DRINK_TIME)
      ? persist_read_int(PERSIST_KEY_UNDO_LAST_DRINK_TIME)
      : 0,
  };

  if (undo_entry_is_valid(&legacy)) {
    s_undo_stack[s_undo_count++] = legacy;
  }
  save_undo_snapshot();
}

static void save_settings(void) {
  persist_write_int(PERSIST_KEY_TARGET_ML, s_target_ml);
  persist_write_int(PERSIST_KEY_GLASS_ML, s_glass_ml);
  persist_write_int(PERSIST_KEY_SMALL_ML, s_small_ml);
  persist_write_int(PERSIST_KEY_MEDIUM_ML, s_medium_ml);
  persist_write_int(PERSIST_KEY_LARGE_ML, s_large_ml);
  persist_write_int(PERSIST_KEY_ADD_ML, s_add_ml);
  persist_write_int(PERSIST_KEY_CORRECTION_ML, s_correction_ml);
  persist_write_int(PERSIST_KEY_BUTTON_MODE, s_button_mode);
  persist_write_int(PERSIST_KEY_VIBRATION, s_vibration_enabled ? 1 : 0);
  persist_write_int(PERSIST_KEY_DISPLAY_UNIT, s_display_unit);
  persist_write_int(PERSIST_KEY_REMINDERS_ENABLED, s_reminders_enabled ? 1 : 0);
  persist_write_int(PERSIST_KEY_REMINDER_START_MINUTES, s_reminder_start_minutes);
  persist_write_int(PERSIST_KEY_REMINDER_END_MINUTES, s_reminder_end_minutes);
  persist_write_int(PERSIST_KEY_REMINDER_MODE, s_reminder_mode);
  persist_write_int(PERSIST_KEY_REMINDER_FOLLOW_UP_MODE,
                    s_reminder_follow_up_mode);
  persist_write_int(PERSIST_KEY_REMINDER_FOLLOW_UP_MINUTES,
                    s_reminder_follow_up_minutes);
  persist_write_int(PERSIST_KEY_REMINDER_MAX_FOLLOW_UPS,
                    s_reminder_max_follow_ups);
  persist_write_int(PERSIST_KEY_REMINDER_KEEP_OPEN,
                    s_reminder_keep_open ? 1 : 0);
  persist_write_int(PERSIST_KEY_REMINDER_ESCALATE_HAPTIC,
                    s_reminder_escalate_haptic ? 1 : 0);
  persist_write_int(PERSIST_KEY_GOAL_GLASSES, s_goal_glasses);
  persist_write_int(PERSIST_KEY_GOAL_MODE, s_goal_mode);
  persist_write_int(PERSIST_KEY_LANGUAGE, s_language);
  persist_write_int(PERSIST_KEY_OVER_GOAL_LAYER, s_over_goal_layer_enabled ? 1 : 0);
}

static void sanitize_settings(void) {
  s_target_ml = clamp_int(s_target_ml, MIN_TARGET_ML, MAX_TARGET_ML);
  s_glass_ml = clamp_int(s_glass_ml, MIN_GLASS_ML, MAX_GLASS_ML);
  s_small_ml = clamp_int(s_small_ml, MIN_BUTTON_ML, MAX_BUTTON_ML);
  s_medium_ml = clamp_int(s_medium_ml, MIN_BUTTON_ML, MAX_BUTTON_ML);
  s_large_ml = clamp_int(s_large_ml, MIN_BUTTON_ML, MAX_BUTTON_ML);
  s_add_ml = clamp_int(s_add_ml, MIN_BUTTON_ML, MAX_BUTTON_ML);
  s_correction_ml = clamp_int(s_correction_ml, MIN_BUTTON_ML, MAX_BUTTON_ML);

  if (s_button_mode < (int)BUTTON_MODE_CORRECTION ||
      s_button_mode > (int)BUTTON_MODE_CLASSIC) {
    s_button_mode = BUTTON_MODE_CORRECTION;
  }

  if (s_display_unit < (int)DISPLAY_UNIT_LITERS || s_display_unit > (int)DISPLAY_UNIT_GLASSES) {
    s_display_unit = DISPLAY_UNIT_LITERS;
  }

  s_goal_glasses = clamp_int(s_goal_glasses, 1, 40);
  if (s_goal_mode < (int)GOAL_MODE_MILLILITERS || s_goal_mode > (int)GOAL_MODE_GLASSES) {
    s_goal_mode = GOAL_MODE_MILLILITERS;
  }

  if (!app_i18n_is_supported_preference(s_language)) {
    s_language = APP_LANGUAGE_AUTOMATIC;
  }
  app_i18n_set_preference(s_language);

  s_reminder_start_minutes = clamp_int(s_reminder_start_minutes, 0, MINUTES_PER_DAY - 1);
  s_reminder_end_minutes = clamp_int(s_reminder_end_minutes, 0, MINUTES_PER_DAY - 1);
  if (s_reminder_end_minutes - s_reminder_start_minutes < MIN_REMINDER_WINDOW_MINUTES) {
    s_reminder_start_minutes = DEFAULT_REMINDER_START_MINUTES;
    s_reminder_end_minutes = DEFAULT_REMINDER_END_MINUTES;
  }

  if (s_reminder_mode < (int)REMINDER_MODE_GENTLE ||
      s_reminder_mode > (int)REMINDER_MODE_ATTENTIVE) {
    s_reminder_mode = DEFAULT_REMINDER_MODE;
  }

  if (s_reminder_follow_up_mode < (int)REMINDER_FOLLOW_UP_OFF ||
      s_reminder_follow_up_mode > (int)REMINDER_FOLLOW_UP_PERSISTENT) {
    s_reminder_follow_up_mode = DEFAULT_REMINDER_FOLLOW_UP_MODE;
  }
  s_reminder_follow_up_minutes =
    clamp_int(s_reminder_follow_up_minutes, 10, 60);
  s_reminder_max_follow_ups =
    clamp_int(s_reminder_max_follow_ups, 1, 4);

  if (s_goal_mode == GOAL_MODE_GLASSES) {
    s_target_ml = clamp_int(s_goal_glasses * s_glass_ml, MIN_TARGET_ML, MAX_TARGET_ML);
  }
}

static void reset_if_new_day(void) {
  const int today_key = current_date_key();

  if (today_key == 0) {
    return;
  }

  if (s_day_key == 0) {
    s_day_key = today_key;
    s_day_target_ml = s_target_ml;
    save_progress();
    return;
  }

  if (s_day_key != today_key) {
    const int yesterday_key = hydration_date_key_for_offset(-1);
    s_previous_day_ml = s_day_key == yesterday_key ? s_total_ml : 0;

    for (int offset = -HYDRATION_HISTORY_CAPACITY; offset < 0; offset++) {
      const int date_key = hydration_date_key_for_offset(offset);
      if (date_key >= s_day_key && date_key < today_key) {
        hydration_history_store(date_key,
                                date_key == s_day_key ? s_total_ml : 0,
                                s_day_target_ml,
                                date_key == s_day_key ? s_day_revision : 1,
                                date_key == s_day_key ? s_day_updated_at : 0);
      }
    }

    s_total_ml = 0;
    s_day_key = today_key;
    s_day_target_ml = s_target_ml;
    s_day_revision = 1;
    s_day_updated_at = 0;
    s_visual_ml = 0;
    s_last_drink_time = 0;
    s_reminder_pending_since = 0;
    s_reminder_pending_day_key = 0;
    s_reminder_follow_up_count = 0;
    s_reminder_prompt_active = false;
    clear_undo_snapshot();
    save_progress();
    save_reminder_state();
    request_phone_sync();
  }
}

static void load_state(void) {
  bool has_day_target = false;
  const bool had_persisted_hydration =
    persist_exists(PERSIST_KEY_TOTAL_ML) ||
    persist_exists(PERSIST_KEY_DAY_KEY) ||
    persist_exists(PERSIST_KEY_PREVIOUS_DAY_ML);
  const bool has_add_ml = persist_exists(PERSIST_KEY_ADD_ML);
  const bool has_correction_ml = persist_exists(PERSIST_KEY_CORRECTION_ML);
  const bool has_button_mode = persist_exists(PERSIST_KEY_BUTTON_MODE);
  const bool legacy_install = !has_button_mode &&
    (persist_exists(PERSIST_KEY_TOTAL_ML) ||
     persist_exists(PERSIST_KEY_SMALL_ML) ||
     persist_exists(PERSIST_KEY_MEDIUM_ML) ||
     persist_exists(PERSIST_KEY_LARGE_ML));

  if (persist_exists(PERSIST_KEY_TOTAL_ML)) {
    s_total_ml = persist_read_int(PERSIST_KEY_TOTAL_ML);
  }

  if (persist_exists(PERSIST_KEY_DAY_KEY)) {
    s_day_key = persist_read_int(PERSIST_KEY_DAY_KEY);
  }

  if (persist_exists(PERSIST_KEY_PREVIOUS_DAY_ML)) {
    s_previous_day_ml = persist_read_int(PERSIST_KEY_PREVIOUS_DAY_ML);
  }

  if (persist_exists(PERSIST_KEY_TARGET_ML)) {
    s_target_ml = persist_read_int(PERSIST_KEY_TARGET_ML);
  }

  if (persist_exists(PERSIST_KEY_GLASS_ML)) {
    s_glass_ml = persist_read_int(PERSIST_KEY_GLASS_ML);
  }

  if (persist_exists(PERSIST_KEY_SMALL_ML)) {
    s_small_ml = persist_read_int(PERSIST_KEY_SMALL_ML);
  }

  if (persist_exists(PERSIST_KEY_MEDIUM_ML)) {
    s_medium_ml = persist_read_int(PERSIST_KEY_MEDIUM_ML);
  }

  if (persist_exists(PERSIST_KEY_LARGE_ML)) {
    s_large_ml = persist_read_int(PERSIST_KEY_LARGE_ML);
  }

  if (persist_exists(PERSIST_KEY_VIBRATION)) {
    s_vibration_enabled = persist_read_int(PERSIST_KEY_VIBRATION) != 0;
  }

  if (persist_exists(PERSIST_KEY_DISPLAY_UNIT)) {
    s_display_unit = persist_read_int(PERSIST_KEY_DISPLAY_UNIT);
  }

  if (persist_exists(PERSIST_KEY_REMINDERS_ENABLED)) {
    s_reminders_enabled = persist_read_int(PERSIST_KEY_REMINDERS_ENABLED) != 0;
  }

  if (persist_exists(PERSIST_KEY_REMINDER_START_MINUTES)) {
    s_reminder_start_minutes = persist_read_int(PERSIST_KEY_REMINDER_START_MINUTES);
  }

  if (persist_exists(PERSIST_KEY_REMINDER_END_MINUTES)) {
    s_reminder_end_minutes = persist_read_int(PERSIST_KEY_REMINDER_END_MINUTES);
  }

  if (persist_exists(PERSIST_KEY_REMINDER_MODE)) {
    s_reminder_mode = persist_read_int(PERSIST_KEY_REMINDER_MODE);
  }

  if (persist_exists(PERSIST_KEY_REMINDER_FOLLOW_UP_MODE)) {
    s_reminder_follow_up_mode =
      persist_read_int(PERSIST_KEY_REMINDER_FOLLOW_UP_MODE);
  }

  if (persist_exists(PERSIST_KEY_REMINDER_FOLLOW_UP_MINUTES)) {
    s_reminder_follow_up_minutes =
      persist_read_int(PERSIST_KEY_REMINDER_FOLLOW_UP_MINUTES);
  }

  if (persist_exists(PERSIST_KEY_REMINDER_MAX_FOLLOW_UPS)) {
    s_reminder_max_follow_ups =
      persist_read_int(PERSIST_KEY_REMINDER_MAX_FOLLOW_UPS);
  }

  if (persist_exists(PERSIST_KEY_REMINDER_KEEP_OPEN)) {
    s_reminder_keep_open =
      persist_read_int(PERSIST_KEY_REMINDER_KEEP_OPEN) != 0;
  }

  if (persist_exists(PERSIST_KEY_REMINDER_ESCALATE_HAPTIC)) {
    s_reminder_escalate_haptic =
      persist_read_int(PERSIST_KEY_REMINDER_ESCALATE_HAPTIC) != 0;
  }

  if (persist_exists(PERSIST_KEY_WAKEUP_ID)) {
    s_wakeup_id = persist_read_int(PERSIST_KEY_WAKEUP_ID);
  }

  if (persist_exists(PERSIST_KEY_LAST_DRINK_TIME)) {
    s_last_drink_time = (time_t)persist_read_int(PERSIST_KEY_LAST_DRINK_TIME);
  }

  if (persist_exists(PERSIST_KEY_LAST_REMINDER_TIME)) {
    s_last_reminder_time = (time_t)persist_read_int(PERSIST_KEY_LAST_REMINDER_TIME);
  }

  if (persist_exists(PERSIST_KEY_REMINDER_PENDING_SINCE)) {
    s_reminder_pending_since =
      (time_t)persist_read_int(PERSIST_KEY_REMINDER_PENDING_SINCE);
  }

  if (persist_exists(PERSIST_KEY_REMINDER_PENDING_DAY_KEY)) {
    s_reminder_pending_day_key =
      persist_read_int(PERSIST_KEY_REMINDER_PENDING_DAY_KEY);
  }

  if (persist_exists(PERSIST_KEY_REMINDER_FOLLOW_UP_COUNT)) {
    s_reminder_follow_up_count =
      persist_read_int(PERSIST_KEY_REMINDER_FOLLOW_UP_COUNT);
  }

  if (persist_exists(PERSIST_KEY_GOAL_GLASSES)) {
    s_goal_glasses = persist_read_int(PERSIST_KEY_GOAL_GLASSES);
  }

  if (persist_exists(PERSIST_KEY_GOAL_MODE)) {
    s_goal_mode = persist_read_int(PERSIST_KEY_GOAL_MODE);
  }

  if (persist_exists(PERSIST_KEY_LANGUAGE)) {
    s_language = persist_read_int(PERSIST_KEY_LANGUAGE);
  }

  if (persist_exists(PERSIST_KEY_OVER_GOAL_LAYER)) {
    s_over_goal_layer_enabled = persist_read_int(PERSIST_KEY_OVER_GOAL_LAYER) != 0;
  }

  if (persist_exists(PERSIST_KEY_DAY_TARGET_ML)) {
    s_day_target_ml = persist_read_int(PERSIST_KEY_DAY_TARGET_ML);
    has_day_target = true;
  }

  if (persist_exists(PERSIST_KEY_DAY_REVISION)) {
    s_day_revision = persist_read_int(PERSIST_KEY_DAY_REVISION);
  }

  if (persist_exists(PERSIST_KEY_DAY_UPDATED_AT)) {
    s_day_updated_at = persist_read_int(PERSIST_KEY_DAY_UPDATED_AT);
  }

  if (has_add_ml) {
    s_add_ml = persist_read_int(PERSIST_KEY_ADD_ML);
  }

  if (has_correction_ml) {
    s_correction_ml = persist_read_int(PERSIST_KEY_CORRECTION_ML);
  }

  if (has_button_mode) {
    s_button_mode = persist_read_int(PERSIST_KEY_BUTTON_MODE);
  }

  if (!has_add_ml) {
    s_add_ml = s_medium_ml;
  }
  if (!has_correction_ml) {
    s_correction_ml = min_int(DEFAULT_CORRECTION_ML, s_small_ml);
  }
  if (!has_button_mode && legacy_install) {
    s_button_mode = BUTTON_MODE_CLASSIC;
  }
  if (legacy_install &&
      (!persist_exists(PERSIST_KEY_UPDATE_INTRO_VERSION) ||
       persist_read_int(PERSIST_KEY_UPDATE_INTRO_VERSION) < UPDATE_INTRO_VERSION)) {
    s_update_intro_active = true;
  }

  sanitize_settings();
  s_total_ml = clamp_int(s_total_ml, 0, MAX_TOTAL_ML);
  s_previous_day_ml = clamp_int(s_previous_day_ml, 0, MAX_TOTAL_ML);
  s_day_revision = max_int(1, s_day_revision);
  s_day_updated_at = max_int(0, s_day_updated_at);
  s_reminder_pending_since = max_int(0, (int)s_reminder_pending_since);
  s_reminder_follow_up_count =
    clamp_int(s_reminder_follow_up_count, 0, 4);
  if (!has_day_target || s_day_target_ml < MIN_TARGET_ML ||
      s_day_target_ml > MAX_TARGET_ML) {
    s_day_target_ml = s_target_ml;
  }

  hydration_history_load();
  const bool had_history = hydration_history_has_entries();
  if (!had_history &&
      persist_exists(PERSIST_KEY_PREVIOUS_DAY_ML) &&
      s_day_key == current_date_key()) {
    hydration_history_store(hydration_date_key_for_offset(-1),
                            s_previous_day_ml, s_day_target_ml, 1, 0);
  }

  s_restore_needed = !persist_exists(PERSIST_KEY_SYNC_INITIALIZED) &&
    !had_persisted_hydration && !had_history;
  if (!s_restore_needed) {
    persist_write_int(PERSIST_KEY_SYNC_INITIALIZED, SYNC_PROTOCOL_VERSION);
  }

  reset_if_new_day();
  load_undo_snapshot();
  s_visual_ml = s_total_ml;
}

static bool should_vibrate(void) {
  return s_vibration_enabled && !quiet_time_is_active();
}

static void play_haptic_pattern(const uint32_t *segments, uint32_t segment_count) {
  if (!should_vibrate()) {
    return;
  }

  vibes_cancel();
  vibes_enqueue_custom_pattern((VibePattern) {
    .durations = segments,
    .num_segments = segment_count,
  });
}

static void play_fill_haptic(int amount_ml) {
  static const uint32_t small_fill[] = { 18 };
  static const uint32_t medium_fill[] = { 14, 58, 21 };
  static const uint32_t large_fill[] = { 12, 48, 16, 43, 23 };

  if (amount_ml <= (s_glass_ml * 3) / 4) {
    play_haptic_pattern(small_fill, ARRAY_LENGTH(small_fill));
  } else if (amount_ml <= (s_glass_ml * 3) / 2) {
    play_haptic_pattern(medium_fill, ARRAY_LENGTH(medium_fill));
  } else {
    play_haptic_pattern(large_fill, ARRAY_LENGTH(large_fill));
  }
}

static void play_drain_haptic(void) {
  static const uint32_t drain[] = { 22, 43, 15, 50, 9 };
  play_haptic_pattern(drain, ARRAY_LENGTH(drain));
}

static void play_goal_haptic(void) {
  static const uint32_t full_wave[] = { 15, 45, 21, 39, 29 };
  play_haptic_pattern(full_wave, ARRAY_LENGTH(full_wave));
}

static void play_reminder_haptic(int follow_up_number) {
  static const uint32_t two_drops[] = { 15, 130, 17 };
  static const uint32_t three_drops[] = { 17, 90, 18, 90, 20 };
  static const uint32_t four_drops[] = { 20, 68, 21, 68, 23, 68, 27 };

  if (!s_reminder_escalate_haptic || follow_up_number <= 0) {
    play_haptic_pattern(two_drops, ARRAY_LENGTH(two_drops));
  } else if (follow_up_number == 1) {
    play_haptic_pattern(three_drops, ARRAY_LENGTH(three_drops));
  } else {
    play_haptic_pattern(four_drops, ARRAY_LENGTH(four_drops));
  }
}

static void play_boundary_haptic(void) {
  static const uint32_t boundary[] = { 12 };
  play_haptic_pattern(boundary, ARRAY_LENGTH(boundary));
}

static void play_stats_focus_haptic(void) {
  static const uint32_t tick[] = { 8 };
  play_haptic_pattern(tick, ARRAY_LENGTH(tick));
}

static time_t local_timestamp_for_day_minute(time_t now, int day_offset,
                                             int minute_of_day) {
  struct tm *local = localtime(&now);
  if (!local) {
    return 0;
  }

  struct tm target = *local;
  target.tm_mday += day_offset;
  target.tm_hour = minute_of_day / MINUTES_PER_HOUR;
  target.tm_min = minute_of_day % MINUTES_PER_HOUR;
  target.tm_sec = 0;
  target.tm_isdst = -1;
  return mktime(&target);
}

static bool timestamps_share_local_day(time_t first, time_t second) {
  struct tm *first_local = localtime(&first);
  if (!first_local) {
    return false;
  }
  const int first_key = date_key_for_time(first_local);

  struct tm *second_local = localtime(&second);
  return second_local && first_key == date_key_for_time(second_local);
}

static void reminder_profile(int *threshold_ml, int *minimum_gap_minutes) {
  int profile_threshold = s_glass_ml;
  int profile_gap = 90;

  if (s_reminder_mode == REMINDER_MODE_GENTLE) {
    profile_threshold = (s_glass_ml * 3) / 2;
    profile_gap = 120;
  } else if (s_reminder_mode == REMINDER_MODE_ATTENTIVE) {
    profile_threshold = (s_glass_ml * 3) / 4;
    profile_gap = 60;
  }

  const int threshold_cap = clamp_int(s_target_ml / 4, 100, MAX_TARGET_ML);
  *threshold_ml = clamp_int(profile_threshold, 100, threshold_cap);
  *minimum_gap_minutes = profile_gap;
}

static void cancel_scheduled_reminder(void) {
  wakeup_cancel_all();
  s_wakeup_id = -1;
  save_reminder_state();
}

static time_t reminder_candidate_for_day(time_t now, int day_offset, int total_ml) {
  const time_t start = local_timestamp_for_day_minute(
    now, day_offset, s_reminder_start_minutes);
  const time_t end = local_timestamp_for_day_minute(
    now, day_offset, s_reminder_end_minutes);

  if (start <= 0 || end <= start || s_target_ml <= 0) {
    return 0;
  }

  int threshold_ml = 0;
  int minimum_gap_minutes = 0;
  reminder_profile(&threshold_ml, &minimum_gap_minutes);

  const int trigger_ml = clamp_int(total_ml + threshold_ml, threshold_ml, s_target_ml);
  const int64_t active_seconds = (int64_t)(end - start);
  time_t candidate = start + (time_t)((active_seconds * trigger_ml + s_target_ml - 1) /
                                      s_target_ml);
  const time_t latest = end - (LAST_REMINDER_BEFORE_END_MINUTES * SECONDS_PER_MINUTE);
  if (candidate > latest) {
    candidate = latest;
  }

  const time_t gap_seconds = minimum_gap_minutes * SECONDS_PER_MINUTE;
  if (s_last_drink_time > 0 && timestamps_share_local_day(s_last_drink_time, candidate) &&
      candidate < s_last_drink_time + gap_seconds) {
    candidate = s_last_drink_time + gap_seconds;
  }

  if (s_last_reminder_time > 0 &&
      timestamps_share_local_day(s_last_reminder_time, candidate) &&
      candidate < s_last_reminder_time + gap_seconds) {
    candidate = s_last_reminder_time + gap_seconds;
  }

  if (day_offset == 0 && candidate < now + SECONDS_PER_MINUTE) {
    candidate = now + SECONDS_PER_MINUTE;
  }

  return candidate < end ? candidate : 0;
}

static bool reminder_pending_is_valid_at(time_t now) {
  if (!reminder_is_pending() || !s_reminders_enabled ||
      s_total_ml >= s_target_ml) {
    return false;
  }

  const time_t start = local_timestamp_for_day_minute(
    now, 0, s_reminder_start_minutes);
  const time_t end = local_timestamp_for_day_minute(
    now, 0, s_reminder_end_minutes);
  return start > 0 && end > start && now >= start && now < end;
}

static void reminder_glance_reload_handler(
  AppGlanceReloadSession *session, size_t limit, void *context) {
  (void)context;
  if (limit == 0 || !reminder_pending_is_valid_at(time(NULL))) {
    return;
  }

  const time_t expiration = local_timestamp_for_day_minute(
    time(NULL), 0, s_reminder_end_minutes);
  AppGlanceSlice slice = {
    .layout = {
      .icon = APP_GLANCE_SLICE_DEFAULT_ICON,
      .subtitle_template_string = app_i18n_strings()->water_break,
    },
    .expiration_time = expiration,
  };
  const AppGlanceResult result = app_glance_add_slice(session, slice);
  if (result != APP_GLANCE_RESULT_SUCCESS) {
    APP_LOG(APP_LOG_LEVEL_WARNING, "Reminder glance failed: %d", result);
  }
}

static void update_reminder_glance(void) {
  app_glance_reload(
    reminder_pending_is_valid_at(time(NULL))
      ? reminder_glance_reload_handler
      : NULL,
    NULL);
}

static int reminder_follow_up_limit(void) {
  if (s_reminder_follow_up_mode == REMINDER_FOLLOW_UP_ONCE) {
    return 1;
  }
  if (s_reminder_follow_up_mode == REMINDER_FOLLOW_UP_PERSISTENT) {
    return s_reminder_max_follow_ups;
  }
  return 0;
}

static time_t reminder_follow_up_candidate(time_t now, time_t end) {
  const int limit = reminder_follow_up_limit();
  if (!reminder_pending_is_valid_at(now) ||
      s_reminder_follow_up_count >= limit) {
    return 0;
  }

  const time_t reference = s_last_reminder_time > 0
    ? s_last_reminder_time
    : s_reminder_pending_since;
  time_t candidate = reference +
    (s_reminder_follow_up_minutes * SECONDS_PER_MINUTE);
  if (candidate < now + SECONDS_PER_MINUTE) {
    candidate = now + SECONDS_PER_MINUTE;
  }
  return candidate < end ? candidate : 0;
}

static bool schedule_reminder_wakeup(
  time_t candidate, time_t end, int32_t cookie) {
  for (int attempt = 0; attempt < 4; attempt++) {
    const time_t attempt_time = candidate +
      (attempt * 2 * SECONDS_PER_MINUTE);
    if (attempt_time >= end) {
      break;
    }

    const WakeupId wakeup_id = wakeup_schedule(
      attempt_time, cookie, false);
    if (wakeup_id >= 0) {
      s_wakeup_id = wakeup_id;
      save_reminder_state();
      return true;
    }

    if (wakeup_id != E_RANGE) {
      APP_LOG(APP_LOG_LEVEL_WARNING, "Reminder scheduling failed: %ld",
              (long)wakeup_id);
      break;
    }
  }
  return false;
}

static void schedule_next_reminder(void) {
  cancel_scheduled_reminder();

  if (!s_reminders_enabled) {
    if (reminder_is_pending()) {
      clear_pending_reminder();
    }
    return;
  }

  reset_if_new_day();

  const time_t now = time(NULL);
  const time_t today_end = local_timestamp_for_day_minute(
    now, 0, s_reminder_end_minutes);
  if (reminder_is_pending() && !reminder_pending_is_valid_at(now)) {
    clear_pending_reminder();
  }

  const time_t follow_up = reminder_follow_up_candidate(now, today_end);
  if (follow_up > 0 &&
      schedule_reminder_wakeup(
        follow_up, today_end, REMINDER_FOLLOW_UP_WAKEUP_COOKIE)) {
    return;
  }

  int day_offset = (s_total_ml >= s_target_ml || now >= today_end) ? 1 : 0;
  int candidate_total_ml = day_offset == 0 ? s_total_ml : 0;
  time_t candidate = reminder_candidate_for_day(now, day_offset, candidate_total_ml);

  if (candidate == 0) {
    day_offset = 1;
    candidate = reminder_candidate_for_day(now, day_offset, 0);
  }

  if (candidate == 0) {
    APP_LOG(APP_LOG_LEVEL_WARNING, "Could not calculate reminder time");
    return;
  }

  const time_t candidate_end = local_timestamp_for_day_minute(
    now, day_offset, s_reminder_end_minutes);
  schedule_reminder_wakeup(
    candidate, candidate_end, REMINDER_WAKEUP_COOKIE);
}

static void reminder_exit_timer_handler(void *context) {
  (void)context;
  s_reminder_exit_timer = NULL;

  if (s_launched_by_reminder && s_window) {
    window_stack_pop(true);
  }
}

static void schedule_reminder_exit(uint32_t delay_ms) {
  if (!s_launched_by_reminder) {
    return;
  }

  if (s_reminder_exit_timer) {
    app_timer_cancel(s_reminder_exit_timer);
  }

  s_reminder_exit_timer = app_timer_register(
    delay_ms, reminder_exit_timer_handler, NULL);
}

static void complete_reminder_action(void) {
  if (!s_reminder_prompt_active && !reminder_is_pending()) {
    return;
  }

  clear_pending_reminder();
  if (s_reminder_exit_timer) {
    app_timer_cancel(s_reminder_exit_timer);
    s_reminder_exit_timer = NULL;
  }
  s_launched_by_reminder = false;
}

static int progress_permille_for_ml(int amount_ml) {
  if (s_target_ml <= 0) {
    return 0;
  }

  return (clamp_int(amount_ml, 0, s_target_ml) * 1000) / s_target_ml;
}

static int over_goal_permille_for_ml(int amount_ml) {
  if (!s_over_goal_layer_enabled || s_target_ml <= 0 || amount_ml <= s_target_ml) {
    return 0;
  }

  const int excess_ml = clamp_int(amount_ml - s_target_ml, 0, s_target_ml);
  return (excess_ml * 1000) / s_target_ml;
}

static int remaining_percent(void) {
  if (s_target_ml <= 0 || s_total_ml >= s_target_ml) {
    return 0;
  }

  return ((s_target_ml - s_total_ml) * 100 + (s_target_ml / 2)) / s_target_ml;
}

static int extra_percent(void) {
  if (s_target_ml <= 0 || s_total_ml <= s_target_ml) {
    return 0;
  }

  return ((s_total_ml - s_target_ml) * 100 + (s_target_ml / 2)) / s_target_ml;
}

static void format_liters(char *buffer, size_t buffer_size, int amount_ml, bool with_unit) {
  const int hundredths = (amount_ml + 5) / 10;
  const int whole_liters = hundredths / 100;
  const int fraction = hundredths % 100;
  const char separator = app_i18n_strings()->decimal_separator;

  if (fraction == 0) {
    snprintf(buffer, buffer_size, with_unit ? "%d L" : "%d", whole_liters);
  } else if (fraction % 10 == 0) {
    snprintf(buffer, buffer_size, with_unit ? "%d%c%d L" : "%d%c%d",
             whole_liters, separator, fraction / 10);
  } else {
    snprintf(buffer, buffer_size, with_unit ? "%d%c%02d L" : "%d%c%02d",
             whole_liters, separator, fraction);
  }
}

static void format_glasses(char *buffer, size_t buffer_size, int amount_ml, bool with_unit) {
  const int glass_ml = clamp_int(s_glass_ml, MIN_GLASS_ML, MAX_GLASS_ML);
  const int tenths = ((amount_ml * 10) + (glass_ml / 2)) / glass_ml;
  const char separator = app_i18n_strings()->decimal_separator;

  if (tenths % 10 == 0) {
    const int whole_glasses = tenths / 10;
    if (with_unit) {
      snprintf(buffer, buffer_size, "%d %s", whole_glasses,
               app_i18n_glass_unit(tenths));
    } else {
      snprintf(buffer, buffer_size, "%d", whole_glasses);
    }
  } else if (with_unit) {
    snprintf(buffer, buffer_size, "%d%c%d %s", tenths / 10, separator,
             tenths % 10, app_i18n_glass_unit(tenths));
  } else {
    snprintf(buffer, buffer_size, "%d%c%d", tenths / 10, separator,
             tenths % 10);
  }
}

static void format_volume(char *buffer, size_t buffer_size, int amount_ml, bool with_unit) {
  if (s_display_unit == DISPLAY_UNIT_MILLILITERS) {
    snprintf(buffer, buffer_size, with_unit ? "%d mL" : "%d", amount_ml);
    return;
  }

  if (s_display_unit == DISPLAY_UNIT_GLASSES) {
    format_glasses(buffer, buffer_size, amount_ml, with_unit);
    return;
  }

  format_liters(buffer, buffer_size, amount_ml, with_unit);
}

static void build_display_text(void) {
  char current_text[24];
  char target_text[24];
  const AppStrings *strings = app_i18n_strings();

  format_volume(current_text, sizeof(current_text), s_total_ml, false);
  format_volume(target_text, sizeof(target_text), s_target_ml, true);
  snprintf(s_primary_text, sizeof(s_primary_text), "%s / %s", current_text, target_text);

  if (s_total_ml > s_target_ml) {
    snprintf(s_secondary_text, sizeof(s_secondary_text),
             strings->percent_over_format, extra_percent());
  } else if (s_total_ml == s_target_ml) {
    snprintf(s_secondary_text, sizeof(s_secondary_text), "%s", strings->goal_complete);
  } else {
    snprintf(s_secondary_text, sizeof(s_secondary_text),
             strings->percent_to_go_format, remaining_percent());
  }
}

static void draw_text(GContext *ctx, const char *text, GFont font, GRect box, GColor color,
                      GTextAlignment alignment) {
  graphics_context_set_text_color(ctx, color);
  graphics_draw_text(ctx, text, font, box, GTextOverflowModeTrailingEllipsis, alignment, NULL);
}

static int wave_offset_for_x(GRect bounds, int x, int amplitude) {
  if (amplitude <= 0) {
    return 0;
  }

  const int width = bounds.size.w > 1 ? bounds.size.w - 1 : 1;
  const int cycle_a = ((x * 1000) / width + s_wave_phase * 34) % 1000;
  const int cycle_b = ((x * 1700) / width + s_wave_phase * 21 + 250) % 1000;
  const int32_t angle_a = ((int32_t)TRIG_MAX_ANGLE * cycle_a) / 1000;
  const int32_t angle_b = ((int32_t)TRIG_MAX_ANGLE * cycle_b) / 1000;
  const int primary = (sin_lookup(angle_a) * amplitude) / TRIG_MAX_RATIO;
  const int secondary = (sin_lookup(angle_b) * (amplitude / 2 + 1)) / TRIG_MAX_RATIO;

  return primary + secondary;
}

static void draw_wave_layer(GContext *ctx, GRect bounds, int permille, int amplitude,
                            GColor fill_color, GColor crest_color) {
  const int water_height = (bounds.size.h * permille) / 1000;

  if (water_height <= 0) {
    return;
  }

  if (permille >= 1000) {
    graphics_context_set_fill_color(ctx, fill_color);
    graphics_fill_rect(ctx, bounds, 0, GCornerNone);
    return;
  }

  const int base_top = bounds.size.h - water_height;
  graphics_context_set_fill_color(ctx, fill_color);
  for (int x = 0; x < bounds.size.w; x += WATER_STRIP_WIDTH) {
    int top = base_top + wave_offset_for_x(bounds, x, amplitude);
    top = clamp_int(top, 0, bounds.size.h);
    graphics_fill_rect(ctx, GRect(x, top, WATER_STRIP_WIDTH, bounds.size.h - top),
                       0, GCornerNone);
  }

  graphics_context_set_stroke_color(ctx, crest_color);
  for (int x = 0; x < bounds.size.w - 1; x += WATER_STRIP_WIDTH) {
    int y1 = clamp_int(base_top + wave_offset_for_x(bounds, x, amplitude),
                       0, bounds.size.h - 1);
    int y2 = clamp_int(base_top + wave_offset_for_x(bounds, x + WATER_STRIP_WIDTH, amplitude),
                       0, bounds.size.h - 1);
    graphics_draw_line(ctx, GPoint(x, y1), GPoint(x + WATER_STRIP_WIDTH, y2));
  }
}

static void draw_water(Layer *layer, GContext *ctx, const Theme *colors) {
  GRect bounds = layer_get_bounds(layer);
  const int base_permille = progress_permille_for_ml(s_visual_ml);
  int amplitude = 1;

  if (s_is_animating) {
    const int total_frames = max_int(1, s_animation_total_frames);
    const int remaining_frames = total_frames - s_animation_frame;
    amplitude = 2 + (clamp_int(remaining_frames, 0, total_frames) * 3) /
      total_frames;
  } else if (s_effect_frames > 0 || s_goal_frames > 0) {
    amplitude = 3;
  }

  draw_wave_layer(ctx, bounds, base_permille, amplitude, colors->water, colors->highlight);
  draw_wave_layer(ctx, bounds, over_goal_permille_for_ml(s_visual_ml),
                  max_int(1, amplitude - 1), colors->water_dark, colors->water);
}

static int vessel_mark_step_for_target(int target_ml, int height) {
  static const int steps[] = {
    50, 100, 125, 150, 200, 250, 300, 500,
    750, 1000, 1500, 2000, 2500, 5000,
  };
  int best_step = steps[0];
  int best_score = 2147483647;

  target_ml = clamp_int(target_ml, MIN_TARGET_ML, MAX_TARGET_ML);
  for (unsigned int index = 0; index < ARRAY_LENGTH(steps); index++) {
    const int step = steps[index];
    const int mark_count = (target_ml - 1) / step;
    if (mark_count <= 0) {
      continue;
    }

    const int spacing_px = (height * step) / target_ml;
    int score = abs(mark_count - 3) * 6000;
    if (mark_count < 2) {
      score += (2 - mark_count) * 100000;
    } else if (mark_count > 4) {
      score += (mark_count - 4) * 100000;
    }
    if (spacing_px < 28) {
      score += (28 - spacing_px) * 3500;
    }
    if (target_ml % step != 0) {
      score += 900;
    }
    score += abs(step - (target_ml / 3));

    if (score < best_score) {
      best_score = score;
      best_step = step;
    }
  }

  return best_step;
}

static void draw_vessel_marks(Layer *layer, GContext *ctx, const Theme *colors) {
  GRect bounds = layer_get_bounds(layer);
  graphics_context_set_stroke_color(ctx, colors->dim);

  const int mark_step_ml = vessel_mark_step_for_target(s_target_ml, bounds.size.h);
  for (int mark_ml = mark_step_ml; mark_ml < s_target_ml; mark_ml += mark_step_ml) {
    const int y = bounds.size.h -
      (int)(((int64_t)bounds.size.h * mark_ml) / s_target_ml);
    graphics_draw_line(ctx, GPoint(0, y), GPoint(10, y));
    graphics_draw_line(ctx, GPoint(bounds.size.w - 11, y), GPoint(bounds.size.w - 1, y));
  }

  graphics_draw_line(ctx, GPoint(0, 0), GPoint(0, bounds.size.h - 1));
  graphics_draw_line(ctx, GPoint(bounds.size.w - 1, 0), GPoint(bounds.size.w - 1, bounds.size.h - 1));
}

static void draw_update_intro(GContext *ctx, GRect bounds, const Theme *colors) {
  const AppStrings *strings = app_i18n_strings();
  char add_text[24];
  char subtract_text[24];
  snprintf(add_text, sizeof(add_text), "+%d mL", s_add_ml);
  snprintf(subtract_text, sizeof(subtract_text), "-%d mL", s_correction_ml);

  draw_text(ctx, strings->new_controls, ui_font_bold_18(),
            GRect(8, 16, bounds.size.w - 16, 26),
            colors->highlight, GTextAlignmentCenter);

  const int row_x = 8;
  const int row_label_width = 72;
  const int value_x = 88;
  const int first_y = 58;
  const int row_height = 28;
  draw_text(ctx, strings->button_up, ui_font_regular_18(),
            GRect(row_x, first_y, row_label_width, row_height),
            colors->muted, GTextAlignmentRight);
  draw_text(ctx, add_text, ui_font_bold_18(),
            GRect(value_x, first_y, bounds.size.w - value_x - 12, row_height),
            colors->text, GTextAlignmentLeft);

  draw_text(ctx, strings->button_select, ui_font_regular_18(),
            GRect(row_x, first_y + 36, row_label_width, row_height),
            colors->muted, GTextAlignmentRight);
  draw_text(ctx, strings->stats_button, ui_font_bold_18(),
            GRect(value_x, first_y + 36, bounds.size.w - value_x - 12, row_height),
            colors->text, GTextAlignmentLeft);

  draw_text(ctx, strings->button_down, ui_font_regular_18(),
            GRect(row_x, first_y + 72, row_label_width, row_height),
            colors->muted, GTextAlignmentRight);
  draw_text(ctx, subtract_text, ui_font_bold_18(),
            GRect(value_x, first_y + 72, bounds.size.w - value_x - 12, row_height),
            colors->text, GTextAlignmentLeft);

  draw_text(ctx, strings->use_new_controls, ui_font_regular_18(),
            GRect(8, bounds.size.h - 51, bounds.size.w - 16, 22),
            colors->highlight, GTextAlignmentCenter);
  draw_text(ctx, strings->keep_classic_controls, ui_font_regular_18(),
            GRect(8, bounds.size.h - 29, bounds.size.w - 16, 22),
            colors->muted, GTextAlignmentCenter);
}

static void draw_canvas(Layer *layer, GContext *ctx) {
  GRect bounds = layer_get_bounds(layer);
  const Theme colors = theme();
  const AppStrings *strings = app_i18n_strings();

  reset_if_new_day();
  build_display_text();

  graphics_context_set_fill_color(ctx, colors.background);
  graphics_fill_rect(ctx, bounds, 0, GCornerNone);

  draw_water(layer, ctx, &colors);
  draw_vessel_marks(layer, ctx, &colors);

  if (s_update_intro_active) {
    draw_update_intro(ctx, bounds, &colors);
    return;
  }

  if (s_reminder_prompt_active) {
    draw_text(ctx, strings->water_break, ui_font_bold_18(),
              GRect(0, 6, bounds.size.w, 24), colors.highlight,
              GTextAlignmentCenter);
    const int due_minutes = reminder_is_pending()
      ? clamp_int((int)((time(NULL) - s_reminder_pending_since) /
                        SECONDS_PER_MINUTE), 0, 999)
      : 0;
    if (due_minutes > 0) {
      snprintf(s_reminder_status_text, sizeof(s_reminder_status_text),
               strings->due_minutes_format, due_minutes);
      draw_text(ctx, s_reminder_status_text, ui_font_regular_18(),
                GRect(0, 29, bounds.size.w, 22), colors.muted,
                GTextAlignmentCenter);
    }
  }

  if (s_goal_frames > 0) {
    draw_text(ctx, strings->daily_goal_met, ui_font_goal(),
              GRect(0, bounds.size.h / 2 - 33, bounds.size.w, 38),
              colors.text, GTextAlignmentCenter);
    draw_text(ctx, s_primary_text, ui_font_bold_18(),
              GRect(0, bounds.size.h / 2 + 4, bounds.size.w, 24),
              colors.text, GTextAlignmentCenter);
  } else {
    draw_text(ctx, s_primary_text, ui_font_primary(),
              GRect(0, bounds.size.h / 2 - 31, bounds.size.w, 38),
              colors.text, GTextAlignmentCenter);
    draw_text(ctx, s_secondary_text, ui_font_regular_18(),
              GRect(0, bounds.size.h / 2 + 7, bounds.size.w, 26),
              colors.muted, GTextAlignmentCenter);
  }

  if (s_reminder_prompt_active) {
    snprintf(s_reminder_text, sizeof(s_reminder_text),
             strings->ready_for_format,
             s_button_mode == BUTTON_MODE_CORRECTION ? s_add_ml : s_medium_ml);
    draw_text(ctx, s_reminder_text, ui_font_bold_24(),
              GRect(0, bounds.size.h - 52, bounds.size.w, 32),
              colors.highlight, GTextAlignmentCenter);
  } else if (s_message_frames > 0) {
    draw_text(ctx, s_message_text, ui_font_bold_24(),
              GRect(0, bounds.size.h - 52, bounds.size.w, 32),
              colors.highlight, GTextAlignmentCenter);
  }
}

static int stats_x_for_index(int index, int days, int left, int width) {
  return left + ((2 * index + 1) * width) / (2 * days);
}

static int stats_y_for_value(int value, int scale_max, int top, int height) {
  if (scale_max <= 0) {
    return top + height;
  }
  value = clamp_int(value, 0, scale_max);
  return top + height - (int)(((int64_t)value * height) / scale_max);
}

static int stats_days_for_view(StatsView view) {
  return view == STATS_VIEW_WEEK ? 7 : 30;
}

static int stats_nice_minor_step_for_max(int value) {
  static const int steps[] = {
    250, 500, 1000, 1500, 2000, 2500,
    5000, 10000, 20000, 25000, 50000,
  };
  const int desired_step = max_int(250, (value + 4) / 5);

  for (unsigned int index = 0; index < ARRAY_LENGTH(steps); index++) {
    if (steps[index] >= desired_step) {
      return steps[index];
    }
  }

  return steps[ARRAY_LENGTH(steps) - 1];
}

static int stats_scale_max_for_value(int value, int step) {
  value = max_int(value, step);
  int scale_max = ((value + step - 1) / step) * step;
  if (scale_max - value < step / 5) {
    scale_max += step;
  }
  return scale_max;
}

static int stats_major_step_for_minor_step(int minor_step, int scale_max) {
  int major_step = minor_step;
  while (major_step < 1000 && major_step * 2 <= scale_max) {
    major_step *= 2;
  }

  if (scale_max / major_step > 3) {
    major_step *= 2;
  }

  return major_step;
}

static bool stats_should_label_axis_value(int value, int major_step, int scale_max) {
  if (value <= 0 || value % major_step != 0) {
    return false;
  }

  const int labels = scale_max / major_step;
  if (labels <= 3) {
    return true;
  }

  if (value == scale_max) {
    return true;
  }

  return (value / major_step) % 2 == 0;
}

static void format_stats_axis_label(char *buffer, size_t buffer_size, int amount_ml) {
  const char separator = app_i18n_strings()->decimal_separator;
  amount_ml = max_int(0, amount_ml);

  if (amount_ml < 1000) {
    if (amount_ml % 500 == 0) {
      snprintf(buffer, buffer_size, "0%c5 L", separator);
    } else if (amount_ml % 250 == 0) {
      snprintf(buffer, buffer_size, amount_ml < 500 ? "0%c25 L" : "0%c75 L",
               separator);
    } else {
      snprintf(buffer, buffer_size, "0%c%d L", separator,
               (amount_ml + 50) / 100);
    }
    return;
  }

  if (amount_ml % 1000 == 0) {
    snprintf(buffer, buffer_size, "%d L", amount_ml / 1000);
    return;
  }

  snprintf(buffer, buffer_size, "%d%c%d L", amount_ml / 1000, separator,
           (amount_ml % 1000) / 100);
}

static void format_stats_compact_liters(char *buffer, size_t buffer_size,
                                        int amount_ml) {
  const int hundredths = (max_int(0, amount_ml) + 5) / 10;
  const int whole_liters = hundredths / 100;
  const int fraction = hundredths % 100;
  const char separator = app_i18n_strings()->decimal_separator;

  if (fraction == 0) {
    snprintf(buffer, buffer_size, "%d L", whole_liters);
  } else if (fraction % 10 == 0) {
    snprintf(buffer, buffer_size, "%d%c%d L", whole_liters, separator,
             fraction / 10);
  } else {
    snprintf(buffer, buffer_size, "%d%c%02d L", whole_liters, separator,
             fraction);
  }
}

static void format_stats_focus_header(char *buffer, size_t buffer_size,
                                      const StatsSample *sample) {
  const int day = sample->date_key % 100;
  const int month = (sample->date_key / 100) % 100;
  char volume[16];
  format_stats_compact_liters(volume, sizeof(volume), sample->total_ml);

  switch (app_i18n_resolved_language()) {
    case APP_LANGUAGE_GERMAN:
    case APP_LANGUAGE_UKRAINIAN:
    case APP_LANGUAGE_RUSSIAN:
    case APP_LANGUAGE_ESPERANTO:
      snprintf(buffer, buffer_size, "%d.%d. - %s", day, month, volume);
      break;
    case APP_LANGUAGE_SPANISH:
    case APP_LANGUAGE_FRENCH:
    case APP_LANGUAGE_ITALIAN:
    case APP_LANGUAGE_PORTUGUESE:
      snprintf(buffer, buffer_size, "%d/%d - %s", day, month, volume);
      break;
    case APP_LANGUAGE_ENGLISH:
    case APP_LANGUAGE_CHINESE_SIMPLIFIED:
    case APP_LANGUAGE_CHINESE_TRADITIONAL:
    default:
      snprintf(buffer, buffer_size, "%d/%d - %s", month, day, volume);
      break;
  }
}

static void build_stats_samples(StatsSample *samples, int days) {
  for (int index = 0; index < days; index++) {
    const int offset = index - (days - 1);
    const int date_key = hydration_date_key_for_offset(offset);
    samples[index] = (StatsSample) {
      .date_key = date_key,
      .day_of_month = date_key % 100,
      .today = date_key == s_day_key,
    };

    if (samples[index].today) {
      samples[index].total_ml = s_total_ml;
      samples[index].target_ml = s_day_target_ml;
      samples[index].tracked = true;
      continue;
    }

    HydrationHistoryDay history_day;
    if (hydration_history_get(date_key, &history_day)) {
      samples[index].total_ml = history_day.total_ml;
      samples[index].target_ml = history_day.target_ml;
      samples[index].tracked = true;
    }
  }

  int inferred_target_ml = s_day_target_ml;
  for (int index = days - 1; index >= 0; index--) {
    if (samples[index].tracked && samples[index].target_ml > 0) {
      inferred_target_ml = samples[index].target_ml;
      continue;
    }

    samples[index].total_ml = 0;
    samples[index].target_ml = inferred_target_ml;
    samples[index].tracked = true;
  }
}

static bool stats_focus_index_is_available(const StatsSample *samples, int days, int index) {
  if (index < 0 || index >= days || !samples[index].tracked) {
    return false;
  }

  if (samples[index].total_ml > 0 || samples[index].today) {
    return true;
  }

  for (int previous = 0; previous < index; previous++) {
    if (samples[previous].tracked && samples[previous].total_ml > 0) {
      return true;
    }
  }

  return false;
}

static int stats_find_focus_index(const StatsSample *samples, int days, int start_index) {
  if (days <= 0) {
    return 0;
  }

  start_index %= days;
  if (start_index < 0) {
    start_index += days;
  }

  for (int offset = 0; offset < days; offset++) {
    int index = start_index - offset;
    if (index < 0) {
      index += days;
    }
    if (stats_focus_index_is_available(samples, days, index)) {
      return index;
    }
  }

  return days - 1;
}

static int stats_previous_focus_index(const StatsSample *samples, int days,
                                      int current_index) {
  return stats_find_focus_index(samples, days, current_index - 1);
}

static void draw_dotted_grid_line(GContext *ctx, int left, int right, int y) {
  for (int x = left; x < right; x += 7) {
    graphics_draw_line(ctx, GPoint(x, y), GPoint(clamp_int(x + 2, left, right), y));
  }
}

static void draw_stats_canvas(Layer *layer, GContext *ctx) {
  reset_if_new_day();

  GRect bounds = layer_get_bounds(layer);
  const Theme colors = theme();
  const AppStrings *strings = app_i18n_strings();
  const int days = stats_days_for_view(s_stats_view);
  StatsSample samples[30];
  build_stats_samples(samples, days);

  if (s_stats_focus_active) {
    s_stats_focus_index = stats_find_focus_index(samples, days,
                                                 s_stats_focus_index);
  }

  int tracked_days = 0;
  int goals_met = 0;
  int target_max = s_day_target_ml;
  int largest_total = 0;
  int second_largest_total = 0;
  int64_t total_ml_sum = 0;
  for (int index = 0; index < days; index++) {
    if (!samples[index].tracked || samples[index].target_ml <= 0) {
      continue;
    }
    tracked_days++;
    if (samples[index].total_ml >= samples[index].target_ml) {
      goals_met++;
    }
    total_ml_sum += samples[index].total_ml;
    target_max = max_int(target_max, samples[index].target_ml);

    if (samples[index].total_ml > largest_total) {
      second_largest_total = largest_total;
      largest_total = samples[index].total_ml;
    } else if (samples[index].total_ml > second_largest_total) {
      second_largest_total = samples[index].total_ml;
    }
  }
  int scale_source = max_int(target_max, largest_total);
  const int normal_max = max_int(target_max, second_largest_total);
  const int outlier_threshold = max_int(target_max * 3, normal_max * 2);
  if (largest_total > outlier_threshold) {
    scale_source = normal_max;
  }
  const int grid_step = stats_nice_minor_step_for_max(scale_source);
  const int scale_max = stats_scale_max_for_value(scale_source, grid_step);
  const int major_step = stats_major_step_for_minor_step(grid_step, scale_max);

  graphics_context_set_fill_color(ctx, colors.background);
  graphics_fill_rect(ctx, bounds, 0, GCornerNone);

  char average_text[32];
  char average_volume[20];
  char goals_text[32];
  const int average_ml = tracked_days > 0
    ? (int)((total_ml_sum + tracked_days / 2) / tracked_days)
    : 0;
  format_liters(average_volume, sizeof(average_volume), average_ml, true);
  snprintf(average_text, sizeof(average_text),
           strings->stats_average_format, average_volume);
  snprintf(goals_text, sizeof(goals_text), strings->stats_goals_format,
           goals_met, tracked_days);

  if (s_stats_focus_active) {
    char focus_header[32];
    format_stats_focus_header(focus_header, sizeof(focus_header),
                              &samples[s_stats_focus_index]);
    draw_text(ctx, focus_header, ui_font_bold_18(),
              GRect(10, 2, bounds.size.w - 20, 24),
              colors.text, GTextAlignmentLeft);
  } else {
    draw_text(ctx,
              s_stats_view == STATS_VIEW_WEEK ? strings->stats_week : strings->stats_month,
              ui_font_bold_18(), GRect(10, 2, bounds.size.w - 34, 24),
              colors.text, GTextAlignmentLeft);

    const int indicator_x = bounds.size.w - 13;
    graphics_context_set_stroke_color(ctx, colors.dim);
    graphics_context_set_fill_color(ctx, colors.highlight);
    for (int index = 0; index < 2; index++) {
      const GRect indicator = GRect(indicator_x, 6 + index * 10, 5, 6);
      if ((int)s_stats_view == index) {
        graphics_fill_rect(ctx, indicator, 0, GCornerNone);
      } else {
        graphics_draw_rect(ctx, indicator);
      }
    }
  }

  draw_text(ctx, average_text, ui_font_regular_18(),
            GRect(10, 26, 88, 24), colors.muted, GTextAlignmentLeft);
  draw_text(ctx, goals_text, ui_font_regular_18(),
            GRect(98, 26, bounds.size.w - 108, 24),
            colors.muted, GTextAlignmentRight);

  const int chart_left = 10;
  const int axis_label_width = 30;
  const int chart_width = bounds.size.w - chart_left - axis_label_width - 2;
  const int axis_label_x = chart_left + chart_width;
  const int chart_top = 54;
  const int chart_height = 116;
  const int chart_bottom = chart_top + chart_height;
  GFont axis_font = fonts_get_system_font(FONT_KEY_GOTHIC_14);
  graphics_context_set_stroke_color(ctx, colors.dim);
  for (int value = grid_step; value <= scale_max; value += grid_step) {
    const int y = stats_y_for_value(value, scale_max, chart_top, chart_height);
    draw_dotted_grid_line(ctx, chart_left, chart_left + chart_width, y);

    if (stats_should_label_axis_value(value, major_step, scale_max)) {
      char axis_label[12];
      format_stats_axis_label(axis_label, sizeof(axis_label), value);
      draw_text(ctx, axis_label, axis_font,
                GRect(axis_label_x, y - 8, axis_label_width, 16),
                colors.dim, GTextAlignmentCenter);
    }
  }
  graphics_draw_line(ctx, GPoint(chart_left, chart_bottom),
                     GPoint(chart_left + chart_width, chart_bottom));

  const int slot_width = max_int(1, chart_width / days);
  const int bar_width = days == 7 ? 13 : 3;
  int marker_index = s_stats_focus_active ? s_stats_focus_index : -1;
  graphics_context_set_fill_color(ctx, colors.water);
  for (int index = 0; index < days; index++) {
    if (!samples[index].tracked) {
      continue;
    }
    const int x = stats_x_for_index(index, days, chart_left, chart_width);
    const bool clipped = samples[index].total_ml > scale_max;
    const int bar_value = clipped ? scale_max : samples[index].total_ml;
    const int top = stats_y_for_value(bar_value, scale_max,
                                      chart_top, chart_height);
    const int height = max_int(1, chart_bottom - top);
    graphics_fill_rect(ctx, GRect(x - bar_width / 2, chart_bottom - height,
                                  bar_width, height), 0, GCornerNone);

    if (s_stats_focus_active && index == marker_index) {
      graphics_context_set_fill_color(ctx, colors.highlight);
      graphics_fill_circle(ctx, GPoint(x, chart_bottom + 5), days == 7 ? 3 : 2);
      graphics_context_set_fill_color(ctx, colors.water);
    }
  }

  graphics_context_set_stroke_color(ctx, colors.highlight);
  graphics_context_set_stroke_width(ctx, 2);
  int previous_index = -2;
  GPoint previous = GPointZero;
  for (int index = 0; index < days; index++) {
    if (!samples[index].tracked || samples[index].target_ml <= 0) {
      previous_index = -2;
      continue;
    }

    const int x = stats_x_for_index(index, days, chart_left, chart_width);
    const int y = stats_y_for_value(samples[index].target_ml, scale_max,
                                    chart_top, chart_height);
    const int half_segment = max_int(1, slot_width / 3);
    const GPoint point = GPoint(x, y);
    graphics_draw_line(ctx, GPoint(x - half_segment, y),
                       GPoint(x + half_segment, y));

    if (previous_index == index - 1) {
      const int middle_x = (previous.x + point.x) / 2;
      graphics_draw_line(ctx, previous, GPoint(middle_x, previous.y));
      graphics_draw_line(ctx, GPoint(middle_x, previous.y), GPoint(middle_x, point.y));
      graphics_draw_line(ctx, GPoint(middle_x, point.y), point);
    }
    previous = point;
    previous_index = index;
  }
  graphics_context_set_stroke_width(ctx, 1);

  GFont date_font = fonts_get_system_font(FONT_KEY_GOTHIC_14);
  for (int index = 0; index < days; index++) {
    if (days == 30 && index != 0 && index != 9 && index != 19 && index != 29) {
      continue;
    }
    char day_text[4];
    snprintf(day_text, sizeof(day_text), "%d", samples[index].day_of_month);
    const int x = stats_x_for_index(index, days, chart_left, chart_width);
    draw_text(ctx, day_text, date_font, GRect(x - 11, chart_bottom + 9, 22, 18),
              colors.muted, GTextAlignmentCenter);
  }

  const int legend_y = bounds.size.h - 17;
  graphics_context_set_fill_color(ctx, colors.water);
  graphics_fill_rect(ctx, GRect(16, legend_y + 2, 7, 7), 0, GCornerNone);
  draw_text(ctx, strings->stats_intake, ui_font_regular_18(),
            GRect(29, legend_y - 7, 72, 24), colors.muted, GTextAlignmentLeft);

  graphics_context_set_stroke_color(ctx, colors.highlight);
  graphics_context_set_stroke_width(ctx, 2);
  graphics_draw_line(ctx, GPoint(111, legend_y + 5), GPoint(125, legend_y + 5));
  graphics_context_set_stroke_width(ctx, 1);
  draw_text(ctx, strings->stats_goal, ui_font_regular_18(),
            GRect(132, legend_y - 7, bounds.size.w - 140, 24),
            colors.muted, GTextAlignmentLeft);
}

static void stats_set_view(StatsView view) {
  const bool changed = s_stats_view != view;
  const bool was_focus_active = s_stats_focus_active;
  s_stats_view = view;
  if (s_stats_focus_active) {
    s_stats_focus_active = false;
    s_stats_focus_index = -1;
  }
  if ((changed || was_focus_active) && s_stats_layer) {
    layer_mark_dirty(s_stats_layer);
  }
}

static void stats_up_down_handler(ClickRecognizerRef recognizer, void *context) {
  (void)recognizer;
  (void)context;
  s_stats_up_pressed = true;
}

static void stats_up_up_handler(ClickRecognizerRef recognizer, void *context) {
  (void)recognizer;
  (void)context;
  if (s_stats_up_pressed) {
    stats_set_view(STATS_VIEW_WEEK);
  }
  s_stats_up_pressed = false;
}

static void stats_down_down_handler(ClickRecognizerRef recognizer, void *context) {
  (void)recognizer;
  (void)context;
  s_stats_down_pressed = true;
}

static void stats_down_up_handler(ClickRecognizerRef recognizer, void *context) {
  (void)recognizer;
  (void)context;
  if (s_stats_down_pressed) {
    stats_set_view(STATS_VIEW_MONTH);
  }
  s_stats_down_pressed = false;
}

static void cancel_stats_select_repeat_timer(void) {
  if (s_stats_select_repeat_timer) {
    app_timer_cancel(s_stats_select_repeat_timer);
    s_stats_select_repeat_timer = NULL;
  }
}

static void stats_select_repeat_timer_handler(void *context);

static void schedule_stats_select_repeat_timer(uint32_t delay_ms) {
  cancel_stats_select_repeat_timer();
  s_stats_select_repeat_timer = app_timer_register(
    delay_ms, stats_select_repeat_timer_handler, NULL);
}

static void stats_advance_focus(void) {
  reset_if_new_day();

  const int days = stats_days_for_view(s_stats_view);
  StatsSample samples[30];
  build_stats_samples(samples, days);
  const bool was_focus_active = s_stats_focus_active;
  const int previous_focus_index = s_stats_focus_index;

  if (!s_stats_focus_active) {
    s_stats_focus_active = true;
    s_stats_focus_index = stats_find_focus_index(samples, days, days - 1);
  } else {
    s_stats_focus_index = stats_previous_focus_index(samples, days,
                                                     s_stats_focus_index);
  }

  if (!was_focus_active || s_stats_focus_index != previous_focus_index) {
    play_stats_focus_haptic();
  }
  if (s_stats_layer) {
    layer_mark_dirty(s_stats_layer);
  }
}

static void stats_select_repeat_timer_handler(void *context) {
  (void)context;
  s_stats_select_repeat_timer = NULL;

  if (!s_stats_select_is_down) {
    return;
  }

  stats_advance_focus();
  schedule_stats_select_repeat_timer(STATS_SELECT_REPEAT_MS);
}

static void stats_select_down_handler(ClickRecognizerRef recognizer, void *context) {
  (void)recognizer;
  (void)context;

  s_stats_select_is_down = true;
  stats_advance_focus();
  schedule_stats_select_repeat_timer(STATS_SELECT_REPEAT_START_MS);
}

static void stats_select_up_handler(ClickRecognizerRef recognizer, void *context) {
  (void)recognizer;
  (void)context;

  s_stats_select_is_down = false;
  cancel_stats_select_repeat_timer();
}

static void stats_back_click_handler(ClickRecognizerRef recognizer, void *context) {
  (void)recognizer;
  (void)context;
  if (s_stats_focus_active) {
    s_stats_focus_active = false;
    s_stats_focus_index = -1;
    if (s_stats_layer) {
      layer_mark_dirty(s_stats_layer);
    }
    return;
  }

  window_stack_pop(true);
}

static void stats_click_config_provider(void *context) {
  (void)context;
  window_raw_click_subscribe(BUTTON_ID_UP,
                             stats_up_down_handler, stats_up_up_handler, NULL);
  window_raw_click_subscribe(BUTTON_ID_DOWN,
                             stats_down_down_handler, stats_down_up_handler, NULL);
  window_raw_click_subscribe(BUTTON_ID_SELECT,
                             stats_select_down_handler, stats_select_up_handler, NULL);
  window_single_click_subscribe(BUTTON_ID_BACK, stats_back_click_handler);
}

static void stats_window_load(Window *window) {
  Layer *root = window_get_root_layer(window);
  s_stats_layer = layer_create(layer_get_bounds(root));
  layer_set_update_proc(s_stats_layer, draw_stats_canvas);
  layer_add_child(root, s_stats_layer);
  window_set_click_config_provider(window, stats_click_config_provider);
}

static void stats_window_unload(Window *window) {
  (void)window;
  if (s_stats_layer) {
    layer_destroy(s_stats_layer);
    s_stats_layer = NULL;
  }
  s_stats_up_pressed = false;
  s_stats_down_pressed = false;
  s_stats_select_is_down = false;
  cancel_stats_select_repeat_timer();
  s_stats_focus_active = false;
  s_stats_focus_index = -1;
}

static void show_stats_window(void) {
  reset_if_new_day();
  s_stats_view = STATS_VIEW_WEEK;
  s_stats_select_is_down = false;
  cancel_stats_select_repeat_timer();
  s_stats_focus_active = false;
  s_stats_focus_index = -1;

  if (!s_stats_window) {
    s_stats_window = window_create();
    window_set_background_color(s_stats_window, GColorBlack);
    window_set_window_handlers(s_stats_window, (WindowHandlers) {
      .load = stats_window_load,
      .unload = stats_window_unload,
    });
  }

  if (window_stack_get_top_window() != s_stats_window) {
    window_stack_push(s_stats_window, true);
  }
}

static void cancel_animation_timer(void) {
  if (s_animation_timer) {
    app_timer_cancel(s_animation_timer);
    s_animation_timer = NULL;
  }
}

static void cancel_right_button_timers(void) {
  if (s_up_long_timer) {
    app_timer_cancel(s_up_long_timer);
    s_up_long_timer = NULL;
  }

  if (s_select_long_timer) {
    app_timer_cancel(s_select_long_timer);
    s_select_long_timer = NULL;
  }

  if (s_down_long_timer) {
    app_timer_cancel(s_down_long_timer);
    s_down_long_timer = NULL;
  }

  if (s_reset_combo_timer) {
    app_timer_cancel(s_reset_combo_timer);
    s_reset_combo_timer = NULL;
  }

  if (s_stats_combo_timer) {
    app_timer_cancel(s_stats_combo_timer);
    s_stats_combo_timer = NULL;
  }
}

static uint8_t quick_launch_button_mask(ButtonId button_id) {
  switch (button_id) {
    case BUTTON_ID_BACK:
      return 1 << 0;
    case BUTTON_ID_UP:
      return 1 << 1;
    case BUTTON_ID_SELECT:
      return 1 << 2;
    case BUTTON_ID_DOWN:
      return 1 << 3;
    default:
      return 0;
  }
}

static void stop_quick_launch_input_guard(void) {
  s_quick_launch_guard_mask = 0;
  s_quick_launch_captured_mask = 0;
  if (s_quick_launch_timer) {
    app_timer_cancel(s_quick_launch_timer);
    s_quick_launch_timer = NULL;
  }
}

static bool consume_quick_launch_input(ButtonId button_id, bool is_down) {
  const uint8_t button_mask = quick_launch_button_mask(button_id);
  if ((s_quick_launch_guard_mask & button_mask) == 0) {
    return false;
  }

  if (is_down) {
    s_quick_launch_captured_mask |= button_mask;
  } else {
    s_quick_launch_guard_mask &= ~button_mask;
    s_quick_launch_captured_mask &= ~button_mask;
    if (s_quick_launch_guard_mask == 0) {
      stop_quick_launch_input_guard();
    }
  }
  return true;
}

static void quick_launch_timer_handler(void *context) {
  (void)context;
  s_quick_launch_timer = NULL;
  s_quick_launch_guard_mask = s_quick_launch_captured_mask;
}

static void schedule_animation_timer(void);

static void animation_timer_handler(void *context) {
  (void)context;
  s_animation_timer = NULL;

  if (s_is_animating) {
    s_animation_frame++;

    if (s_animation_frame >= s_animation_total_frames) {
      s_visual_ml = s_animation_to_ml;
      s_is_animating = false;
    } else {
      const int p = (s_animation_frame * 1000) / s_animation_total_frames;
      const int eased = 1000 - (((1000 - p) * (1000 - p)) / 1000);
      s_visual_ml = s_animation_from_ml +
        (((s_animation_to_ml - s_animation_from_ml) * eased) / 1000);
    }
  }

  if (s_message_frames > 0) {
    s_message_frames--;
    if (s_message_frames == 0) {
      s_amount_message_is_delta = false;
      s_amount_message_delta_ml = 0;
    }
  }

  if (s_goal_frames > 0) {
    s_goal_frames--;
  }

  if (s_effect_frames > 0) {
    s_effect_frames--;
  }

  s_wave_phase++;
  mark_dirty();
  schedule_animation_timer();
}

static void schedule_animation_timer(void) {
  if (s_animation_timer) {
    return;
  }

  if (s_is_animating || s_message_frames > 0 || s_goal_frames > 0 || s_effect_frames > 0) {
    s_animation_timer = app_timer_register(ANIMATION_INTERVAL_MS, animation_timer_handler, NULL);
  }
}

static void start_water_animation(int from_ml, int to_ml) {
  const bool was_animating = s_is_animating;
  const int visible_ml = was_animating ? s_visual_ml : from_ml;
  const int distance_ml = abs(to_ml - visible_ml);

  cancel_animation_timer();
  s_animation_from_ml = clamp_int(visible_ml, 0, MAX_TOTAL_ML);
  s_animation_to_ml = clamp_int(to_ml, 0, MAX_TOTAL_ML);
  s_animation_frame = 0;
  s_visual_ml = s_animation_from_ml;

  if (s_animation_from_ml == s_animation_to_ml) {
    s_is_animating = false;
    mark_dirty();
    return;
  }

  if (was_animating) {
    s_animation_total_frames = WATER_RETARGET_ANIMATION_FRAMES;
  } else if (distance_ml <= max_int(50, s_glass_ml / 2)) {
    s_animation_total_frames = WATER_SMALL_ANIMATION_FRAMES;
  } else {
    s_animation_total_frames = WATER_ANIMATION_FRAMES;
  }

  s_is_animating = true;
  schedule_animation_timer();
  mark_dirty();
}

static void trigger_milestone_effect(void) {
  s_effect_frames = EFFECT_FRAMES;
}

static void show_amount_message(const char *prefix, int amount_ml) {
  const char prefix_char = prefix && prefix[0] ? prefix[0] : '+';
  amount_ml = clamp_int(amount_ml, 0, MAX_TOTAL_ML);
  const int signed_amount_ml = prefix_char == '-' ? -amount_ml : amount_ml;

  if (s_message_frames > 0 && s_amount_message_is_delta) {
    s_amount_message_delta_ml = clamp_int(
      s_amount_message_delta_ml + signed_amount_ml, -MAX_TOTAL_ML, MAX_TOTAL_ML);
  } else {
    s_amount_message_delta_ml = signed_amount_ml;
  }

  s_amount_message_is_delta = true;
  if (s_amount_message_delta_ml > 0) {
    snprintf(s_message_text, sizeof(s_message_text), "+%d mL",
             s_amount_message_delta_ml);
  } else if (s_amount_message_delta_ml < 0) {
    snprintf(s_message_text, sizeof(s_message_text), "%d mL",
             s_amount_message_delta_ml);
  } else {
    snprintf(s_message_text, sizeof(s_message_text), "0 mL");
  }
  s_message_frames = MESSAGE_FRAMES;
  schedule_animation_timer();
}

static void show_text_message(const char *text) {
  s_amount_message_is_delta = false;
  s_amount_message_delta_ml = 0;
  snprintf(s_message_text, sizeof(s_message_text), "%s", text);
  s_message_frames = MESSAGE_FRAMES;
  schedule_animation_timer();
}

static void add_amount(int amount_ml) {
  reset_if_new_day();

  amount_ml = clamp_int(amount_ml, MIN_BUTTON_ML, MAX_BUTTON_ML);
  const int previous_total = s_total_ml;
  const int previous_progress = progress_permille_for_ml(previous_total);
  const time_t previous_last_drink_time = s_last_drink_time;

  s_total_ml = clamp_int(s_total_ml + amount_ml, 0, MAX_TOTAL_ML);
  const int actual_added_ml = clamp_int(s_total_ml - previous_total, 0, MAX_TOTAL_ML);
  s_last_drink_time = time(NULL);
  remember_undo_snapshot(previous_total, s_total_ml, previous_last_drink_time);
  if (actual_added_ml > 0) {
    mark_day_changed();
  }
  save_progress();
  save_reminder_state();
  request_phone_sync();

  const int current_progress = progress_permille_for_ml(s_total_ml);

  if ((previous_progress < 250 && current_progress >= 250) ||
      (previous_progress < 500 && current_progress >= 500) ||
      (previous_progress < 750 && current_progress >= 750)) {
    trigger_milestone_effect();
  }

  if (previous_progress < 1000 && current_progress >= 1000) {
    s_goal_frames = GOAL_FRAMES;
    trigger_milestone_effect();
    play_goal_haptic();
  } else {
    play_fill_haptic(actual_added_ml);
  }

  show_amount_message("+", actual_added_ml);
  start_water_animation(previous_total, s_total_ml);
  if (actual_added_ml > 0) {
    complete_reminder_action();
  }
  schedule_next_reminder();
}

static void subtract_amount(int amount_ml) {
  reset_if_new_day();

  amount_ml = clamp_int(amount_ml, MIN_BUTTON_ML, MAX_BUTTON_ML);

  if (s_total_ml <= 0) {
    show_text_message(app_i18n_strings()->already_zero);
    play_boundary_haptic();
    mark_dirty();
    return;
  }

  const int previous_total = s_total_ml;
  const time_t previous_last_drink_time = s_last_drink_time;
  const int actual_removed_ml = clamp_int(amount_ml, 0, s_total_ml);
  s_total_ml = clamp_int(s_total_ml - actual_removed_ml, 0, MAX_TOTAL_ML);
  s_goal_frames = 0;
  remember_undo_snapshot(previous_total, s_total_ml, previous_last_drink_time);
  mark_day_changed();
  save_progress();
  request_phone_sync();

  play_drain_haptic();

  show_amount_message("-", actual_removed_ml);
  start_water_animation(previous_total, s_total_ml);
  schedule_next_reminder();
}

static void reset_today(void) {
  reset_if_new_day();

  if (s_total_ml <= 0) {
    show_text_message(app_i18n_strings()->already_zero);
    play_boundary_haptic();
    mark_dirty();
    return;
  }

  const int previous_total = s_total_ml;
  const time_t previous_last_drink_time = s_last_drink_time;
  s_total_ml = 0;
  s_goal_frames = 0;
  s_effect_frames = 0;
  remember_undo_snapshot(previous_total, s_total_ml, previous_last_drink_time);
  mark_day_changed();
  save_progress();
  request_phone_sync();

  play_drain_haptic();

  show_text_message(app_i18n_strings()->today_cleared);
  start_water_animation(previous_total, s_total_ml);
  schedule_next_reminder();
}

static void undo_last_change(void) {
  reset_if_new_day();

  if (s_undo_count <= 0) {
    clear_undo_snapshot();
    show_text_message(app_i18n_strings()->nothing_to_undo);
    play_boundary_haptic();
    mark_dirty();
    return;
  }

  UndoEntry entry = s_undo_stack[s_undo_count - 1];
  if (!undo_entry_is_valid(&entry) || s_total_ml != entry.to_ml) {
    clear_undo_snapshot();
    show_text_message(app_i18n_strings()->nothing_to_undo);
    play_boundary_haptic();
    mark_dirty();
    return;
  }

  const int previous_total = s_total_ml;
  s_total_ml = clamp_int(entry.from_ml, 0, MAX_TOTAL_ML);
  s_last_drink_time = (time_t)entry.previous_last_drink_time;
  s_goal_frames = 0;
  s_effect_frames = 0;
  s_undo_count--;
  save_undo_snapshot();
  mark_day_changed();
  save_progress();
  save_reminder_state();
  request_phone_sync();

  if (s_total_ml > previous_total) {
    play_fill_haptic(s_total_ml - previous_total);
  } else {
    play_drain_haptic();
  }
  show_text_message(app_i18n_strings()->undo_done);
  start_water_animation(previous_total, s_total_ml);
  schedule_next_reminder();
}

static void handle_reminder_event(bool launched_app, bool is_follow_up) {
  s_wakeup_id = -1;
  save_reminder_state();
  reset_if_new_day();

  const time_t now = time(NULL);
  const time_t start = local_timestamp_for_day_minute(
    now, 0, s_reminder_start_minutes);
  const time_t end = local_timestamp_for_day_minute(
    now, 0, s_reminder_end_minutes);
  const bool can_interrupt = s_reminders_enabled && s_total_ml < s_target_ml &&
    now >= start && now < end && !quiet_time_is_active();

  if (launched_app) {
    s_launched_by_reminder = true;
  }
  if (!can_interrupt) {
    if (reminder_is_pending()) {
      // A suppressed nudge must not create a chain of silent wakeups.
      s_reminder_follow_up_count = reminder_follow_up_limit();
    }
    s_last_reminder_time = now;
    save_reminder_state();
    schedule_next_reminder();
    schedule_reminder_exit(REMINDER_QUIET_DISMISS_MS);
    return;
  }

  if (!reminder_is_pending()) {
    s_reminder_pending_since = now;
    s_reminder_pending_day_key = s_day_key;
    s_reminder_follow_up_count = 0;
  }
  if (is_follow_up) {
    s_reminder_follow_up_count =
      min_int(s_reminder_follow_up_count + 1,
              reminder_follow_up_limit());
  } else {
    s_reminder_follow_up_count = 0;
  }
  s_last_reminder_time = now;
  s_reminder_prompt_active = true;
  save_reminder_state();
  update_reminder_glance();
  schedule_next_reminder();

  play_reminder_haptic(
    is_follow_up ? s_reminder_follow_up_count : 0);

  if (!s_reminder_keep_open) {
    schedule_reminder_exit(REMINDER_BRIEF_DISMISS_MS);
  }
  mark_dirty();
}

static void wakeup_handler(WakeupId wakeup_id, int32_t cookie) {
  (void)wakeup_id;

  if (cookie == REMINDER_WAKEUP_COOKIE ||
      cookie == REMINDER_FOLLOW_UP_WAKEUP_COOKIE) {
    handle_reminder_event(
      false, cookie == REMINDER_FOLLOW_UP_WAKEUP_COOKIE);
  }
}

static void reset_combo_timer_handler(void *context) {
  (void)context;
  s_reset_combo_timer = NULL;

  if (!s_reset_combo_active || !s_up_is_down || !s_down_is_down) {
    return;
  }

  s_reset_combo_fired = true;
  s_up_long_fired = true;
  s_down_long_fired = true;
  reset_today();
}

static void stats_combo_timer_handler(void *context) {
  (void)context;
  s_stats_combo_timer = NULL;

  if (!s_stats_combo_active || !s_up_is_down || !s_select_is_down) {
    return;
  }

  s_stats_combo_fired = true;
  s_up_long_fired = true;
  s_select_long_fired = true;
}

static void maybe_start_stats_combo(void) {
  if (!s_up_is_down || !s_select_is_down || s_stats_combo_active ||
      s_reset_combo_active || s_reminder_prompt_active) {
    return;
  }

  s_stats_combo_active = true;
  s_stats_combo_fired = false;

  if (s_up_long_timer) {
    app_timer_cancel(s_up_long_timer);
    s_up_long_timer = NULL;
  }
  if (s_select_long_timer) {
    app_timer_cancel(s_select_long_timer);
    s_select_long_timer = NULL;
  }

  s_stats_combo_timer = app_timer_register(
    STATS_COMBO_PRESS_MS, stats_combo_timer_handler, NULL);
}

static void stats_combo_state_if_released(void) {
  if (s_stats_combo_timer) {
    app_timer_cancel(s_stats_combo_timer);
    s_stats_combo_timer = NULL;
  }
  if (s_up_is_down || s_select_is_down) {
    return;
  }

  const bool should_open = s_stats_combo_fired;
  s_stats_combo_active = false;
  s_stats_combo_fired = false;
  s_up_long_fired = false;
  s_select_long_fired = false;

  if (should_open) {
    show_stats_window();
  }
}

static void maybe_start_reset_combo(void) {
  if (!s_up_is_down || !s_down_is_down || s_reset_combo_active ||
      s_stats_combo_active) {
    return;
  }

  s_reset_combo_active = true;

  if (s_up_long_timer) {
    app_timer_cancel(s_up_long_timer);
    s_up_long_timer = NULL;
  }

  if (s_down_long_timer) {
    app_timer_cancel(s_down_long_timer);
    s_down_long_timer = NULL;
  }

  if (!s_reset_combo_timer) {
    s_reset_combo_timer = app_timer_register(RESET_COMBO_PRESS_MS,
                                             reset_combo_timer_handler, NULL);
  }
}

static void reset_combo_state_if_released(void) {
  if (s_up_is_down || s_down_is_down) {
    return;
  }

  if (s_reset_combo_timer) {
    app_timer_cancel(s_reset_combo_timer);
    s_reset_combo_timer = NULL;
  }

  s_reset_combo_active = false;
  s_reset_combo_fired = false;
}

static bool sync_date_is_recent(int date_key) {
  for (int offset = -(HYDRATION_HISTORY_CAPACITY - 1); offset <= 0; offset++) {
    if (hydration_date_key_for_offset(offset) == date_key) {
      return true;
    }
  }
  return false;
}

static void cancel_sync_retry_timer(void) {
  if (s_sync_retry_timer) {
    app_timer_cancel(s_sync_retry_timer);
    s_sync_retry_timer = NULL;
  }
}

static void cancel_sync_restore_timer(void) {
  if (s_sync_restore_timer) {
    app_timer_cancel(s_sync_restore_timer);
    s_sync_restore_timer = NULL;
  }
}

static void sync_send_next(void);

static void sync_retry_timer_handler(void *context) {
  (void)context;
  s_sync_retry_timer = NULL;
  sync_send_next();
}

static void schedule_sync_retry(void) {
  if (!s_sync_retry_timer) {
    s_sync_retry_timer = app_timer_register(
      SYNC_RETRY_MS, sync_retry_timer_handler, NULL);
  }
}

static void finish_restore(void) {
  cancel_sync_restore_timer();
  s_restore_needed = false;
  s_restore_hello_sent = false;
  s_sync_active = false;
  persist_write_int(PERSIST_KEY_SYNC_INITIALIZED, SYNC_PROTOCOL_VERSION);
  request_phone_sync();
}

static void sync_restore_timer_handler(void *context) {
  (void)context;
  s_sync_restore_timer = NULL;
  finish_restore();
}

static void schedule_restore_finish(uint32_t delay_ms) {
  cancel_sync_restore_timer();
  s_sync_restore_timer = app_timer_register(
    delay_ms, sync_restore_timer_handler, NULL);
}

static void prepare_full_sync(void) {
  save_progress();
  s_sync_day_count = hydration_history_copy(
    s_sync_days, HYDRATION_HISTORY_CAPACITY);
  s_sync_day_index = 0;
  s_sync_active = true;
  s_sync_resync_needed = false;
  sync_send_next();
}

static bool send_sync_hello(void) {
  DictionaryIterator *iter = NULL;
  if (app_message_outbox_begin(&iter) != APP_MSG_OK || !iter) {
    return false;
  }

  dict_write_int32(iter, MESSAGE_KEY_SYNC_COMMAND,
                   SYNC_COMMAND_WATCH_HELLO);
  dict_write_int32(iter, MESSAGE_KEY_SYNC_PROTOCOL, SYNC_PROTOCOL_VERSION);
  dict_write_int32(iter, MESSAGE_KEY_SYNC_RESTORE_NEEDED,
                   s_restore_needed ? 1 : 0);
  s_sync_outbox_state = SYNC_OUTBOX_HELLO;
  if (app_message_outbox_send() != APP_MSG_OK) {
    s_sync_outbox_state = SYNC_OUTBOX_IDLE;
    return false;
  }
  return true;
}

static bool send_sync_day(const HydrationHistoryDay *day) {
  if (!day) {
    return false;
  }

  DictionaryIterator *iter = NULL;
  if (app_message_outbox_begin(&iter) != APP_MSG_OK || !iter) {
    return false;
  }

  dict_write_int32(iter, MESSAGE_KEY_SYNC_COMMAND, SYNC_COMMAND_WATCH_DAY);
  dict_write_int32(iter, MESSAGE_KEY_SYNC_PROTOCOL, SYNC_PROTOCOL_VERSION);
  dict_write_int32(iter, MESSAGE_KEY_SYNC_DATE_KEY, day->date_key);
  dict_write_int32(iter, MESSAGE_KEY_SYNC_TOTAL_ML, day->total_ml);
  dict_write_int32(iter, MESSAGE_KEY_SYNC_TARGET_ML, day->target_ml);
  dict_write_int32(iter, MESSAGE_KEY_SYNC_REVISION, day->revision);
  dict_write_int32(iter, MESSAGE_KEY_SYNC_UPDATED_AT, day->updated_at);
  s_sync_outbox_state = SYNC_OUTBOX_DAY;
  if (app_message_outbox_send() != APP_MSG_OK) {
    s_sync_outbox_state = SYNC_OUTBOX_IDLE;
    return false;
  }
  return true;
}

static bool send_sync_complete(void) {
  DictionaryIterator *iter = NULL;
  if (app_message_outbox_begin(&iter) != APP_MSG_OK || !iter) {
    return false;
  }

  dict_write_int32(iter, MESSAGE_KEY_SYNC_COMMAND,
                   SYNC_COMMAND_WATCH_COMPLETE);
  dict_write_int32(iter, MESSAGE_KEY_SYNC_PROTOCOL, SYNC_PROTOCOL_VERSION);
  s_sync_outbox_state = SYNC_OUTBOX_COMPLETE;
  if (app_message_outbox_send() != APP_MSG_OK) {
    s_sync_outbox_state = SYNC_OUTBOX_IDLE;
    return false;
  }
  return true;
}

static void sync_send_next(void) {
  cancel_sync_retry_timer();

  if (!s_phone_ready || s_sync_outbox_state != SYNC_OUTBOX_IDLE) {
    return;
  }

  bool sent = false;
  if (s_restore_needed) {
    if (s_restore_hello_sent) {
      return;
    }
    s_sync_active = true;
    sent = send_sync_hello();
  } else if (s_sync_active &&
             s_sync_day_index < s_sync_day_count) {
    sent = send_sync_day(&s_sync_days[s_sync_day_index]);
  } else if (s_sync_active) {
    sent = send_sync_complete();
  }

  if (!sent && s_sync_active) {
    schedule_sync_retry();
  }
}

static void request_phone_sync(void) {
  s_sync_resync_needed = true;
  if (!s_phone_ready || s_sync_outbox_state != SYNC_OUTBOX_IDLE) {
    return;
  }

  if (s_restore_needed) {
    sync_send_next();
    return;
  }

  if (!s_sync_active) {
    prepare_full_sync();
  }
}

static bool apply_restored_day(int date_key, int total_ml, int target_ml,
                               int revision, int updated_at) {
  if (!sync_date_is_recent(date_key) ||
      total_ml < 0 || total_ml > MAX_TOTAL_ML ||
      target_ml < MIN_TARGET_ML || target_ml > MAX_TARGET_ML ||
      revision <= 0 || updated_at < 0) {
    return false;
  }

  HydrationHistoryDay local_day;
  const bool has_local_day = hydration_history_get(date_key, &local_day);
  const bool incoming_is_newer = !has_local_day ||
    updated_at > local_day.updated_at ||
    (updated_at == local_day.updated_at && revision > local_day.revision);
  if (!incoming_is_newer) {
    return false;
  }

  if (date_key == s_day_key) {
    const int previous_total = s_total_ml;
    s_total_ml = total_ml;
    s_day_target_ml = target_ml;
    s_day_revision = revision;
    s_day_updated_at = updated_at;
    if (s_total_ml > 0 && updated_at > 0) {
      s_last_drink_time = (time_t)updated_at;
    }
    clear_undo_snapshot();
    save_progress();
    save_reminder_state();
    if (s_total_ml > previous_total && reminder_is_pending()) {
      clear_pending_reminder();
    }
    if (previous_total != s_total_ml) {
      start_water_animation(previous_total, s_total_ml);
    }
    schedule_next_reminder();
  } else {
    hydration_history_store(date_key, total_ml, target_ml,
                            revision, updated_at);
  }

  s_sync_resync_needed = true;
  mark_dirty();
  return true;
}

static void sync_interaction_settings_to_phone(void) {
  DictionaryIterator *iter = NULL;
  if (app_message_outbox_begin(&iter) != APP_MSG_OK || !iter) {
    return;
  }

  dict_write_int32(iter, MESSAGE_KEY_ADD_ML, s_add_ml);
  dict_write_int32(iter, MESSAGE_KEY_CORRECTION_ML, s_correction_ml);
  dict_write_int32(iter, MESSAGE_KEY_BUTTON_MODE, s_button_mode);
  app_message_outbox_send();
}

static void finish_update_intro(ButtonMode mode) {
  s_button_mode = mode;
  s_update_intro_active = false;
  s_up_is_down = false;
  s_select_is_down = false;
  s_down_is_down = false;
  s_up_long_fired = false;
  s_select_long_fired = false;
  s_down_long_fired = false;
  s_stats_combo_active = false;
  s_stats_combo_fired = false;
  s_reset_combo_active = false;
  s_reset_combo_fired = false;
  persist_write_int(PERSIST_KEY_UPDATE_INTRO_VERSION, UPDATE_INTRO_VERSION);
  save_settings();
  sync_interaction_settings_to_phone();
  show_text_message(app_i18n_strings()->controls_saved);
  play_fill_haptic(50);
  mark_dirty();
}

static void handle_update_intro_button(ButtonId button_id) {
  if (!s_update_intro_active) {
    return;
  }

  finish_update_intro(button_id == BUTTON_ID_DOWN
                      ? BUTTON_MODE_CLASSIC
                      : BUTTON_MODE_CORRECTION);
}

static void perform_correction_add(void) {
  add_amount(s_add_ml);
}

static void perform_correction_select(void) {
  if (s_reminder_prompt_active) {
    perform_correction_add();
    return;
  }

  show_stats_window();
}

static void perform_correction_subtract(void) {
  if (s_reminder_prompt_active) {
    perform_correction_add();
    return;
  }

  subtract_amount(s_correction_ml);
}

static void up_long_timer_handler(void *context) {
  (void)context;
  s_up_long_timer = NULL;

  if (!s_up_is_down || s_reset_combo_active || s_stats_combo_active ||
      s_button_mode == BUTTON_MODE_CORRECTION) {
    return;
  }

  s_up_long_fired = true;
  subtract_amount(s_small_ml);
}

static void select_long_timer_handler(void *context) {
  (void)context;
  s_select_long_timer = NULL;

  if (!s_select_is_down || s_stats_combo_active || s_reset_combo_active) {
    return;
  }

  s_select_long_fired = true;
  if (s_button_mode == BUTTON_MODE_CORRECTION) {
    undo_last_change();
  } else {
    subtract_amount(s_medium_ml);
  }
}

static void down_long_timer_handler(void *context) {
  (void)context;
  s_down_long_timer = NULL;

  if (!s_down_is_down || s_reset_combo_active || s_stats_combo_active ||
      s_button_mode == BUTTON_MODE_CORRECTION) {
    return;
  }

  s_down_long_fired = true;
  subtract_amount(s_large_ml);
}

static void up_raw_down_handler(ClickRecognizerRef recognizer, void *context) {
  (void)recognizer;
  (void)context;

  if (consume_quick_launch_input(BUTTON_ID_UP, true)) {
    return;
  }

  if (s_up_is_down) {
    return;
  }

  s_up_is_down = true;
  s_up_long_fired = false;

  if (s_update_intro_active) {
    return;
  }

  if (s_button_mode == BUTTON_MODE_CORRECTION) {
    maybe_start_reset_combo();
    return;
  }

  maybe_start_stats_combo();
  if (!s_stats_combo_active && !s_reset_combo_active) {
    maybe_start_reset_combo();
  }

  if (!s_reset_combo_active && !s_stats_combo_active) {
    s_up_long_timer = app_timer_register(RIGHT_LONG_PRESS_MS, up_long_timer_handler, NULL);
  }
}

static void up_raw_up_handler(ClickRecognizerRef recognizer, void *context) {
  (void)recognizer;
  (void)context;

  if (consume_quick_launch_input(BUTTON_ID_UP, false)) {
    return;
  }

  if (!s_up_is_down) {
    return;
  }

  s_up_is_down = false;

  if (s_up_long_timer) {
    app_timer_cancel(s_up_long_timer);
    s_up_long_timer = NULL;
  }

  if (s_update_intro_active) {
    handle_update_intro_button(BUTTON_ID_UP);
    return;
  }

  if (s_stats_combo_active) {
    stats_combo_state_if_released();
    return;
  }

  if (s_reset_combo_active) {
    reset_combo_state_if_released();
    s_up_long_fired = false;
    return;
  }

  if (!s_up_long_fired) {
    if (s_button_mode == BUTTON_MODE_CORRECTION) {
      perform_correction_add();
    } else {
      add_amount(s_small_ml);
    }
  }

  s_up_long_fired = false;
}

static void select_raw_down_handler(ClickRecognizerRef recognizer, void *context) {
  (void)recognizer;
  (void)context;

  if (consume_quick_launch_input(BUTTON_ID_SELECT, true)) {
    return;
  }

  if (s_select_is_down) {
    return;
  }

  s_select_is_down = true;
  s_select_long_fired = false;

  if (s_update_intro_active) {
    return;
  }

  if (s_button_mode == BUTTON_MODE_CORRECTION) {
    if (!s_reminder_prompt_active) {
      s_select_long_timer = app_timer_register(
        RIGHT_LONG_PRESS_MS, select_long_timer_handler, NULL);
    }
    return;
  }

  maybe_start_stats_combo();

  if (!s_stats_combo_active && !s_reset_combo_active) {
    s_select_long_timer = app_timer_register(
      RIGHT_LONG_PRESS_MS, select_long_timer_handler, NULL);
  }
}

static void select_raw_up_handler(ClickRecognizerRef recognizer, void *context) {
  (void)recognizer;
  (void)context;

  if (consume_quick_launch_input(BUTTON_ID_SELECT, false)) {
    return;
  }

  if (!s_select_is_down) {
    return;
  }

  s_select_is_down = false;

  if (s_select_long_timer) {
    app_timer_cancel(s_select_long_timer);
    s_select_long_timer = NULL;
  }

  if (s_update_intro_active) {
    handle_update_intro_button(BUTTON_ID_SELECT);
    return;
  }

  if (s_stats_combo_active) {
    stats_combo_state_if_released();
    return;
  }

  if (s_reset_combo_active) {
    return;
  }

  if (!s_select_long_fired) {
    if (s_button_mode == BUTTON_MODE_CORRECTION) {
      perform_correction_select();
    } else {
      add_amount(s_medium_ml);
    }
  }

  s_select_long_fired = false;
}

static void down_raw_down_handler(ClickRecognizerRef recognizer, void *context) {
  (void)recognizer;
  (void)context;

  if (consume_quick_launch_input(BUTTON_ID_DOWN, true)) {
    return;
  }

  if (s_down_is_down) {
    return;
  }

  s_down_is_down = true;
  s_down_long_fired = false;

  if (s_update_intro_active) {
    return;
  }

  if (!s_stats_combo_active) {
    maybe_start_reset_combo();
  }

  if (s_button_mode == BUTTON_MODE_CORRECTION) {
    return;
  }

  if (!s_reset_combo_active && !s_stats_combo_active) {
    s_down_long_timer = app_timer_register(RIGHT_LONG_PRESS_MS,
                                           down_long_timer_handler, NULL);
  }
}

static void down_raw_up_handler(ClickRecognizerRef recognizer, void *context) {
  (void)recognizer;
  (void)context;

  if (consume_quick_launch_input(BUTTON_ID_DOWN, false)) {
    return;
  }

  if (!s_down_is_down) {
    return;
  }

  s_down_is_down = false;

  if (s_down_long_timer) {
    app_timer_cancel(s_down_long_timer);
    s_down_long_timer = NULL;
  }

  if (s_update_intro_active) {
    handle_update_intro_button(BUTTON_ID_DOWN);
    return;
  }

  if (s_stats_combo_active) {
    return;
  }

  if (s_reset_combo_active) {
    reset_combo_state_if_released();
    return;
  }

  if (!s_down_long_fired) {
    if (s_button_mode == BUTTON_MODE_CORRECTION) {
      perform_correction_subtract();
    } else {
      add_amount(s_large_ml);
    }
  }

  s_down_long_fired = false;
}

static void back_raw_down_handler(ClickRecognizerRef recognizer, void *context) {
  (void)recognizer;
  (void)context;
  if (consume_quick_launch_input(BUTTON_ID_BACK, true)) {
    return;
  }

  s_back_is_down = true;
}

static void back_raw_up_handler(ClickRecognizerRef recognizer, void *context) {
  (void)recognizer;
  (void)context;
  if (consume_quick_launch_input(BUTTON_ID_BACK, false)) {
    return;
  }
  if (!s_back_is_down) {
    return;
  }

  s_back_is_down = false;
  window_stack_pop(true);
}

static void click_config_provider(void *context) {
  (void)context;
  window_raw_click_subscribe(BUTTON_ID_UP, up_raw_down_handler, up_raw_up_handler, NULL);
  window_raw_click_subscribe(BUTTON_ID_SELECT,
                             select_raw_down_handler, select_raw_up_handler, NULL);
  window_raw_click_subscribe(BUTTON_ID_DOWN, down_raw_down_handler, down_raw_up_handler, NULL);
  window_raw_click_subscribe(BUTTON_ID_BACK,
                             back_raw_down_handler, back_raw_up_handler, NULL);
}

static void tick_handler(struct tm *tick_time, TimeUnits units_changed) {
  (void)tick_time;
  reset_if_new_day();

  if (reminder_is_pending() &&
      !reminder_pending_is_valid_at(time(NULL))) {
    clear_pending_reminder();
    schedule_next_reminder();
  }

  if (units_changed & DAY_UNIT) {
    schedule_next_reminder();
  }

  mark_dirty();
}

static int tuple_to_int(const Tuple *tuple, int fallback) {
  if (!tuple) {
    return fallback;
  }

  if (tuple->type == TUPLE_CSTRING) {
    const char *value = (const char *)tuple->value;
    if (tuple->length < 2 || tuple->length > 12 ||
        value[tuple->length - 1] != '\0') {
      return fallback;
    }

    uint16_t index = 0;
    bool negative = false;
    if (value[index] == '-') {
      negative = true;
      index++;
    } else if (value[index] == '+') {
      index++;
    }
    if (index >= tuple->length - 1) {
      return fallback;
    }

    const uint32_t limit = negative ? 2147483648u : 2147483647u;
    uint32_t parsed = 0;
    for (; index < tuple->length - 1; index++) {
      const char character = value[index];
      if (character < '0' || character > '9') {
        return fallback;
      }
      const uint32_t digit = (uint32_t)(character - '0');
      if (parsed > (limit - digit) / 10u) {
        return fallback;
      }
      parsed = parsed * 10u + digit;
    }
    if (!negative) {
      return (int32_t)parsed;
    }
    return parsed == 2147483648u
      ? INT32_MIN
      : -(int32_t)parsed;
  }

  if (tuple->type == TUPLE_INT) {
    switch (tuple->length) {
      case 1:
        return tuple->value->int8;
      case 2:
        return tuple->value->int16;
      case 4:
        return tuple->value->int32;
      default:
        return fallback;
    }
  }

  if (tuple->type == TUPLE_UINT) {
    switch (tuple->length) {
      case 1:
        return tuple->value->uint8;
      case 2:
        return tuple->value->uint16;
      case 4:
        return tuple->value->uint32 <= INT32_MAX
          ? (int32_t)tuple->value->uint32
          : fallback;
      default:
        return fallback;
    }
  }

  return fallback;
}

static void inbox_received_handler(DictionaryIterator *iter, void *context) {
  (void)context;

  s_phone_ready = true;

  Tuple *sync_command_tuple = dict_find(iter, MESSAGE_KEY_SYNC_COMMAND);
  if (sync_command_tuple) {
    const int sync_command = tuple_to_int(sync_command_tuple, 0);
    const int protocol = tuple_to_int(
      dict_find(iter, MESSAGE_KEY_SYNC_PROTOCOL), 0);
    if (protocol != SYNC_PROTOCOL_VERSION) {
      return;
    }

    if (sync_command == SYNC_COMMAND_PHONE_RESTORE_DAY) {
      apply_restored_day(
        tuple_to_int(dict_find(iter, MESSAGE_KEY_SYNC_DATE_KEY), 0),
        tuple_to_int(dict_find(iter, MESSAGE_KEY_SYNC_TOTAL_ML), -1),
        tuple_to_int(dict_find(iter, MESSAGE_KEY_SYNC_TARGET_ML), 0),
        tuple_to_int(dict_find(iter, MESSAGE_KEY_SYNC_REVISION), 0),
        tuple_to_int(dict_find(iter, MESSAGE_KEY_SYNC_UPDATED_AT), -1));
      if (s_restore_needed) {
        schedule_restore_finish(SYNC_RESTORE_TIMEOUT_MS);
      } else {
        request_phone_sync();
      }
      return;
    }

    if (sync_command == SYNC_COMMAND_PHONE_RESTORE_COMPLETE) {
      if (s_restore_needed) {
        schedule_restore_finish(SYNC_RESTORE_SETTLE_MS);
      } else {
        request_phone_sync();
      }
      return;
    }

    if (sync_command == SYNC_COMMAND_PHONE_REQUEST_SYNC) {
      request_phone_sync();
      return;
    }
  }

  Tuple *target_tuple = dict_find(iter, MESSAGE_KEY_TARGET_ML);
  Tuple *glass_tuple = dict_find(iter, MESSAGE_KEY_GLASS_ML);
  Tuple *small_tuple = dict_find(iter, MESSAGE_KEY_SMALL_ML);
  Tuple *medium_tuple = dict_find(iter, MESSAGE_KEY_MEDIUM_ML);
  Tuple *large_tuple = dict_find(iter, MESSAGE_KEY_LARGE_ML);
  Tuple *vibration_tuple = dict_find(iter, MESSAGE_KEY_VIBRATION);
  Tuple *display_unit_tuple = dict_find(iter, MESSAGE_KEY_DISPLAY_UNIT);
  Tuple *reminders_enabled_tuple = dict_find(iter, MESSAGE_KEY_REMINDERS_ENABLED);
  Tuple *reminder_start_tuple = dict_find(iter, MESSAGE_KEY_REMINDER_START_MINUTES);
  Tuple *reminder_end_tuple = dict_find(iter, MESSAGE_KEY_REMINDER_END_MINUTES);
  Tuple *reminder_mode_tuple = dict_find(iter, MESSAGE_KEY_REMINDER_MODE);
  Tuple *reminder_follow_up_mode_tuple =
    dict_find(iter, MESSAGE_KEY_REMINDER_FOLLOW_UP_MODE);
  Tuple *reminder_follow_up_minutes_tuple =
    dict_find(iter, MESSAGE_KEY_REMINDER_FOLLOW_UP_MINUTES);
  Tuple *reminder_max_follow_ups_tuple =
    dict_find(iter, MESSAGE_KEY_REMINDER_MAX_FOLLOW_UPS);
  Tuple *reminder_keep_open_tuple =
    dict_find(iter, MESSAGE_KEY_REMINDER_KEEP_OPEN);
  Tuple *reminder_escalate_haptic_tuple =
    dict_find(iter, MESSAGE_KEY_REMINDER_ESCALATE_HAPTIC);
  Tuple *goal_glasses_tuple = dict_find(iter, MESSAGE_KEY_GOAL_GLASSES);
  Tuple *goal_mode_tuple = dict_find(iter, MESSAGE_KEY_GOAL_MODE);
  Tuple *language_tuple = dict_find(iter, MESSAGE_KEY_LANGUAGE);
  Tuple *add_tuple = dict_find(iter, MESSAGE_KEY_ADD_ML);
  Tuple *correction_tuple = dict_find(iter, MESSAGE_KEY_CORRECTION_ML);
  Tuple *button_mode_tuple = dict_find(iter, MESSAGE_KEY_BUTTON_MODE);
  Tuple *over_goal_layer_tuple = dict_find(iter, MESSAGE_KEY_OVER_GOAL_LAYER);

  if (target_tuple) {
    s_target_ml = tuple_to_int(target_tuple, s_target_ml);
  }

  if (glass_tuple) {
    s_glass_ml = tuple_to_int(glass_tuple, s_glass_ml);
  }

  if (small_tuple) {
    s_small_ml = tuple_to_int(small_tuple, s_small_ml);
  }

  if (medium_tuple) {
    s_medium_ml = tuple_to_int(medium_tuple, s_medium_ml);
  }

  if (large_tuple) {
    s_large_ml = tuple_to_int(large_tuple, s_large_ml);
  }

  if (add_tuple) {
    s_add_ml = tuple_to_int(add_tuple, s_add_ml);
  }

  if (correction_tuple) {
    s_correction_ml = tuple_to_int(correction_tuple, s_correction_ml);
  }

  if (button_mode_tuple) {
    s_button_mode = tuple_to_int(button_mode_tuple, s_button_mode);
    persist_write_int(PERSIST_KEY_UPDATE_INTRO_VERSION, UPDATE_INTRO_VERSION);
    s_update_intro_active = false;
  }

  if (vibration_tuple) {
    s_vibration_enabled = tuple_to_int(vibration_tuple, s_vibration_enabled ? 1 : 0) != 0;
  }

  if (display_unit_tuple) {
    s_display_unit = tuple_to_int(display_unit_tuple, s_display_unit);
  }

  if (over_goal_layer_tuple) {
    s_over_goal_layer_enabled = tuple_to_int(
      over_goal_layer_tuple, s_over_goal_layer_enabled ? 1 : 0) != 0;
  }

  if (reminders_enabled_tuple) {
    s_reminders_enabled = tuple_to_int(
      reminders_enabled_tuple, s_reminders_enabled ? 1 : 0) != 0;
  }

  if (reminder_start_tuple) {
    s_reminder_start_minutes = tuple_to_int(
      reminder_start_tuple, s_reminder_start_minutes);
  }

  if (reminder_end_tuple) {
    s_reminder_end_minutes = tuple_to_int(
      reminder_end_tuple, s_reminder_end_minutes);
  }

  if (reminder_mode_tuple) {
    s_reminder_mode = tuple_to_int(reminder_mode_tuple, s_reminder_mode);
  }

  if (reminder_follow_up_mode_tuple) {
    s_reminder_follow_up_mode = tuple_to_int(
      reminder_follow_up_mode_tuple, s_reminder_follow_up_mode);
  }

  if (reminder_follow_up_minutes_tuple) {
    s_reminder_follow_up_minutes = tuple_to_int(
      reminder_follow_up_minutes_tuple, s_reminder_follow_up_minutes);
  }

  if (reminder_max_follow_ups_tuple) {
    s_reminder_max_follow_ups = tuple_to_int(
      reminder_max_follow_ups_tuple, s_reminder_max_follow_ups);
  }

  if (reminder_keep_open_tuple) {
    s_reminder_keep_open = tuple_to_int(
      reminder_keep_open_tuple, s_reminder_keep_open ? 1 : 0) != 0;
  }

  if (reminder_escalate_haptic_tuple) {
    s_reminder_escalate_haptic = tuple_to_int(
      reminder_escalate_haptic_tuple,
      s_reminder_escalate_haptic ? 1 : 0) != 0;
  }

  if (goal_glasses_tuple) {
    s_goal_glasses = tuple_to_int(goal_glasses_tuple, s_goal_glasses);
  }

  if (goal_mode_tuple) {
    s_goal_mode = tuple_to_int(goal_mode_tuple, s_goal_mode);
  }

  if (language_tuple) {
    s_language = tuple_to_int(language_tuple, s_language);
  }

  const int previous_day_target_ml = s_day_target_ml;
  sanitize_settings();
  s_day_target_ml = s_target_ml;
  if (previous_day_target_ml != s_day_target_ml && !s_restore_needed) {
    mark_day_changed();
  }
  sync_embedded_fonts();
  save_progress();
  save_settings();
  schedule_next_reminder();
  update_reminder_glance();
  if (s_reminder_prompt_active && s_launched_by_reminder &&
      !s_reminder_keep_open) {
    schedule_reminder_exit(REMINDER_BRIEF_DISMISS_MS);
  } else if (s_reminder_keep_open && s_reminder_exit_timer) {
    app_timer_cancel(s_reminder_exit_timer);
    s_reminder_exit_timer = NULL;
  }
  request_phone_sync();
  mark_dirty();
}

static void inbox_dropped_handler(AppMessageResult reason, void *context) {
  (void)context;
  APP_LOG(APP_LOG_LEVEL_DEBUG, "Settings message dropped: %d", reason);
}

static void outbox_failed_handler(DictionaryIterator *iter, AppMessageResult reason, void *context) {
  (void)iter;
  (void)context;
  APP_LOG(APP_LOG_LEVEL_DEBUG, "Outbox failed: %d", reason);
  if (s_sync_outbox_state != SYNC_OUTBOX_IDLE) {
    s_sync_outbox_state = SYNC_OUTBOX_IDLE;
    schedule_sync_retry();
  }
}

static void outbox_sent_handler(DictionaryIterator *iter, void *context) {
  (void)iter;
  (void)context;

  const SyncOutboxState completed_state = s_sync_outbox_state;
  s_sync_outbox_state = SYNC_OUTBOX_IDLE;

  if (completed_state == SYNC_OUTBOX_HELLO) {
    s_restore_hello_sent = true;
    schedule_restore_finish(SYNC_RESTORE_TIMEOUT_MS);
    return;
  }

  if (completed_state == SYNC_OUTBOX_DAY) {
    s_sync_day_index++;
    sync_send_next();
    return;
  }

  if (completed_state == SYNC_OUTBOX_COMPLETE) {
    s_sync_active = false;
    if (s_sync_resync_needed) {
      prepare_full_sync();
    }
  }
}

static void window_load(Window *window) {
  Layer *window_layer = window_get_root_layer(window);
  GRect bounds = layer_get_bounds(window_layer);

  s_canvas_layer = layer_create(bounds);
  layer_set_update_proc(s_canvas_layer, draw_canvas);
  layer_add_child(window_layer, s_canvas_layer);
  window_set_click_config_provider(window, click_config_provider);
}

static void window_unload(Window *window) {
  (void)window;

  if (s_canvas_layer) {
    layer_destroy(s_canvas_layer);
    s_canvas_layer = NULL;
  }
}

static void init(void) {
  load_state();
  sync_embedded_fonts();

  WakeupId launch_wakeup_id = -1;
  int32_t launch_cookie = 0;
  const AppLaunchReason app_launch_reason = launch_reason();
  const bool reminder_launch = app_launch_reason == APP_LAUNCH_WAKEUP &&
    wakeup_get_launch_event(&launch_wakeup_id, &launch_cookie) &&
    (launch_cookie == REMINDER_WAKEUP_COOKIE ||
     launch_cookie == REMINDER_FOLLOW_UP_WAKEUP_COOKIE);

  s_window = window_create();
  window_set_background_color(s_window, GColorBlack);
  window_set_window_handlers(s_window, (WindowHandlers) {
    .load = window_load,
    .unload = window_unload,
  });
  window_stack_push(s_window, true);

  tick_timer_service_subscribe(MINUTE_UNIT, tick_handler);
  wakeup_service_subscribe(wakeup_handler);
  app_message_register_inbox_received(inbox_received_handler);
  app_message_register_inbox_dropped(inbox_dropped_handler);
  app_message_register_outbox_sent(outbox_sent_handler);
  app_message_register_outbox_failed(outbox_failed_handler);
  app_message_open(256, 128);

  if (reminder_launch) {
    handle_reminder_event(
      true, launch_cookie == REMINDER_FOLLOW_UP_WAKEUP_COOKIE);
  } else {
    schedule_next_reminder();
    if (reminder_pending_is_valid_at(time(NULL))) {
      s_reminder_prompt_active = true;
      update_reminder_glance();
      mark_dirty();
    }
  }

  if (app_launch_reason == APP_LAUNCH_QUICK_LAUNCH) {
    const AppQuickLaunchAction quick_launch_action =
      launch_get_quick_launch_action();
    if (quick_launch_action != APP_QUICK_LAUNCH_ACTION_TAP) {
      s_quick_launch_guard_mask =
        quick_launch_action == APP_QUICK_LAUNCH_ACTION_COMBO
          ? quick_launch_button_mask(BUTTON_ID_BACK) |
            quick_launch_button_mask(BUTTON_ID_UP) |
            quick_launch_button_mask(BUTTON_ID_SELECT) |
            quick_launch_button_mask(BUTTON_ID_DOWN)
          : quick_launch_button_mask(launch_button());
      s_quick_launch_timer = app_timer_register(
        QUICK_LAUNCH_CAPTURE_MS, quick_launch_timer_handler, NULL);
    }
  }
}

static void deinit(void) {
  cancel_animation_timer();
  cancel_right_button_timers();
  if (s_reminder_exit_timer) {
    app_timer_cancel(s_reminder_exit_timer);
    s_reminder_exit_timer = NULL;
  }
  stop_quick_launch_input_guard();
  cancel_sync_retry_timer();
  cancel_sync_restore_timer();
  tick_timer_service_unsubscribe();
  app_message_deregister_callbacks();

  if (s_stats_window) {
    window_destroy(s_stats_window);
    s_stats_window = NULL;
  }
  if (s_window) {
    window_destroy(s_window);
    s_window = NULL;
  }
  unload_embedded_fonts();
}

int main(void) {
  init();
  app_event_loop();
  deinit();
}
