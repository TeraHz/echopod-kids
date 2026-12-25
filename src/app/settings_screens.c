#include "settings_screens.h"

#include <stddef.h>
#include <stdint.h>

#include "core/i18n.h"
#include "core/resident.h"
#include "core/string_builder.h"
#include "default_theme.h"
#include "hal/audio.h"
#include "hal/clock.h"
#include "hal/storage.h"
#include "hal/system.h"
#include "library/library.h"
#include "theme_store.h"

enum {
    BRIGHTNESS_LEVEL_COUNT = SETTINGS_BRIGHTNESS_MAX - SETTINGS_BRIGHTNESS_MIN + 1,
    START_CHOICE_COUNT = 7,
    MILLISECONDS_PER_MINUTE = 60000
};

ECHO_RESIDENT static const StringId SHUFFLE_OPTIONS[SHUFFLE_MODE_COUNT] = {
    STR_OFF, STR_SETTINGS_SONGS, STR_MENU_ALBUMS};
ECHO_RESIDENT static const StringId REPEAT_OPTIONS[REPEAT_MODE_COUNT] = {STR_OFF, STR_SETTINGS_ONE,
                                                                         STR_SETTINGS_ALL};
ECHO_RESIDENT static const StringId SLEEP_OPTIONS[SLEEP_TIMER_OPTION_COUNT] = {
    STR_OFF,
    STR_SETTINGS_MINUTES_15,
    STR_SETTINGS_MINUTES_30,
    STR_SETTINGS_MINUTES_45,
    STR_SETTINGS_MINUTES_60,
    STR_SETTINGS_MINUTES_90,
    STR_SETTINGS_MINUTES_120};
ECHO_RESIDENT static const StringId SLEEP_MESSAGES[SLEEP_TIMER_OPTION_COUNT] = {
    STR_SETTINGS_SLEEP_OFF,   STR_SETTINGS_SLEEP_IN_15, STR_SETTINGS_SLEEP_IN_30,
    STR_SETTINGS_SLEEP_IN_45, STR_SETTINGS_SLEEP_IN_60, STR_SETTINGS_SLEEP_IN_90,
    STR_SETTINGS_SLEEP_IN_120};
ECHO_RESIDENT static const StringId AUTO_OFF_OPTIONS[AUTO_OFF_OPTION_COUNT] = {
    STR_OFF, STR_SETTINGS_MINUTES_1, STR_SETTINGS_MINUTES_5, STR_SETTINGS_MINUTES_10};
ECHO_RESIDENT static const StringId TIMEOUT_OPTIONS[SCREEN_TIMEOUT_OPTION_COUNT] = {
    STR_SETTINGS_SECONDS_10, STR_SETTINGS_SECONDS_20, STR_SETTINGS_SECONDS_30,
    STR_SETTINGS_MINUTES_1,  STR_SETTINGS_MINUTES_2,  STR_SETTINGS_MINUTES_5,
    STR_SETTINGS_NEVER};
ECHO_RESIDENT static const char *const BRIGHTNESS_OPTIONS[BRIGHTNESS_LEVEL_COUNT] = {
    "1", "2", "3", "4", "5", "6", "7", "8", "9", "10"};
ECHO_RESIDENT static const char *const VOLUME_LIMIT_OPTIONS[VOLUME_LIMIT_COUNT] = {
    "15", "20", "25", "30", "35", "40", "45", "50"};
ECHO_RESIDENT static const StringId ORIENTATION_OPTIONS[ORIENTATION_COUNT] = {
    STR_SETTINGS_LANDSCAPE, STR_SETTINGS_PORTRAIT, STR_SETTINGS_PORTRAIT_FLIPPED};
ECHO_RESIDENT static const StringId GAIN_OPTIONS[GAIN_LEVEL_COUNT] = {STR_SETTINGS_LOW,
                                                                      STR_SETTINGS_HIGH};
ECHO_RESIDENT static const uint8_t START_VALUES[START_CHOICE_COUNT] = {
    START_MAIN_MENU, START_NOW_PLAYING, START_COVER_FLOW, START_FAVORITES,
    START_PLAYLISTS, START_ARTISTS,     START_FOLDERS};
ECHO_RESIDENT static const StringId START_OPTIONS[START_CHOICE_COUNT] = {
    STR_SETTINGS_MAIN_MENU, STR_MENU_NOW_PLAYING, STR_MENU_COVER_FLOW, STR_MENU_FAVORITES,
    STR_MENU_PLAYLISTS,     STR_MENU_ARTISTS,     STR_MENU_FOLDERS};
ECHO_RESIDENT static const StringId LANGUAGE_OPTIONS[LANGUAGE_COUNT] = {
    STR_LANGUAGE_EN, STR_LANGUAGE_ZH, STR_LANGUAGE_JA, STR_LANGUAGE_KO, STR_LANGUAGE_DE,
    STR_LANGUAGE_FR, STR_LANGUAGE_ES, STR_LANGUAGE_IT, STR_LANGUAGE_PT, STR_LANGUAGE_NL,
    STR_LANGUAGE_SV, STR_LANGUAGE_DA, STR_LANGUAGE_NO, STR_LANGUAGE_FI, STR_LANGUAGE_RU,
    STR_LANGUAGE_UK, STR_LANGUAGE_PL, STR_LANGUAGE_ID, STR_LANGUAGE_VI};
ECHO_RESIDENT static const StringId SHOWN_OPTIONS[2] = {STR_ON, STR_OFF};
ECHO_RESIDENT static const StringId VOLUME_KEYS_OPTIONS[VOLUME_KEYS_COUNT] = {
    STR_OFF, STR_ON, STR_SETTINGS_VOLUME_ONLY, STR_SETTINGS_LISTS_ONLY};
ECHO_RESIDENT static const StringId ROCKER_OPTIONS[ROCKER_MODE_COUNT] = {
    STR_SETTINGS_ROCKER_VOLUME_SKIP, STR_SETTINGS_ROCKER_SKIP_VOLUME,
    STR_SETTINGS_ROCKER_VOLUME_SEEK};
ECHO_RESIDENT static const StringId ACCENT_OPTIONS[ACCENT_COUNT] = {
    STR_SETTINGS_COLOR_BLUE,  STR_SETTINGS_COLOR_RED,     STR_SETTINGS_COLOR_ORANGE,
    STR_SETTINGS_COLOR_GREEN, STR_SETTINGS_COLOR_TEAL,    STR_SETTINGS_COLOR_PURPLE,
    STR_SETTINGS_COLOR_PINK,  STR_SETTINGS_COLOR_GRAPHITE};
ECHO_RESIDENT static const StringId THEME_OPTIONS[THEME_COUNT] = {
    STR_SETTINGS_DARK,     STR_SETTINGS_LIGHT,     STR_SETTINGS_FJORD,
    STR_SETTINGS_DUSK,     STR_SETTINGS_NEON,      STR_SETTINGS_PHOSPHOR,
    STR_SETTINGS_PAPER,    STR_SETTINGS_OLIVE,     STR_SETTINGS_HIGH_CONTRAST,
    STR_SETTINGS_CASSETTE, STR_SETTINGS_VU_METERS, STR_SETTINGS_TURNTABLE,
    STR_SETTINGS_LCD_DECK};
ECHO_RESIDENT static const StringId POWER_ON_OPTIONS[2] = {STR_SETTINGS_PRESS, STR_SETTINGS_HOLD};
ECHO_RESIDENT static const StringId USB_MODE_OPTIONS[USB_MODE_COUNT] = {
    STR_SETTINGS_STORAGE, STR_SETTINGS_DAC, STR_SETTINGS_MTP};
ECHO_RESIDENT static const StringId USB_MODE_MESSAGES[USB_MODE_COUNT] = {
    STR_SETTINGS_USB_DRIVES, STR_SETTINGS_USB_SOUND, STR_SETTINGS_USB_MTP};

static const Settings *settings_of(const void *context)
{
    const SettingsContext *settings = context;
    return &settings->store->settings;
}

static Settings *editable_settings(void *context)
{
    SettingsContext *settings = context;
    return &settings->store->settings;
}

static void save(SettingsContext *context)
{
    if (context->player != NULL) {
        settings_store_capture(context->store, player_status(context->player));
    }
    if (!settings_store_save(context->store) && context->toast != NULL) {
        StringId text =
            hal_storage_card_ready() ? STR_SETTINGS_SAVE_FAILED : STR_SETTINGS_SAVE_NEEDS_CARD;
        toast_show(context->toast, i18n_text(text), hal_clock_milliseconds());
    }
}

static void apply_and_save(SettingsContext *context)
{
    uint8_t limit = settings_volume_limit(&context->store->settings);
    if (context->store->settings.dac_volume > limit) {
        context->store->settings.dac_volume = limit;
    }
    if (context->player != NULL) {
        player_set_max_volume(context->player, limit);
    }
    settings_store_apply_hardware(&context->store->settings);
    save(context);
}

static int current_shuffle(const void *context)
{
    const SettingsContext *settings = context;
    return settings->player != NULL ? (int)player_status(settings->player).shuffle
                                    : (int)settings_of(context)->shuffle;
}

static void choose_shuffle(void *context, int index)
{
    SettingsContext *settings = context;
    if (settings->player != NULL) {
        player_set_shuffle(settings->player, (ShuffleMode)index, hal_clock_microseconds());
    } else {
        editable_settings(context)->shuffle = (ShuffleMode)index;
    }
    save(settings);
}

static int current_repeat(const void *context)
{
    const SettingsContext *settings = context;
    return settings->player != NULL ? (int)player_status(settings->player).repeat
                                    : (int)settings_of(context)->repeat;
}

static void choose_repeat(void *context, int index)
{
    SettingsContext *settings = context;
    if (settings->player != NULL) {
        player_set_repeat(settings->player, (RepeatMode)index);
    } else {
        editable_settings(context)->repeat = (RepeatMode)index;
    }
    save(settings);
}

static int current_sleep(const void *context)
{
    const SettingsContext *settings = context;
    return settings->power != NULL && settings->power->sleep_timer_active ? settings->sleep_option
                                                                          : 0;
}

static void choose_sleep(void *context, int index)
{
    SettingsContext *settings = context;
    uint32_t now_ms = hal_clock_milliseconds();
    uint32_t minutes = settings_sleep_option_minutes(index);
    settings->sleep_option = index;
    if (settings->power != NULL) {
        if (minutes == 0) {
            power_policy_cancel_sleep_timer(settings->power);
        } else {
            power_policy_start_sleep_timer(settings->power, minutes * MILLISECONDS_PER_MINUTE,
                                           now_ms);
        }
    }
    if (settings->toast != NULL) {
        toast_show(settings->toast, i18n_text(SLEEP_MESSAGES[index]), now_ms);
    }
}

static int current_timeout(const void *context)
{
    return settings_of(context)->screen_timeout;
}

static void choose_timeout(void *context, int index)
{
    SettingsContext *settings = context;
    editable_settings(context)->screen_timeout = (uint8_t)index;
    if (settings->power != NULL) {
        power_policy_set_timeout(settings->power, settings_screen_timeout_ms(settings_of(context)));
    }
    save(settings);
}

static int current_auto_off(const void *context)
{
    return settings_of(context)->auto_off;
}

static void choose_auto_off(void *context, int index)
{
    SettingsContext *settings = context;
    editable_settings(context)->auto_off = (uint8_t)index;
    if (settings->power != NULL) {
        power_policy_set_auto_off(settings->power, settings_auto_off_ms(settings_of(context)),
                                  hal_clock_milliseconds());
    }
    save(settings);
}

static int current_brightness(const void *context)
{
    return settings_of(context)->brightness - SETTINGS_BRIGHTNESS_MIN;
}

static void choose_brightness(void *context, int index)
{
    editable_settings(context)->brightness = (uint8_t)(index + SETTINGS_BRIGHTNESS_MIN);
    apply_and_save(context);
}

static int current_orientation(const void *context)
{
    return (int)settings_of(context)->orientation;
}

static void choose_orientation(void *context, int index)
{
    editable_settings(context)->orientation = (Orientation)index;
    save(context);
}

static int current_gain(const void *context)
{
    return (int)settings_of(context)->gain;
}

static void choose_gain(void *context, int index)
{
    editable_settings(context)->gain = (GainLevel)index;
    apply_and_save(context);
}

static int current_start(const void *context)
{
    StartScreen current = settings_of(context)->start_screen;
    for (int index = 0; index < START_CHOICE_COUNT; index++) {
        if ((StartScreen)START_VALUES[index] == current) {
            return index;
        }
    }
    return 0;
}

static void choose_start(void *context, int index)
{
    StartScreen chosen = index >= 0 && index < START_CHOICE_COUNT ? (StartScreen)START_VALUES[index]
                                                                  : START_MAIN_MENU;
    editable_settings(context)->start_screen = chosen;
    save(context);
}

static int current_usb_mode(const void *context)
{
    return (int)settings_of(context)->usb_mode;
}

static void choose_usb_mode(void *context, int index)
{
    SettingsContext *settings = context;
    editable_settings(context)->usb_mode = (UsbMode)index;
    apply_and_save(context);
    if (settings->toast != NULL) {
        toast_show(settings->toast, i18n_text(USB_MODE_MESSAGES[index]), hal_clock_milliseconds());
    }
}

static int current_language(const void *context)
{
    return (int)settings_of(context)->language;
}

static void choose_language(void *context, int index)
{
    SettingsContext *settings = context;
    editable_settings(context)->language = (Language)index;
    save(context);
    if (settings->toast != NULL) {
        toast_show(settings->toast, i18n_text(STR_LANGUAGE_RESTART), hal_clock_milliseconds());
    }
}

static uint8_t *option_of(const SettingsEntry *entry)
{
    return &entry->owner->context.store->settings.options[entry->choice->slot - 1];
}

static int current_slot(const void *context)
{
    return *option_of(context);
}

static void choose_slot(void *context, int index)
{
    SettingsEntry *entry = context;
    SettingsContext *settings = &entry->owner->context;
    int option = entry->choice->slot - 1;
    *option_of(entry) = (uint8_t)index;
    if (option == OPTION_USB_PROMPT || option == OPTION_VOLUME_LIMIT) {
        apply_and_save(settings);
    } else {
        save(settings);
    }
}

#define OPTION_CHOICE(title, options, option)                                                      \
    {title, options, NULL, (int)(sizeof options / sizeof options[0]), NULL, NULL, option + 1}

#define PLAIN_OPTION_CHOICE(title, options, option)                                                \
    {title, NULL, options, (int)(sizeof options / sizeof options[0]), NULL, NULL, option + 1}

enum {
    CHOICE_SHUFFLE,
    CHOICE_REPEAT,
    CHOICE_SLEEP,
    CHOICE_AUTO_OFF,
    CHOICE_TIMEOUT,
    CHOICE_BRIGHTNESS,
    CHOICE_ORIENTATION,
    CHOICE_GAIN,
    CHOICE_START,
    CHOICE_USB_MODE,
    CHOICE_LANGUAGE,
    CHOICE_ACCENT,
    CHOICE_SWAP,
    CHOICE_ROCKER,
    CHOICE_USB_PROMPT,
    CHOICE_THEME,
    CHOICE_POWER_ON,
    CHOICE_MAX_VOLUME,
    CHOICE_LYRICS,
    CHOICE_CLOCK
};

ECHO_RESIDENT static const SettingChoice CHOICES[SETTINGS_CHOICE_COUNT] = {
    {STR_SETTINGS_SHUFFLE, SHUFFLE_OPTIONS, NULL, SHUFFLE_MODE_COUNT, current_shuffle,
     choose_shuffle, 0},
    {STR_SETTINGS_REPEAT, REPEAT_OPTIONS, NULL, REPEAT_MODE_COUNT, current_repeat, choose_repeat,
     0},
    {STR_SETTINGS_SLEEP_TIMER, SLEEP_OPTIONS, NULL, SLEEP_TIMER_OPTION_COUNT, current_sleep,
     choose_sleep, 0},
    {STR_SETTINGS_AUTO_OFF, AUTO_OFF_OPTIONS, NULL, AUTO_OFF_OPTION_COUNT, current_auto_off,
     choose_auto_off, 0},
    {STR_SETTINGS_SCREEN_TIMEOUT, TIMEOUT_OPTIONS, NULL, SCREEN_TIMEOUT_OPTION_COUNT,
     current_timeout, choose_timeout, 0},
    {STR_SETTINGS_BRIGHTNESS, NULL, BRIGHTNESS_OPTIONS, BRIGHTNESS_LEVEL_COUNT, current_brightness,
     choose_brightness, 0},
    {STR_SETTINGS_ORIENTATION, ORIENTATION_OPTIONS, NULL, ORIENTATION_COUNT, current_orientation,
     choose_orientation, 0},
    {STR_SETTINGS_GAIN, GAIN_OPTIONS, NULL, GAIN_LEVEL_COUNT, current_gain, choose_gain, 0},
    {STR_SETTINGS_START_SCREEN, START_OPTIONS, NULL, START_CHOICE_COUNT, current_start,
     choose_start, 0},
    {STR_SETTINGS_USB_MODE, USB_MODE_OPTIONS, NULL, USB_MODE_COUNT, current_usb_mode,
     choose_usb_mode, 0},
    {STR_LANGUAGE_TITLE, LANGUAGE_OPTIONS, NULL, LANGUAGE_COUNT, current_language, choose_language,
     0},
    OPTION_CHOICE(STR_SETTINGS_ACCENT, ACCENT_OPTIONS, OPTION_ACCENT),
    OPTION_CHOICE(STR_SETTINGS_SWAP_VOLUME, VOLUME_KEYS_OPTIONS, OPTION_VOLUME_KEYS),
    OPTION_CHOICE(STR_SETTINGS_ROCKER, ROCKER_OPTIONS, OPTION_ROCKER),
    OPTION_CHOICE(STR_SETTINGS_USB_PROMPT, SHOWN_OPTIONS, OPTION_USB_PROMPT),
    OPTION_CHOICE(STR_SETTINGS_THEME, THEME_OPTIONS, OPTION_THEME),
    OPTION_CHOICE(STR_SETTINGS_POWER_ON, POWER_ON_OPTIONS, OPTION_POWER_ON),
    PLAIN_OPTION_CHOICE(STR_MENU_VOLUME, VOLUME_LIMIT_OPTIONS, OPTION_VOLUME_LIMIT),
    OPTION_CHOICE(STR_SETTINGS_LYRICS, SHOWN_OPTIONS, OPTION_LYRICS),
    OPTION_CHOICE(STR_SETTINGS_CLOCK, SHOWN_OPTIONS, OPTION_CLOCK),
};

static int current_theme(const void *context)
{
    int file = theme_store_current();
    return file != THEME_STORE_NONE ? THEME_COUNT + file : current_slot(context);
}

static void choose_theme(void *context, int index)
{
    if (index < THEME_COUNT) {
        choose_slot(context, index);
        theme_store_choose_builtin(index);
        return;
    }
    (void)theme_store_choose(index - THEME_COUNT);
}

static const char *accent_name(int accent)
{
    const ThemePackage *package = theme_store_package();
    int name = package != NULL ? package->accents[accent].name : THEME_ACCENT_CUSTOM;
    return name < ACCENT_COUNT ? i18n_text(ACCENT_OPTIONS[name]) : theme_store_accent_name(accent);
}

static int current_accent(const void *context)
{
    return default_theme_accent(theme_store_package(), current_slot(context));
}

static void fill_accent_choice(ChoiceConfig *config)
{
    const ThemePackage *package = theme_store_package();
    const char **options = theme_store_options();
    int count = package != NULL && options != NULL ? package->accent_count : 0;
    for (int accent = 0; accent < count; accent++) {
        options[accent] = accent_name(accent);
    }
    config->options = options;
    config->option_ids = NULL;
    config->option_count = count;
    config->current = current_accent;
}

static void fill_theme_choice(ChoiceConfig *config)
{
    const char **options = theme_store_options();
    int files = options != NULL ? theme_store_scan() : 0;
    for (int theme = 0; options != NULL && theme < THEME_COUNT + files; theme++) {
        options[theme] = theme < THEME_COUNT ? i18n_text(THEME_OPTIONS[theme])
                                             : theme_store_name(theme - THEME_COUNT);
    }
    config->options = options;
    if (options != NULL) {
        config->option_ids = NULL;
    }
    config->option_count = THEME_COUNT + files;
    config->current = current_theme;
    config->choose = choose_theme;
}

ECHO_RESIDENT static const char MAX_VOLUME_LABEL[] = "Max volume";
ECHO_RESIDENT static const char ROCKER_LABEL[] = "+/- buttons";

static const char *choice_label(const SettingChoice *choice)
{
    if (choice->slot - 1 == OPTION_VOLUME_LIMIT) {
        return MAX_VOLUME_LABEL;
    }
    if (choice->slot - 1 == OPTION_ROCKER) {
        return ROCKER_LABEL;
    }
    return i18n_text(choice->title);
}

static ScreenAction open_choice(void *context)
{
    SettingsEntry *entry = context;
    SettingsScreens *screens = entry->owner;
    const SettingChoice *choice = entry->choice;
    bool slot = choice->slot != 0;
    ChoiceConfig config = {
        .title = choice_label(choice),
        .options = choice->plain_options,
        .option_ids = choice->options,
        .option_count = choice->option_count,
        .current = slot ? current_slot : choice->current,
        .choose = slot ? choose_slot : choice->choose,
        .context = slot ? (void *)entry : &screens->context,
        .theme = screens->theme,
    };
    if (choice->slot - 1 == OPTION_THEME) {
        fill_theme_choice(&config);
    } else if (choice->slot - 1 == OPTION_ACCENT) {
        fill_accent_choice(&config);
    }
    return screen_action_push(choice_screen_init(&screens->choice, config));
}

static const char *choice_value(const void *context)
{
    const SettingsEntry *entry = context;
    int current = entry->choice->slot != 0 ? current_slot(entry)
                                           : entry->choice->current(&entry->owner->context);
    if (entry->choice->slot - 1 == OPTION_THEME && theme_store_card()) {
        return theme_store_package()->name;
    }
    if (entry->choice->slot - 1 == OPTION_ACCENT) {
        return default_theme_takes_accent(theme_store_package())
                   ? accent_name(current_accent(entry))
                   : "";
    }
    if (current < 0 || current >= entry->choice->option_count) {
        return "";
    }
    if (entry->choice->options != NULL) {
        return i18n_text(entry->choice->options[current]);
    }
    return entry->choice->plain_options[current];
}

static ScreenAction request_rescan(void *context)
{
    SettingsContext *settings = context;
    if (settings->rescan_requested != NULL) {
        *settings->rescan_requested = true;
    }
    return screen_action_none();
}

static char about_texts[4][16];

static const char *about_capacity_text(void)
{
    uint64_t bytes = hal_storage_capacity_bytes();
    if (bytes == 0) {
        return i18n_text(STR_ABOUT_UNKNOWN);
    }
    uint32_t tenths = (uint32_t)((bytes + UINT64_C(50000000)) / UINT64_C(100000000));
    StringBuilder builder = string_builder_make(about_texts[0], sizeof about_texts[0]);
    string_builder_append_unsigned(&builder, tenths / 10u);
    string_builder_append_char(&builder, '.');
    string_builder_append_unsigned(&builder, tenths % 10u);
    string_builder_append(&builder, " GB");
    return about_texts[0];
}

static SettingsScreens *list_screens;

ECHO_RESIDENT static const uint8_t ABOUT_SECTIONS[3] = {LIBRARY_TRACKS, LIBRARY_ALBUMS,
                                                        LIBRARY_ARTISTS};

static const char *about_item_value(const void *context)
{
    uintptr_t index = (uintptr_t)context;
    if (index == 0) {
        return about_capacity_text();
    }
    if (index == 4) {
        return hal_system_version();
    }
    const Player *player = list_screens->context.player;
    const Library *library = player != NULL ? player->library : NULL;
    if (library == NULL) {
        return i18n_text(STR_ABOUT_UNKNOWN);
    }
    StringBuilder builder = string_builder_make(about_texts[index], sizeof about_texts[index]);
    string_builder_append_unsigned(
        &builder, library_count(library, (LibrarySection)ABOUT_SECTIONS[index - 1]));
    return about_texts[index];
}

ECHO_RESIDENT static const StringId ABOUT_LABELS[ABOUT_ITEM_COUNT] = {
    STR_ABOUT_CAPACITY, STR_ABOUT_SONGS, STR_ABOUT_ALBUMS, STR_ABOUT_ARTISTS, STR_ABOUT_FIRMWARE};

static ScreenAction open_about(void *context)
{
    SettingsScreens *screens = context;
    for (uintptr_t index = 0; index < ABOUT_ITEM_COUNT; index++) {
        screens->list_items[index] = (MenuItem){.label = i18n_text(ABOUT_LABELS[index]),
                                                .select = NULL,
                                                .context = (void *)index,
                                                .value = about_item_value};
    }
    MenuConfig config = {.title = i18n_text(STR_SETTINGS_ABOUT),
                         .items = screens->list_items,
                         .item_count = ABOUT_ITEM_COUNT,
                         .theme = screens->theme};
    return screen_action_push(menu_screen_init(&screens->list, config));
}

enum {
    ROW_BLUETOOTH = SETTINGS_CHOICE_COUNT,
    ROW_EQUALIZER,
    ROW_DATE_TIME,
    ROW_FOLDERS,
    ROW_RESCAN,
    ROW_ABOUT,
    ROW_DIAGNOSTICS
};

typedef struct SettingsLink {
    StringId label;
    ScreenAction (*select)(void *context);
    const char *(*value)(const void *context);
} SettingsLink;

ECHO_RESIDENT static const SettingsLink LINKS[ROW_DIAGNOSTICS - ROW_BLUETOOTH + 1] = {
    {STR_BT_TITLE, bluetooth_screen_open, bluetooth_screen_summary},
    {STR_SETTINGS_EQUALIZER, equalizer_screen_open, equalizer_screen_summary},
    {STR_SETTINGS_DATE_TIME, date_time_screen_open, date_time_screen_summary},
    {STR_SETTINGS_MUSIC_FOLDERS, folders_screen_open, folders_screen_summary},
    {STR_SETTINGS_RESCAN, request_rescan, NULL},
    {STR_SETTINGS_ABOUT, open_about, NULL},
    {STR_DIAG_TITLE, menu_open_screen, NULL},
};

ECHO_RESIDENT static const uint8_t ALL_ROWS[SETTINGS_KID_COUNT + SETTINGS_PARENT_COUNT] = {
    CHOICE_SHUFFLE,  CHOICE_REPEAT,      ROW_BLUETOOTH,     CHOICE_SLEEP,      CHOICE_THEME,
    CHOICE_ACCENT,   CHOICE_BRIGHTNESS,  CHOICE_MAX_VOLUME, CHOICE_GAIN,       CHOICE_ROCKER,
    CHOICE_SWAP,     CHOICE_ORIENTATION, CHOICE_START,      CHOICE_TIMEOUT,    CHOICE_AUTO_OFF,
    CHOICE_POWER_ON, ROW_EQUALIZER,      CHOICE_LYRICS,     CHOICE_CLOCK,      ROW_DATE_TIME,
    ROW_FOLDERS,     ROW_RESCAN,         CHOICE_USB_MODE,   CHOICE_USB_PROMPT, CHOICE_LANGUAGE,
    ROW_ABOUT,       ROW_DIAGNOSTICS};

static bool choice_shown(const void *context)
{
    const SettingsEntry *entry = context;
    if (entry->choice == &CHOICES[CHOICE_ACCENT]) {
        return default_theme_takes_accent(theme_store_package());
    }
    return true;
}

static bool diagnostics_shown(const void *context)
{
    return context != NULL;
}

_Static_assert(offsetof(SettingsContext, equalizer) ==
                   offsetof(SettingsContext, bluetooth) + sizeof(void *),
               "link targets must stay contiguous");
_Static_assert(offsetof(SettingsContext, date_time) ==
                   offsetof(SettingsContext, bluetooth) + 2 * sizeof(void *),
               "link targets must stay contiguous");
_Static_assert(offsetof(SettingsContext, folders) ==
                   offsetof(SettingsContext, bluetooth) + 3 * sizeof(void *),
               "link targets must stay contiguous");
_Static_assert(offsetof(SettingsContext, diagnostics) ==
                   offsetof(SettingsContext, bluetooth) + 4 * sizeof(void *),
               "link targets must stay contiguous");

static void *link_context(SettingsScreens *screens, int row)
{
    if (row == ROW_RESCAN) {
        return &screens->context;
    }
    if (row == ROW_ABOUT) {
        return screens;
    }
    size_t slot = row == ROW_DIAGNOSTICS ? 4u : (size_t)(row - ROW_BLUETOOTH);
    void *target = NULL;
    __builtin_memcpy(&target, (const char *)&screens->context.bluetooth + slot * sizeof target,
                     sizeof target);
    return target;
}

static MenuItem row_item(SettingsScreens *screens, int row)
{
    if (row < SETTINGS_CHOICE_COUNT) {
        SettingsEntry *entry = &screens->entries[row];
        return (MenuItem){.label = choice_label(&CHOICES[row]),
                          .select = open_choice,
                          .context = entry,
                          .value = choice_value,
                          .opens = true,
                          .shown = choice_shown,
                          .shown_context = entry};
    }
    const SettingsLink *link = &LINKS[row - ROW_BLUETOOTH];
    return (MenuItem){.label = i18n_text(link->label),
                      .select = link->select,
                      .context = link_context(screens, row),
                      .value = link->value,
                      .opens = row != ROW_RESCAN,
                      .shown = row == ROW_DIAGNOSTICS ? diagnostics_shown : NULL,
                      .shown_context = screens->context.diagnostics};
}

__attribute__((noinline)) Screen *settings_screens_init(SettingsScreens *screens,
                                                        SettingsContext context, const Theme *theme)
{
    list_screens = screens;
    screens->context = context;
    screens->theme = theme;
    for (int index = 0; index < SETTINGS_CHOICE_COUNT; index++) {
        screens->entries[index] = (SettingsEntry){.choice = &CHOICES[index], .owner = screens};
    }
    for (int index = 0; index < SETTINGS_KID_COUNT + SETTINGS_PARENT_COUNT; index++) {
        MenuItem *target = index < SETTINGS_KID_COUNT
                               ? &screens->items[index]
                               : &screens->parent_items[index - SETTINGS_KID_COUNT];
        *target = row_item(screens, ALL_ROWS[index]);
    }
    MenuConfig parent = {.title = "Parent settings",
                         .items = screens->parent_items,
                         .item_count = SETTINGS_PARENT_COUNT,
                         .theme = theme};
    menu_screen_init(&screens->parent, parent);
    MenuConfig menu = {.title = i18n_text(STR_MENU_SETTINGS),
                       .items = screens->items,
                       .item_count = SETTINGS_KID_COUNT,
                       .theme = theme};
    return menu_screen_init(&screens->menu, menu);
}

Screen *settings_screens_parent(SettingsScreens *screens)
{
    return &screens->parent.screen;
}
