// SPDX-License-Identifier: MPL-2.0

#include <pebble.h>
#include <string.h>

#include "i18n.h"

static AppLanguage s_language_preference = APP_LANGUAGE_AUTOMATIC;

static const AppStrings s_translations[APP_LANGUAGE_COUNT] = {
  [APP_LANGUAGE_ENGLISH] = {
    .water_break = "WATER BREAK",
    .daily_goal_met = "Daily goal met",
    .goal_complete = "Goal complete",
    .percent_over_format = "%d%% over goal",
    .percent_to_go_format = "%d%% to go",
    .ready_for_format = "Ready for %d mL?",
    .due_minutes_format = "DUE FOR %d MIN",
    .already_zero = "Already at 0",
    .today_cleared = "Today cleared",
    .glass_singular = "glass",
    .glass_few = "glasses",
    .glass_many = "glasses",
    .glass_fraction = "glasses",
    .stats_week = "7 DAYS",
    .stats_month = "30 DAYS",
    .stats_average_format = "AVG %s",
    .stats_goals_format = "HIT %d/%d",
    .stats_intake = "INTAKE",
    .stats_goal = "GOAL",
    .stats_button = "STATS",
    .button_up = "UP",
    .button_select = "SELECT",
    .button_down = "DOWN",
    .new_controls = "NEW CONTROLS",
    .use_new_controls = "UP: NEW",
    .keep_classic_controls = "DOWN: CLASSIC",
    .controls_saved = "Controls saved",
    .undo_done = "Undone",
    .nothing_to_undo = "Nothing to undo",
    .decimal_separator = '.',
  },
  [APP_LANGUAGE_GERMAN] = {
    .water_break = "TRINKPAUSE",
    .daily_goal_met = "Tagesziel erreicht",
    .goal_complete = "Ziel geschafft",
    .percent_over_format = "%d%% über Ziel",
    .percent_to_go_format = "%d%% übrig",
    .ready_for_format = "Bereit für %d mL?",
    .due_minutes_format = "SEIT %d MIN",
    .already_zero = "Bereits bei 0",
    .today_cleared = "Heute zurückgesetzt",
    .glass_singular = "Glas",
    .glass_few = "Gläser",
    .glass_many = "Gläser",
    .glass_fraction = "Gläser",
    .stats_week = "7 TAGE",
    .stats_month = "30 TAGE",
    .stats_average_format = "Ø %s",
    .stats_goals_format = "OK %d/%d",
    .stats_intake = "MENGE",
    .stats_goal = "ZIEL",
    .stats_button = "STATISTIK",
    .button_up = "OBEN",
    .button_select = "MITTE",
    .button_down = "UNTEN",
    .new_controls = "NEUE TASTEN",
    .use_new_controls = "OBEN: NEU",
    .keep_classic_controls = "UNTEN: KLASSISCH",
    .controls_saved = "Tasten gespeichert",
    .undo_done = "Rückgängig",
    .nothing_to_undo = "Nichts rückgängig",
    .decimal_separator = ',',
  },
  [APP_LANGUAGE_SPANISH] = {
    .water_break = "HORA DE BEBER",
    .daily_goal_met = "Objetivo cumplido",
    .goal_complete = "Objetivo listo",
    .percent_over_format = "%d%% sobre la meta",
    .percent_to_go_format = "Falta %d%%",
    .ready_for_format = "¿Bebemos %d mL?",
    .due_minutes_format = "HACE %d MIN",
    .already_zero = "Ya está en 0",
    .today_cleared = "Hoy a cero",
    .glass_singular = "vaso",
    .glass_few = "vasos",
    .glass_many = "vasos",
    .glass_fraction = "vasos",
    .stats_week = "7 DÍAS",
    .stats_month = "30 DÍAS",
    .stats_average_format = "MED %s",
    .stats_goals_format = "OK %d/%d",
    .stats_intake = "BEBIDO",
    .stats_goal = "META",
    .stats_button = "ESTAD.",
    .button_up = "ARRIBA",
    .button_select = "CENTRO",
    .button_down = "ABAJO",
    .new_controls = "NUEVOS BOTONES",
    .use_new_controls = "ARRIBA: NUEVO",
    .keep_classic_controls = "ABAJO: CLÁSICO",
    .controls_saved = "Botones guardados",
    .undo_done = "Deshecho",
    .nothing_to_undo = "Nada que deshacer",
    .decimal_separator = ',',
  },
  [APP_LANGUAGE_FRENCH] = {
    .water_break = "PAUSE HYDRATATION",
    .daily_goal_met = "Objectif du jour atteint",
    .goal_complete = "Objectif atteint",
    .percent_over_format = "%d%% au-dessus",
    .percent_to_go_format = "Encore %d%%",
    .ready_for_format = "On boit %d mL ?",
    .due_minutes_format = "DEPUIS %d MIN",
    .already_zero = "Déjà à 0",
    .today_cleared = "Journée à zéro",
    .glass_singular = "verre",
    .glass_few = "verres",
    .glass_many = "verres",
    .glass_fraction = "verres",
    .stats_week = "7 JOURS",
    .stats_month = "30 JOURS",
    .stats_average_format = "MOY %s",
    .stats_goals_format = "OK %d/%d",
    .stats_intake = "BU",
    .stats_goal = "CIBLE",
    .stats_button = "STATS",
    .button_up = "HAUT",
    .button_select = "CENTRE",
    .button_down = "BAS",
    .new_controls = "NOUVEAUX BOUTONS",
    .use_new_controls = "HAUT: NOUVEAU",
    .keep_classic_controls = "BAS: CLASSIQUE",
    .controls_saved = "Boutons enregistrés",
    .undo_done = "Annulé",
    .nothing_to_undo = "Rien à annuler",
    .decimal_separator = ',',
  },
  [APP_LANGUAGE_ITALIAN] = {
    .water_break = "PAUSA IDRATAZIONE",
    .daily_goal_met = "Obiettivo raggiunto",
    .goal_complete = "Obiettivo completato",
    .percent_over_format = "%d%% in più",
    .percent_to_go_format = "Manca il %d%%",
    .ready_for_format = "Beviamo %d mL?",
    .due_minutes_format = "DA %d MIN",
    .already_zero = "Già a 0",
    .today_cleared = "Oggi azzerato",
    .glass_singular = "bicchiere",
    .glass_few = "bicchieri",
    .glass_many = "bicchieri",
    .glass_fraction = "bicchieri",
    .stats_week = "7 GIORNI",
    .stats_month = "30 GIORNI",
    .stats_average_format = "MED %s",
    .stats_goals_format = "OK %d/%d",
    .stats_intake = "BEVUTO",
    .stats_goal = "META",
    .stats_button = "STAT.",
    .button_up = "SU",
    .button_select = "CENTRO",
    .button_down = "GIÙ",
    .new_controls = "NUOVI PULSANTI",
    .use_new_controls = "SU: NUOVO",
    .keep_classic_controls = "GIÙ: CLASSICO",
    .controls_saved = "Pulsanti salvati",
    .undo_done = "Annullato",
    .nothing_to_undo = "Nulla da annullare",
    .decimal_separator = ',',
  },
  [APP_LANGUAGE_PORTUGUESE] = {
    .water_break = "HORA DE BEBER",
    .daily_goal_met = "Objetivo diário atingido",
    .goal_complete = "Objetivo concluído",
    .percent_over_format = "%d%% acima da meta",
    .percent_to_go_format = "Faltam %d%%",
    .ready_for_format = "Vamos beber %d mL?",
    .due_minutes_format = "HÁ %d MIN",
    .already_zero = "Já está em 0",
    .today_cleared = "Hoje a zero",
    .glass_singular = "copo",
    .glass_few = "copos",
    .glass_many = "copos",
    .glass_fraction = "copos",
    .stats_week = "7 DIAS",
    .stats_month = "30 DIAS",
    .stats_average_format = "MÉD %s",
    .stats_goals_format = "OK %d/%d",
    .stats_intake = "BEBIDO",
    .stats_goal = "META",
    .stats_button = "ESTAT.",
    .button_up = "CIMA",
    .button_select = "CENTRO",
    .button_down = "BAIXO",
    .new_controls = "NOVOS BOTÕES",
    .use_new_controls = "CIMA: NOVO",
    .keep_classic_controls = "BAIXO: CLÁSSICO",
    .controls_saved = "Botões guardados",
    .undo_done = "Anulado",
    .nothing_to_undo = "Nada para anular",
    .decimal_separator = ',',
  },
  [APP_LANGUAGE_CHINESE_SIMPLIFIED] = {
    .water_break = "喝水时间",
    .daily_goal_met = "今日目标达成",
    .goal_complete = "目标已完成",
    .percent_over_format = "超出目标 %d%%",
    .percent_to_go_format = "还差 %d%%",
    .ready_for_format = "喝 %d mL 吗？",
    .due_minutes_format = "已提醒 %d 分钟",
    .already_zero = "已经是 0",
    .today_cleared = "今天重新开始",
    .glass_singular = "杯",
    .glass_few = "杯",
    .glass_many = "杯",
    .glass_fraction = "杯",
    .stats_week = "近 7 天",
    .stats_month = "近 30 天",
    .stats_average_format = "日均 %s",
    .stats_goals_format = "达标 %d/%d",
    .stats_intake = "饮水",
    .stats_goal = "目标",
    .stats_button = "统计",
    .button_up = "上键",
    .button_select = "中键",
    .button_down = "下键",
    .new_controls = "新按键",
    .use_new_controls = "上键: 新版",
    .keep_classic_controls = "下键: 经典",
    .controls_saved = "按键已保存",
    .undo_done = "已撤销",
    .nothing_to_undo = "无可撤销",
    .decimal_separator = '.',
  },
  [APP_LANGUAGE_CHINESE_TRADITIONAL] = {
    .water_break = "喝水時間",
    .daily_goal_met = "今日目標達成",
    .goal_complete = "目標已完成",
    .percent_over_format = "超出目標 %d%%",
    .percent_to_go_format = "還差 %d%%",
    .ready_for_format = "喝 %d mL 嗎？",
    .due_minutes_format = "已提醒 %d 分鐘",
    .already_zero = "已經是 0",
    .today_cleared = "今天重新開始",
    .glass_singular = "杯",
    .glass_few = "杯",
    .glass_many = "杯",
    .glass_fraction = "杯",
    .stats_week = "近 7 天",
    .stats_month = "近 30 天",
    .stats_average_format = "日均 %s",
    .stats_goals_format = "達標 %d/%d",
    .stats_intake = "飲水",
    .stats_goal = "目標",
    .stats_button = "統計",
    .button_up = "上鍵",
    .button_select = "中鍵",
    .button_down = "下鍵",
    .new_controls = "新按鍵",
    .use_new_controls = "上鍵: 新版",
    .keep_classic_controls = "下鍵: 經典",
    .controls_saved = "按鍵已儲存",
    .undo_done = "已復原",
    .nothing_to_undo = "沒有可復原",
    .decimal_separator = '.',
  },
  [APP_LANGUAGE_UKRAINIAN] = {
    .water_break = "ЧАС ПИТИ ВОДУ",
    .daily_goal_met = "Денну ціль взято",
    .goal_complete = "Ціль досягнуто",
    .percent_over_format = "%d%% понад ціль",
    .percent_to_go_format = "Залишилося %d%%",
    .ready_for_format = "Вип'ємо %d mL?",
    .due_minutes_format = "ВЖЕ %d ХВ",
    .already_zero = "Вже 0",
    .today_cleared = "Сьогодні з нуля",
    .glass_singular = "склянка",
    .glass_few = "склянки",
    .glass_many = "склянок",
    .glass_fraction = "склянки",
    .stats_week = "7 ДНІВ",
    .stats_month = "30 ДНІВ",
    .stats_average_format = "СЕР %s",
    .stats_goals_format = "ЦІЛ. %d/%d",
    .stats_intake = "ВИПИТО",
    .stats_goal = "ЦІЛЬ",
    .stats_button = "СТАТ.",
    .button_up = "ВГОРУ",
    .button_select = "ЦЕНТР",
    .button_down = "ВНИЗ",
    .new_controls = "НОВІ КНОПКИ",
    .use_new_controls = "ВГОРУ: НОВЕ",
    .keep_classic_controls = "ВНИЗ: КЛАСИКА",
    .controls_saved = "Кнопки збережено",
    .undo_done = "Скасовано",
    .nothing_to_undo = "Нічого скасувати",
    .decimal_separator = ',',
  },
  [APP_LANGUAGE_RUSSIAN] = {
    .water_break = "ПОРА ПИТЬ ВОДУ",
    .daily_goal_met = "Дневная цель взята",
    .goal_complete = "Цель достигнута",
    .percent_over_format = "%d%% сверх цели",
    .percent_to_go_format = "Осталось %d%%",
    .ready_for_format = "Выпьем %d mL?",
    .due_minutes_format = "УЖЕ %d МИН",
    .already_zero = "Уже 0",
    .today_cleared = "Сегодня с нуля",
    .glass_singular = "стакан",
    .glass_few = "стакана",
    .glass_many = "стаканов",
    .glass_fraction = "стакана",
    .stats_week = "7 ДНЕЙ",
    .stats_month = "30 ДНЕЙ",
    .stats_average_format = "СР %s",
    .stats_goals_format = "ЦЕЛ. %d/%d",
    .stats_intake = "ВЫПИТО",
    .stats_goal = "ЦЕЛЬ",
    .stats_button = "СТАТ.",
    .button_up = "ВВЕРХ",
    .button_select = "ЦЕНТР",
    .button_down = "ВНИЗ",
    .new_controls = "НОВЫЕ КНОПКИ",
    .use_new_controls = "ВВЕРХ: НОВОЕ",
    .keep_classic_controls = "ВНИЗ: КЛАССИКА",
    .controls_saved = "Кнопки сохранены",
    .undo_done = "Отменено",
    .nothing_to_undo = "Нечего отменять",
    .decimal_separator = ',',
  },
  [APP_LANGUAGE_ESPERANTO] = {
    .water_break = "TEMPO TRINKI",
    .daily_goal_met = "Taga celo atingita",
    .goal_complete = "Celo atingita",
    .percent_over_format = "%d%% super la celo",
    .percent_to_go_format = "Restas %d%%",
    .ready_for_format = "Ĉu trinki %d mL?",
    .due_minutes_format = "DE %d MIN",
    .already_zero = "Jam ĉe 0",
    .today_cleared = "Hodiaŭ dekomence",
    .glass_singular = "glaso",
    .glass_few = "glasoj",
    .glass_many = "glasoj",
    .glass_fraction = "glasoj",
    .stats_week = "7 TAGOJ",
    .stats_month = "30 TAGOJ",
    .stats_average_format = "MEZ %s",
    .stats_goals_format = "CEL. %d/%d",
    .stats_intake = "TRINKIS",
    .stats_goal = "CELO",
    .stats_button = "STAT.",
    .button_up = "SUPRE",
    .button_select = "MEZE",
    .button_down = "SUBE",
    .new_controls = "NOVAJ BUTONOJ",
    .use_new_controls = "SUPRE: NOVA",
    .keep_classic_controls = "SUBE: KLASIKA",
    .controls_saved = "Butonoj konservitaj",
    .undo_done = "Malfarite",
    .nothing_to_undo = "Nenio malfarebla",
    .decimal_separator = ',',
  },
};

static bool starts_with(const char *value, const char *prefix) {
  return value && strncmp(value, prefix, strlen(prefix)) == 0;
}

static AppLanguage language_for_system_locale(const char *locale) {
  if (!locale) {
    return APP_LANGUAGE_ENGLISH;
  }

  if (strcmp(locale, "en_TW") == 0 || starts_with(locale, "zh_TW") ||
      starts_with(locale, "zh_HK") || starts_with(locale, "zh-Hant")) {
    return APP_LANGUAGE_CHINESE_TRADITIONAL;
  }

  if (strcmp(locale, "en_CN") == 0 || starts_with(locale, "zh")) {
    return APP_LANGUAGE_CHINESE_SIMPLIFIED;
  }

  if (starts_with(locale, "de")) {
    return APP_LANGUAGE_GERMAN;
  }
  if (starts_with(locale, "es")) {
    return APP_LANGUAGE_SPANISH;
  }
  if (starts_with(locale, "fr")) {
    return APP_LANGUAGE_FRENCH;
  }
  if (starts_with(locale, "it")) {
    return APP_LANGUAGE_ITALIAN;
  }
  if (starts_with(locale, "pt")) {
    return APP_LANGUAGE_PORTUGUESE;
  }
  if (starts_with(locale, "uk")) {
    return APP_LANGUAGE_UKRAINIAN;
  }
  if (starts_with(locale, "ru")) {
    return APP_LANGUAGE_RUSSIAN;
  }
  if (starts_with(locale, "eo")) {
    return APP_LANGUAGE_ESPERANTO;
  }

  return APP_LANGUAGE_ENGLISH;
}

bool app_i18n_is_supported_preference(int language) {
  return language >= APP_LANGUAGE_AUTOMATIC && language < APP_LANGUAGE_COUNT;
}

void app_i18n_set_preference(int language) {
  if (!app_i18n_is_supported_preference(language)) {
    language = APP_LANGUAGE_AUTOMATIC;
  }
  s_language_preference = (AppLanguage)language;
}

AppLanguage app_i18n_resolved_language(void) {
  if (s_language_preference != APP_LANGUAGE_AUTOMATIC) {
    return s_language_preference;
  }
  return language_for_system_locale(i18n_get_system_locale());
}

const AppStrings *app_i18n_strings(void) {
  return &s_translations[app_i18n_resolved_language()];
}

const char *app_i18n_glass_unit(int tenths) {
  const AppStrings *strings = app_i18n_strings();
  if (tenths % 10 != 0) {
    return strings->glass_fraction;
  }

  const int whole = tenths / 10;
  const AppLanguage language = app_i18n_resolved_language();
  if (language == APP_LANGUAGE_UKRAINIAN || language == APP_LANGUAGE_RUSSIAN) {
    const int last_two = whole % 100;
    const int last = whole % 10;
    if (last_two >= 11 && last_two <= 14) {
      return strings->glass_many;
    }
    if (last == 1) {
      return strings->glass_singular;
    }
    if (last >= 2 && last <= 4) {
      return strings->glass_few;
    }
    return strings->glass_many;
  }

  return whole == 1 ? strings->glass_singular : strings->glass_many;
}
