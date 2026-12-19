#include "kerosene_addon.h"
#include "phone.hpp"
#include "unlocks.hpp"

#include <algorithm>
#include <cstdio>
#include <string_view>

#define DECK_ID "kerosene-cheat-deck"
#define DECK_NAME "Cheat Deck"
#define DECK_VERSION "0.1.1"
constexpr uint32_t minimumApi = 1; // API 1.1 menus. Use the 1.3 hotkeys when present.

namespace {
using namespace deck;
struct Row {
    const Cheat* cheat;
    KeroItem searchItem;
};

struct Session {
    const KeroseneApiV1* api{};
    void* ctx{};
    History history{};
    Phone phone{};
    Row rows[std::size(cheats)]{};
    const Cheat* last{};
    KeroItem repeat{}, noMatches{}, query{};
    char status[64]{"Unchecked"};
};
Session state;

void notice(const char* message) {
    state.api->notify(state.ctx, message);
    state.api->log(state.ctx, KEROSENE_LOG_INFO, message);
}

void change(Request request) {
    if (state.phone.active()) return notice("Finish or cancel the current code first.");
    Ped player{};
    if (const char* error = storyPlayer(player)) return notice(error);
    Status s{};
    if (const char* error = update(request, state.history, s)) {
        std::snprintf(state.status, sizeof state.status, "Check failed");
        return notice(error);
    }
    std::snprintf(state.status, sizeof state.status, "%s  %u/61%s", s.menu ? "Menu on" : "Menu off",
                  s.unlocked, s.hidden ? " + Jump" : "");
    char line[128];
    std::snprintf(line, sizeof line, "%s%s%s", request == Request::Restore ? "Restored. " : "",
                  state.status, s.hiddenPresent ? "" : " (hidden entry absent)");
    notice(line);
}

void unlockAll(void*) { change(Request::All); }
void menuOnly(void*) { change(Request::MenuOnly); }
void inspect(void*) { change(Request::Inspect); }
void restore(void*) { change(Request::Restore); }

void statusText(void*, char* out, uint32_t size) {
    std::snprintf(out, size, "%s", state.phone.active() ? "Entering code..." : state.status);
}

void finish(const char* message) {
    const auto* cheat = state.phone.active();
    if (!cheat) return;
    state.api->register_tick(state.ctx, nullptr, nullptr);
    state.phone = {};
    char line[160];
    std::snprintf(line, sizeof line, "%s - %s", cheat->name, message);
    notice(line);
}

void tick(void*, double dt) {
    if (const char* done = state.phone.step(dt)) finish(done);
}

void start(const Cheat& cheat) {
    if (const auto* active = state.phone.active()) {
        if (active == &cheat) return finish("Canceled.");
        return notice("Already entering a code. Select the same row to cancel.");
    }
    Ped ped{};
    if (const char* error = storyPlayer(ped)) return notice(error);
    if (const char* error = checkAccess(cheat)) return notice(error);
    if (const char* error = state.phone.begin(cheat, ped)) return notice(error);
    if (state.api->register_tick(state.ctx, tick, nullptr) != KEROSENE_OK) {
        state.phone = {};
        return notice("Could not start phone input.");
    }
    state.last = &cheat;
    char line[112];
    std::snprintf(line, sizeof line, "Repeat %s", cheat.name);
    state.api->item_set_label(state.ctx, state.repeat, line);
    state.api->item_set_visible(state.ctx, state.repeat, 1);
    std::snprintf(line, sizeof line, "Entering %s  [%s]", cheat.name, cheat.code);
    notice(line);
}

void selectRow(void* user) { start(*static_cast<Row*>(user)->cheat); }
void repeat(void*) {
    if (state.last) start(*state.last);
    else notice("Select a cheat first.");
}

void effectsOff(void*, const KeroEventV1*) { finish("Canceled."); }
void hotkey(void*, KeroHotkey, uint32_t event) {
    if (event == KEROSENE_HOTKEY_DOWN) repeat(nullptr);
}

bool contains(std::string_view text, std::string_view query) {
    auto lower = [](char c) { return c >= 'A' && c <= 'Z' ? c + ('a' - 'A') : int(c); };
    return query.empty() || std::search(text.begin(), text.end(), query.begin(), query.end(),
        [&](char a, char b) { return lower(a) == lower(b); }) != text.end();
}

void filter(void*, const char* text) {
    std::string_view query(text ? text : "");
    while (!query.empty() && query.front() == ' ') query.remove_prefix(1);
    while (!query.empty() && query.back() == ' ') query.remove_suffix(1);
    bool any = false;
    for (const auto& row : state.rows) {
        const auto& c = *row.cheat;
        const bool show = contains(c.name, query) || contains(c.effect, query) || contains(c.code, query);
        state.api->item_set_visible(state.ctx, row.searchItem, show);
        any |= show;
    }
    state.api->item_set_visible(state.ctx, state.noMatches, !any);
}

void clearSearch(void*) {
    state.api->item_set_text(state.ctx, state.query, "");
    filter(nullptr, "");
}

bool buildMenu() {
    const auto* api = state.api;
    auto* ctx = state.ctx;
    const auto home = api->menu_create(ctx, DECK_NAME);
    const auto search = api->menu_create(ctx, "Search Cheats");
    const auto tools = api->menu_create(ctx, "Unlocks & Controls");
    if (!home || !search || !tools) return false;
    if (!api->add_action(ctx, home, "Unlock Menu + All Cheats",
        "Use a spare save. Enables Progress > Cheats and all phone codes. May expose other post-story menus "
        "and persist if saved. Using a cheat disables saving and achievements for the session.", unlockAll, nullptr)
        || !api->add_info(ctx, home, "Last Check", "Last unlock count, excluding the hidden Super Jump.", statusText, nullptr)
        || !api->add_link(ctx, home, "Search All Cheats", "Find by name, effect or code. Select a result to run it.", search))
        return false;
    state.repeat = api->add_action(ctx, home, "Repeat Last Cheat",
        "Sends the last selected code again. Repeating a toggle turns it off. Select during entry to cancel.", repeat, nullptr);
    if (!state.repeat || api->item_set_visible(ctx, state.repeat, 0) != KEROSENE_OK) return false;

    state.query = api->add_text_input(ctx, search, "Find", "Search names, effects and codes. Try ammo, plane or neon.",
                                      "Search Cheats", "", filter, nullptr);
    state.noMatches = api->add_action(ctx, search, "No matches - clear search", "Show all entries.", clearSearch, nullptr);
    if (!state.query || !state.noMatches || api->item_set_visible(ctx, state.noMatches, 0) != KEROSENE_OK
        || !api->add_action(ctx, search, "Clear Search", "Show every cheat.", clearSearch, nullptr)) return false;

    for (const auto& group : sections) {
        const auto page = api->menu_create(ctx, group.title);
        if (!page || !api->add_link(ctx, home, group.title, group.help, page)) return false;
        for (size_t i = 0; i < std::size(cheats); ++i) {
            const auto& c = cheats[i];
            if (c.group != group.group) continue;
            auto& row = state.rows[i];
            row.cheat = &c;
            char help[KEROSENE_MAX_DESCRIPTION + 1];
            std::snprintf(help, sizeof help, "%s  |  Phone + LB/RB  %s  |  Usual challenge - %s. "
                "Select to run. Select again during entry to cancel.", c.effect, c.code, c.requirement);
            if (!api->add_action(ctx, page, c.name, help, selectRow, &row)) return false;
            row.searchItem = api->add_action(ctx, search, c.name, help, selectRow, &row);
            if (!row.searchItem) return false;
        }
    }

    if (!api->add_link(ctx, home, "Unlocks & Controls", "Inspect, restore or enable only the menu. Set up repeat here.", tools)
        || !api->add_action(ctx, tools, "Check Unlocks", "Read the current unlocks without changing them.", inspect, nullptr)
        || !api->add_info(ctx, tools, "Last Check", "The count covers the 61 standard cheats.", statusText, nullptr)
        || !api->add_action(ctx, tools, "Unlock Menu Only",
            "Enables early access without unlocking individual cheats. Other post-story menus may appear. Use a spare save.",
            menuOnly, nullptr)
        || !api->add_action(ctx, tools, "Restore Unlocks",
            "Undo this addon's changes on the same loaded save. Active effects and saving restrictions remain until reload.",
            restore, nullptr)) return false;
    if (api->abi_minor >= 3 && KEROSENE_API_HAS(api, add_hotkey_row) && api->register_hotkey && api->add_hotkey_row) {
        const KeroHotkeyDescV1 desc{sizeof desc, "repeat", "Repeat Last Cheat",
            "Choose a key or controller combo to repeat the last code outside the menu.", 0, 0, 0,
            KEROSENE_HOTKEY_KEEP_FROM_GAME, hotkey, nullptr};
        if (const auto key = api->register_hotkey(ctx, &desc)) api->add_hotkey_row(ctx, tools, key);
    }
    return true;
}
} // namespace

KEROSENE_ADDON_MANIFEST(DECK_ID, DECK_NAME, DECK_VERSION, minimumApi);

extern "C" {
KEROSENE_EXPORT int32_t KEROSENE_CALL kerosene_addon_info(KeroseneAddonInfoV1* out) {
    if (!out || out->size < sizeof *out) return KEROSENE_BAD_ARG;
    *out = {sizeof *out, KEROSENE_ADDON_ABI_MAJOR, minimumApi, 0, DECK_ID, DECK_NAME, DECK_VERSION};
    return KEROSENE_OK;
}

KEROSENE_EXPORT int32_t KEROSENE_CALL kerosene_addon_init(const KeroseneApiV1* api) {
    if (!api || !KEROSENE_API_HAS(api, item_set_text) || api->abi_major != KEROSENE_ADDON_ABI_MAJOR ||
        api->abi_minor < minimumApi || !api->menu_create || !api->add_action || !api->add_link ||
        !api->add_info || !api->add_text_input || !api->item_set_text || !api->item_set_visible ||
        !api->item_set_label || !api->notify || !api->log || !api->register_tick || !api->subscribe)
        return KEROSENE_UNSUPPORTED_ABI;
    state = {};
    state.api = api;
    state.ctx = api->context;
    if (!buildMenu()) return KEROSENE_ERROR;
    api->subscribe(state.ctx, KEROSENE_EVENT_EFFECTS_OFF, effectsOff, nullptr);
    return KEROSENE_OK;
}

KEROSENE_EXPORT void KEROSENE_CALL kerosene_addon_shutdown() {
    // Kerosene retires callbacks. Frame-local input expires and no save is edited on unload.
    state = {};
}
}
