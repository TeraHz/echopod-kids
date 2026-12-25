#include <string.h>

#include "check.h"
#include "default_theme.h"
#include "fake_hal.h"
#include "settings/settings.h"
#include "settings_screens.h"
#include "theme_fixture.h"
#include "theme_store.h"

static SettingsScreens screens;
static SettingsStore default_store;
static Library empty_library;
static Player default_player;
static Screen dummy_diagnostics;

static const char *const KID_LABELS[SETTINGS_KID_COUNT] = {
    "Shuffle", "Repeat", "Bluetooth", "Sleep timer", "Theme", "Accent color", "Brightness"};

static const char *const PARENT_LABELS[SETTINGS_PARENT_COUNT] = {
    "Max volume",         "Gain",          "+/- buttons",    "Swap volume buttons",
    "Orientation",        "Start screen",  "Screen timeout", "Auto off",
    "Power on",           "Equalizer",     "Lyrics",         "Clock",
    "Date & time",        "Music folders", "Rescan library", "USB mode",
    "Ask when connected", "Language",      "About",          "Diagnostics"};

static Screen *start(void)
{
    default_store = (SettingsStore){.settings = settings_defaults()};
    fake_hal_reset();
    theme_store_start(THEME_DARK);
    player_init(&default_player, &empty_library);
    player_set_max_volume(&default_player, settings_volume_limit(&default_store.settings));
    return settings_screens_init(&screens,
                                 (SettingsContext){.store = &default_store,
                                                   .player = &default_player,
                                                   .diagnostics = &dummy_diagnostics},
                                 &DEFAULT_THEME);
}

static void kid_settings_lists_only_kid_safe_rows(void)
{
    Screen *top = start();
    CHECK_EQUAL(0, strcmp("Settings", top->title));
    CHECK_EQUAL(SETTINGS_KID_COUNT, screens.menu.config.item_count);
    for (int index = 0; index < SETTINGS_KID_COUNT; index++) {
        CHECK_EQUAL(0, strcmp(KID_LABELS[index], screens.items[index].label));
        CHECK(screens.items[index].opens);
    }
}

static void parent_settings_lists_all_parent_controls(void)
{
    start();
    Screen *parent = settings_screens_parent(&screens);
    CHECK_EQUAL(0, strcmp("Parent settings", parent->title));
    CHECK_EQUAL(SETTINGS_PARENT_COUNT, screens.parent.config.item_count);
    for (int index = 0; index < SETTINGS_PARENT_COUNT; index++) {
        CHECK_EQUAL(0, strcmp(PARENT_LABELS[index], screens.parent_items[index].label));
    }
}

static void max_volume_clamps_active_player_and_dac_volume_immediately(void)
{
    start();
    default_store.settings.dac_volume = 40;
    player_change_volume(&default_player, 50);
    CHECK_EQUAL(35, player_status(&default_player).volume);
    screens.parent_items[0].select(screens.parent_items[0].context);
    CHECK_EQUAL(0, strcmp("Max volume", screens.choice.config.title));
    screens.choice.config.choose(screens.choice.config.context, 2);
    CHECK_EQUAL(25, settings_volume_limit(&default_store.settings));
    CHECK_EQUAL(25, player_status(&default_player).volume);
    CHECK_EQUAL(25, default_store.settings.dac_volume);
    CHECK_EQUAL(25, fake_hal_dac_volume());
    CHECK_EQUAL(25, fake_hal_dac_max_volume());
    CHECK_EQUAL(25, fake_hal_audio_max_volume());
    player_change_volume(&default_player, 10);
    CHECK_EQUAL(25, player_status(&default_player).volume);
}

static void start_screen_lists_only_reachable_home_screens(void)
{
    start();
    screens.parent_items[5].select(screens.parent_items[5].context);
    CHECK_EQUAL(7, screens.choice.config.option_count);
    CHECK_EQUAL(STR_MENU_COVER_FLOW, screens.choice.config.option_ids[2]);
    screens.choice.config.choose(screens.choice.config.context, 2);
    CHECK_EQUAL(START_COVER_FLOW, default_store.settings.start_screen);
    CHECK_EQUAL(2, screens.choice.config.current(screens.choice.config.context));
    default_store.settings.start_screen = START_GENRES;
    CHECK_EQUAL(0, screens.choice.config.current(screens.choice.config.context));
}

static void theme_files_and_accents_work_in_kid_settings(void)
{
    uint32_t size = 0;
    start();
    theme_fixture_on_card("ember.echotheme", "Ember.echotheme", &size);
    screens.items[4].select(screens.items[4].context);
    CHECK_EQUAL(THEME_COUNT + 1, screens.choice.config.option_count);
    screens.choice.config.choose(screens.choice.config.context, THEME_COUNT);
    CHECK(theme_store_card());
    CHECK(!screens.items[5].shown(screens.items[5].shown_context));
}

int main(void)
{
    const TestCase cases[] = {
        TEST_CASE(kid_settings_lists_only_kid_safe_rows),
        TEST_CASE(parent_settings_lists_all_parent_controls),
        TEST_CASE(max_volume_clamps_active_player_and_dac_volume_immediately),
        TEST_CASE(start_screen_lists_only_reachable_home_screens),
        TEST_CASE(theme_files_and_accents_work_in_kid_settings),
    };
    return test_run_all(cases, TEST_CASE_COUNT(cases));
}
