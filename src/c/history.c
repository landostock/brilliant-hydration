// SPDX-License-Identifier: MPL-2.0

#include <pebble.h>
#include <string.h>

#include "history.h"

#define PERSIST_KEY_HISTORY_BASE 100
#define HISTORY_MIN_DATE_KEY 20000101
#define HISTORY_MAX_DATE_KEY 29991231
#define HISTORY_MAX_TOTAL_ML 99999
#define HISTORY_MIN_TARGET_ML 250
#define HISTORY_MAX_TARGET_ML 10000

typedef struct {
  int32_t date_key;
  int32_t total_ml;
  int32_t target_ml;
} LegacyHydrationHistoryDay;

static HydrationHistoryDay s_history[HYDRATION_HISTORY_CAPACITY];

static bool day_is_valid(const HydrationHistoryDay *day) {
  return day->date_key >= HISTORY_MIN_DATE_KEY &&
         day->date_key <= HISTORY_MAX_DATE_KEY &&
         day->total_ml >= 0 && day->total_ml <= HISTORY_MAX_TOTAL_ML &&
         day->target_ml >= HISTORY_MIN_TARGET_ML &&
         day->target_ml <= HISTORY_MAX_TARGET_ML &&
         day->revision > 0 &&
         day->updated_at >= 0;
}

static bool legacy_day_is_valid(const LegacyHydrationHistoryDay *day) {
  return day->date_key >= HISTORY_MIN_DATE_KEY &&
         day->date_key <= HISTORY_MAX_DATE_KEY &&
         day->total_ml >= 0 && day->total_ml <= HISTORY_MAX_TOTAL_ML &&
         day->target_ml >= HISTORY_MIN_TARGET_ML &&
         day->target_ml <= HISTORY_MAX_TARGET_ML;
}

void hydration_history_load(void) {
  memset(s_history, 0, sizeof(s_history));

  for (int index = 0; index < HYDRATION_HISTORY_CAPACITY; index++) {
    const uint32_t key = PERSIST_KEY_HISTORY_BASE + index;
    const int stored_size = persist_get_size(key);
    HydrationHistoryDay day;
    if (stored_size == (int)sizeof(day) &&
        persist_read_data(key, &day, sizeof(day)) == (int)sizeof(day) &&
        day_is_valid(&day)) {
      s_history[index] = day;
    } else if (stored_size == (int)sizeof(LegacyHydrationHistoryDay)) {
      LegacyHydrationHistoryDay legacy_day;
      if (persist_read_data(key, &legacy_day, sizeof(legacy_day)) !=
            (int)sizeof(legacy_day) ||
          !legacy_day_is_valid(&legacy_day)) {
        continue;
      }

      day = (HydrationHistoryDay) {
        .date_key = legacy_day.date_key,
        .total_ml = legacy_day.total_ml,
        .target_ml = legacy_day.target_ml,
        .revision = 1,
        .updated_at = 0,
      };
      s_history[index] = day;
      persist_write_data(key, &day, sizeof(day));
    }
  }
}

void hydration_history_store(int date_key, int total_ml, int target_ml,
                             int revision, int updated_at) {
  HydrationHistoryDay day = {
    .date_key = date_key,
    .total_ml = total_ml,
    .target_ml = target_ml,
    .revision = revision,
    .updated_at = updated_at,
  };
  if (!day_is_valid(&day)) {
    return;
  }

  int slot = -1;
  int oldest_slot = 0;
  for (int index = 0; index < HYDRATION_HISTORY_CAPACITY; index++) {
    if (s_history[index].date_key == date_key) {
      slot = index;
      break;
    }
    if (s_history[index].date_key == 0 && slot < 0) {
      slot = index;
    }
    if (s_history[index].date_key < s_history[oldest_slot].date_key) {
      oldest_slot = index;
    }
  }

  if (slot < 0) {
    slot = oldest_slot;
  }
  s_history[slot] = day;
  persist_write_data(PERSIST_KEY_HISTORY_BASE + slot, &day, sizeof(day));
}

bool hydration_history_get(int date_key, HydrationHistoryDay *day) {
  for (int index = 0; index < HYDRATION_HISTORY_CAPACITY; index++) {
    if (s_history[index].date_key != date_key) {
      continue;
    }
    if (day) {
      *day = s_history[index];
    }
    return true;
  }
  return false;
}

bool hydration_history_has_entries(void) {
  for (int index = 0; index < HYDRATION_HISTORY_CAPACITY; index++) {
    if (s_history[index].date_key != 0) {
      return true;
    }
  }
  return false;
}

int hydration_history_copy(HydrationHistoryDay *days, int capacity) {
  if (!days || capacity <= 0) {
    return 0;
  }

  int count = 0;
  for (int index = 0;
       index < HYDRATION_HISTORY_CAPACITY && count < capacity;
       index++) {
    if (!day_is_valid(&s_history[index])) {
      continue;
    }
    days[count++] = s_history[index];
  }

  for (int index = 1; index < count; index++) {
    HydrationHistoryDay current = days[index];
    int position = index - 1;
    while (position >= 0 && days[position].date_key > current.date_key) {
      days[position + 1] = days[position];
      position--;
    }
    days[position + 1] = current;
  }

  return count;
}

int hydration_date_key_for_offset(int day_offset) {
  const time_t now = time(NULL);
  struct tm *local = localtime(&now);
  if (!local) {
    return 0;
  }

  struct tm shifted = *local;
  shifted.tm_mday += day_offset;
  shifted.tm_hour = 12;
  shifted.tm_min = 0;
  shifted.tm_sec = 0;
  shifted.tm_isdst = -1;
  const time_t shifted_time = mktime(&shifted);
  local = localtime(&shifted_time);
  if (!local) {
    return 0;
  }

  return (local->tm_year + 1900) * 10000 +
         (local->tm_mon + 1) * 100 +
         local->tm_mday;
}
