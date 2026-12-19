// Load the actual release ASI against a non-game ViceHook DLL. No game process required.
#include "main.h"
#include "kerosene_addon.h"
#include "transactions.hpp"
#include "image.hpp"

#include <algorithm>
#include <cstring>
#include <memory>
#include <string>
#include <vector>

VH_API void simulate(uint32_t build, uint64_t* (*dispatch)(uint64_t, const uint64_t*, unsigned), uint64_t absent);
extern "C" int32_t KEROSENE_CALL kerosene_addon_init(const KeroseneApiV1*);
extern "C" void KEROSENE_CALL kerosene_addon_shutdown();

namespace {
using namespace deck;
using tests::MockTable;

template<class T> T symbol(HMODULE module, const char* name) {
    auto entry = GetProcAddress(module, name);
    assert(entry);
    T address;
    static_assert(sizeof(address) == sizeof(entry));
    std::memcpy(&address, &entry, sizeof address);
    return address;
}

struct Item {
    KeroMenu page{};
    std::string name, help;
    KeroActionFn select{};
    void* user{};
    bool visible = true;
    void run() const { assert(visible && select); select(user); }
};

struct Host {
    std::vector<std::string> pages{""};
    std::vector<Item> items{{}};
    KeroStringFn search{};
    KeroHotkeyFn repeat{};
    KeroTickFn tick{};
    KeroEventFn off{};
    std::string message;
    bool rejectTick{};

    Item& find(const std::string& name, const std::string& page = "") {
        for (auto& i : items) if (name == i.name && (page.empty() || pages.at(i.page) == page)) return i;
        assert(false);
        return items[0];
    }
    KeroItem add(KeroMenu page, const char* name, const char* help, KeroActionFn f, void* user) {
        assert(page && page < pages.size() && *name && *help);
        assert(std::strlen(name) <= KEROSENE_MAX_LABEL && std::strlen(help) <= KEROSENE_MAX_DESCRIPTION);
        items.push_back({page, name, help, f, user});
        return static_cast<KeroItem>(items.size() - 1);
    }
} host;

KeroseneApiV1 apiFor(unsigned minor) {
    KeroseneApiV1 api{};
    api.abi_major = 1;
    api.abi_minor = minor;
    api.size = minor == 1 ? offsetof(KeroseneApiV1, spawn_vehicle)
        : minor == 2 ? offsetof(KeroseneApiV1, get_workshop_info) : sizeof api;
    api.menu_create = [](void*, const char* name) -> KeroMenu {
        host.pages.emplace_back(name);
        return static_cast<KeroMenu>(host.pages.size() - 1);
    };
    api.add_action = [](void*, KeroMenu m, const char* n, const char* h, KeroActionFn fn, void* u) {
        return host.add(m, n, h, fn, u);
    };
    api.add_link = [](void*, KeroMenu m, const char* n, const char* h, KeroMenu target) {
        assert(target > 0 && target < host.pages.size());
        return host.add(m, n, h, nullptr, nullptr);
    };
    api.add_info = [](void*, KeroMenu m, const char* n, const char* h, KeroTextFn f, void* u) {
        char status[32]{};
        f(u, status, sizeof status);
        assert(status[0]);
        return host.add(m, n, h, nullptr, nullptr);
    };
    api.add_text_input = [](void*, KeroMenu m, const char* n, const char* h, const char*, const char*, KeroStringFn f, void* u) {
        host.search = f;
        return host.add(m, n, h, nullptr, u);
    };
    api.item_set_label = [](void*, KeroItem item, const char* text) -> int32_t {
        host.items.at(item).name = text;
        return KEROSENE_OK;
    };
    api.item_set_visible = [](void*, KeroItem item, int32_t visible) -> int32_t {
        host.items.at(item).visible = visible != 0;
        return KEROSENE_OK;
    };
    api.item_set_text = [](void*, KeroItem, const char*) -> int32_t { return KEROSENE_OK; };
    api.notify = [](void*, const char* text) { host.message = text; };
    api.log = [](void*, int32_t, const char*) {};
    api.register_tick = [](void*, KeroTickFn f, void*) -> int32_t {
        if (host.rejectTick && f) return KEROSENE_ERROR;
        host.tick = f;
        return KEROSENE_OK;
    };
    api.subscribe = [](void*, uint32_t type, KeroEventFn callback, void*) -> int32_t {
        assert(type == KEROSENE_EVENT_EFFECTS_OFF);
        host.off = callback;
        return 1;
    };
    api.register_hotkey = [](void*, const KeroHotkeyDescV1* hk) -> KeroHotkey {
        assert(!hk->key && !hk->pad && hk->callback);
        host.repeat = hk->callback;
        return 1;
    };
    api.add_hotkey_row = [](void*, KeroMenu, KeroHotkey) -> KeroItem { return 1; };
    return api;
}

struct Game {
    MockTable unlocks;
    uint32_t hero = 0x072B3FF4;
    uint64_t ped = 23;
    unsigned calls{}, wanted{}, frame{}, inputs{};
    bool phone{}, refuse{}, wheel{}, cover{}, tabLeft{}, tabRight{}, opening{};
    char previous{}, edge{};
    std::string code;
};
// The mock records must live in writable private memory like the live story table.
const auto storage = std::make_unique<Game>();
Game& game = *storage;

uint64_t* dispatch(uint64_t id, const uint64_t* a, unsigned n) {
    static uint64_t result[2];
    ++game.calls;
    result[0] = 0;
    result[1] = 0;
    switch (id) {
    case 0x6471F11FF69D8A77: assert(!n); result[0] = game.ped; break;
    case 0xD1F0E9882BD42914: assert(n == 2); result[0] = 1; break;
    case 0x18AFB44582A4E077: assert(n == 2); break;
    case 0xC2AFEF69CD5E1C47: assert(n == 2); result[0] = 0xCAFE; break;
    case 0xE14D40F7F7B2B95D: assert(n == 2 && a[0] == 0xCAFE); result[0] = game.hero; break;
    case 0x7D0DA88AD501AD08: assert(n == 3 && a[2] == 0); result[0] = game.phone; break;
    case 0xF6740262543ACD06: assert(n == 2); result[0] = game.wanted; break;
    case 0x49FBF18A3B499F38: {
        assert(n == 2 && a[1] == 0);
        auto* p = MockTable::find(&game.unlocks, static_cast<uint32_t>(a[0]));
        result[0] = p && (*p & 2);
        break;
    }
    case 0x045C4FA1175DA798: {
        assert(n == 3 && (a[0] == 0 || a[0] == 2) && a[2] == 0x3F800000);
        ++game.inputs;
        if (game.refuse) break;
        result[0] = 1;
        switch (a[1]) {
        case 0x4CF871D0: game.opening = true; break;
        case 0xCBD5B26E: game.tabLeft = true; break;
        case 0x110AD1D2: game.tabRight = true; break;
        case 0xAC4BD4F1: game.wheel = true; break;
        case 0xDE794E3E: game.cover = true; break;
        case 0x911CB09E: game.edge = 'U'; break;
        case 0x4403F97F: game.edge = 'D'; break;
        case 0xAD7FCC5B: game.edge = 'L'; break;
        case 0x65F9EC5B: game.edge = 'R'; break;
        default: assert(false);
        }
        break;
    }
    default: assert(false);
    }
    return result;
}

void frame(double dt) {
    assert(host.tick);
    game.tabLeft = game.tabRight = game.wheel = game.cover = game.opening = false;
    game.edge = 0;
    host.tick(nullptr, dt);
    assert(game.tabLeft == game.wheel && game.tabRight == game.cover);
    assert(!game.cover || game.wheel);
    if (!game.phone) assert(!game.wheel && (!game.edge || (game.opening && game.edge == 'U')));
    else if (game.edge) {
        assert(game.wheel && game.cover);
        if (!game.previous) game.code += game.edge;
        else assert(game.previous == game.edge);
    }
    game.previous = game.edge;
    ++game.frame;
}

void loadGame() {
    game = {};
    simulate(xbox1021, dispatch, 0);
    History history{};
    Status status{};
    assert(!tests::change(game.unlocks, Request::All, history, status));
}

void runCheats(unsigned fps) {
    for (const auto& cheat : cheats) {
        loadGame();
        game.hero = fps == 60 ? 0x072B3FF4 : 0xD058819F;
        game.phone = fps == 20;
        const auto& row = host.find(cheat.name, fps == 144 ? "Search Cheats" : "");
        assert(row.help.find(cheat.effect) != std::string::npos && row.help.find(cheat.requirement) != std::string::npos);
        assert(row.help.find(cheat.code) != std::string::npos);
        row.run();
        assert(host.tick);
        bool opening = false;
        while (host.tick) {
            assert(game.frame < 5 * fps);
            if (opening && game.frame >= fps / 4) game.phone = true;
            frame(1.0 / fps);
            opening |= game.opening;
            if (game.code == "LDRDURU") game.wanted = 1;
        }
        assert(game.code == cheat.code);
        assert(host.message.find(game.wanted ? "Wanted level increased" : "Code sent") != std::string::npos);
    }
}

void failures() {
    auto& cash = host.find("$250,000");
    loadGame();
    host.find("Unlock Menu + All Cheats").run();
    assert(host.message.find("layout") != std::string::npos); // test DLL has no game image
    simulate(42, dispatch, 0);
    cash.run();
    assert(!host.tick && host.message.find("1.0.2.1") != std::string::npos);
    simulate(xbox1021, dispatch, 0x045C4FA1175DA798);
    cash.run();
    assert(!host.tick && !game.inputs);
    loadGame();
    game.hero = 0;
    cash.run();
    assert(!host.tick && !game.inputs);
    loadGame();
    game.unlocks.values[menuIndex] = 0;
    cash.run();
    assert(!host.tick && !game.inputs);
    game.unlocks.values[menuIndex] = 2;
    game.unlocks.values[0] = 0;
    cash.run();
    assert(!host.tick && !game.inputs);
    loadGame();
    host.rejectTick = true;
    cash.run();
    assert(!host.tick && !game.inputs);
    host.rejectTick = false;
    cash.run();
    game.refuse = true;
    frame(0.05);
    assert(!host.tick && game.code.empty());
    loadGame();
    cash.run();
    while (host.tick) frame(0.05);
    assert(game.code.empty() && game.frame < 70);
    loadGame();
    game.phone = true;
    cash.run();
    while (game.code.empty()) frame(0.05);
    game.phone = false;
    frame(0.05);
    assert(!host.tick && game.code == "U");
    loadGame();
    cash.run();
    ++game.ped;
    frame(0.05);
    assert(!host.tick && !game.inputs);
    cash.run();
    host.find("Drunk").run();
    assert(host.tick && host.message.find("Already") != std::string::npos);
    cash.run();
    assert(!host.tick);
    cash.run();
    host.off(nullptr, nullptr);
    assert(!host.tick && !game.inputs);
    if (host.repeat) {
        host.repeat(nullptr, 1, KEROSENE_HOTKEY_DOWN);
        assert(host.tick);
        frame(1.5);
        assert(!host.tick && !game.inputs);
    }
}

// Link the same menu, phone and transaction objects as the ASI, substituting only the
// Xbox directory binding. Drive the actual button callbacks on a single locked story.
void unlockRunRestore(bool withHidden) {
    host = {};
    game = {};
    if (!withHidden) game.unlocks.missing = hiddenIndex;
    simulate(xbox1021, dispatch, 0);
    auto api = apiFor(3);
    assert(kerosene_addon_init(&api) == KEROSENE_OK);
    const auto original = game.unlocks.values;
    for (const auto& c : cheats) host.find(c.name).run();
    assert(!host.tick && !game.inputs && game.unlocks.values == original);
    host.find("Unlock Menu Only").run();
    assert(game.unlocks.values[menuIndex] == 2);
    for (size_t i = 0; i < menuIndex; ++i) assert(!game.unlocks.values[i]);
    host.find("Max Ammo").run();
    assert(!host.tick && !game.inputs);
    host.find("Restore Unlocks").run();
    assert(game.unlocks.values == original);
    host.find("Unlock Menu + All Cheats").run();
    assert(host.message.find("Menu on  61/61") != std::string::npos);
    assert(game.unlocks.values[menuIndex] == 2);
    for (size_t i = 0; i < menuIndex; ++i) {
        game.phone = true;
        game.code.clear();
        game.previous = 0;
        host.find(cheats[i].name).run();
        if (!withHidden && i == hiddenIndex) {
            assert(!host.tick && !game.unlocks.values[i]);
            continue;
        }
        assert(host.tick && game.unlocks.values[i] == 2);
        for (int f = 0; f < 250 && host.tick; ++f)
            frame(f % 3 == 0 ? 1.0 / 20 : 1.0 / 90);
        assert(!host.tick && game.code == cheats[i].code);
    }
    host.find("Restore Unlocks").run();
    assert(game.unlocks.values == original && !host.tick);
    kerosene_addon_shutdown();
    std::printf("Locked story -> menu alone -> restore -> unlock all -> %u code entries -> exact restore passed.\n",
                withHidden ? 62u : 61u);
}

void checkImage(const wchar_t* path) {
    // No DLL load or game launch. The OS maps only data, with execution prohibited.
    HANDLE file = CreateFileW(path, GENERIC_READ, FILE_SHARE_READ, nullptr, OPEN_EXISTING, 0, nullptr);
    assert(file != INVALID_HANDLE_VALUE);
    HANDLE mapping = CreateFileMappingW(file, nullptr, PAGE_READONLY | SEC_IMAGE_NO_EXECUTE, 0, 0, nullptr);
    assert(mapping);
    auto* data = static_cast<const uint8_t*>(MapViewOfFile(mapping, FILE_MAP_READ, 0, 0, 0));
    assert(data && detail::matchesImage(data));
    UnmapViewOfFile(data);
    CloseHandle(mapping);
    CloseHandle(file);
    std::printf("Build and nine game signatures match (read-only image).\n");
}
} // namespace

// Test executable only. The distributed ASI links src/xbox.cpp instead.
const char* deck::update(Request request, History& history, Status& result) {
    return tests::change(game.unlocks, request, history, result);
}

int wmain(int argc, wchar_t** argv) {
    tests::transactions();
    unlockRunRestore(false);
    unlockRunRestore(true);
    for (int i = 1; i < argc; ++i) checkImage(argv[i]);
    HMODULE addon = LoadLibraryW(L".\\build\\CheatDeck.asi");
    assert(addon);
    const auto init = symbol<KeroseneAddonInitFn>(addon, "kerosene_addon_init");
    const auto info = symbol<KeroseneAddonInfoFn>(addon, "kerosene_addon_info");
    const auto stop = symbol<KeroseneAddonShutdownFn>(addon, "kerosene_addon_shutdown");
    const auto* manifest = symbol<const KeroseneAddonManifestV1*>(addon, "kerosene_addon_manifest");
    KeroseneAddonInfoV1 meta{};
    assert(info(nullptr) == KEROSENE_BAD_ARG && info(&meta) == KEROSENE_BAD_ARG);
    meta.size = sizeof meta;
    assert(info(&meta) == KEROSENE_OK && !std::strcmp(meta.name, "Cheat Deck"));
    assert(manifest->magic == KEROSENE_MANIFEST_MAGIC && manifest->size == sizeof *manifest);
    assert(!std::strcmp(meta.id, manifest->id) && !std::strcmp(meta.name, manifest->name));
    assert(meta.abi_minor == 1 && meta.abi_minor == manifest->abi_minor && !std::strcmp(meta.version, manifest->version));
    auto bad = apiFor(0);
    assert(init(&bad) == KEROSENE_UNSUPPORTED_ABI && init(nullptr) == KEROSENE_UNSUPPORTED_ABI);
    bad = apiFor(3);
    bad.size = 12;
    assert(init(&bad) == KEROSENE_UNSUPPORTED_ABI);
    for (unsigned minor : {1u, 2u, 3u}) {
        loadGame();
        host = {};
        auto api = apiFor(minor);
        assert(init(&api) == KEROSENE_OK && !host.tick && !game.calls);
        assert(host.pages.at(1) == meta.name && host.off && host.search && bool(host.repeat) == (minor == 3));
        host.search(nullptr, "  TANk ");
        assert(host.find("Hauners Rhino Tank", "Search Cheats").visible);
        assert(!host.find("Drunk", "Search Cheats").visible);
        host.search(nullptr, "no-such-item");
        host.find("No matches - clear search").run();
        for (const auto& c : cheats) {
            const auto group = std::find_if(std::begin(sections), std::end(sections),
                [&](const Section& s) { return s.group == c.group; });
            assert(group != std::end(sections) && host.find(c.name, group->title).visible);
            assert(host.find(c.name, "Search Cheats").visible);
        }
        assert(!game.calls && !host.tick);
        for (unsigned fps : {20u, 60u, 144u}) runCheats(fps);
        failures();
        stop();
        std::printf("CheatDeck.asi %s API 1.%u: 62 codes at 20/60/144 FPS, search, cancellation and guards passed.\n",
                    meta.version, minor);
    }
    FreeLibrary(addon);
    return 0;
}
