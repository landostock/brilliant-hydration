// SPDX-License-Identifier: MPL-2.0

#pragma once

#include <stdbool.h>
#include <stdint.h>

#define HYDRATION_HISTORY_CAPACITY 31

typedef struct {
  int32_t date_key;
  int32_t total_ml;
  int32_t target_ml;
  int32_t revision;
  int32_t updated_at;
} HydrationHistoryDay;

void hydration_history_load(void);
void hydration_history_store(int date_key, int total_ml, int target_ml,
                             int revision, int updated_at);
bool hydration_history_get(int date_key, HydrationHistoryDay *day);
bool hydration_history_has_entries(void);
int hydration_history_copy(HydrationHistoryDay *days, int capacity);
int hydration_date_key_for_offset(int day_offset);
