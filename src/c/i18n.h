// SPDX-License-Identifier: MPL-2.0

#pragma once

#include <stdbool.h>

typedef enum {
  APP_LANGUAGE_AUTOMATIC = 0,
  APP_LANGUAGE_ENGLISH = 1,
  APP_LANGUAGE_GERMAN = 2,
  APP_LANGUAGE_SPANISH = 3,
  APP_LANGUAGE_FRENCH = 4,
  APP_LANGUAGE_ITALIAN = 5,
  APP_LANGUAGE_PORTUGUESE = 6,
  APP_LANGUAGE_CHINESE_SIMPLIFIED = 7,
  APP_LANGUAGE_CHINESE_TRADITIONAL = 8,
  APP_LANGUAGE_UKRAINIAN = 9,
  APP_LANGUAGE_RUSSIAN = 10,
  APP_LANGUAGE_ESPERANTO = 11,
  APP_LANGUAGE_COUNT,
} AppLanguage;

typedef struct {
  const char *water_break;
  const char *daily_goal_met;
  const char *goal_complete;
  const char *percent_over_format;
  const char *percent_to_go_format;
  const char *ready_for_format;
  const char *due_minutes_format;
  const char *already_zero;
  const char *today_cleared;
  const char *glass_singular;
  const char *glass_few;
  const char *glass_many;
  const char *glass_fraction;
  const char *stats_week;
  const char *stats_month;
  const char *stats_average_format;
  const char *stats_goals_format;
  const char *stats_intake;
  const char *stats_goal;
  const char *stats_button;
  const char *button_up;
  const char *button_select;
  const char *button_down;
  const char *new_controls;
  const char *use_new_controls;
  const char *keep_classic_controls;
  const char *controls_saved;
  const char *undo_done;
  const char *nothing_to_undo;
  char decimal_separator;
} AppStrings;

bool app_i18n_is_supported_preference(int language);
void app_i18n_set_preference(int language);
AppLanguage app_i18n_resolved_language(void);
const AppStrings *app_i18n_strings(void);
const char *app_i18n_glass_unit(int tenths);
