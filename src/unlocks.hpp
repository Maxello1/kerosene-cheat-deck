#pragma once

#include "catalog.hpp"

#include <array>

namespace deck {

constexpr uint32_t xbox1021 = 0x6AF783D4;
constexpr uint8_t unlockedBit = 0x02;
constexpr uint32_t keyAt(size_t n) { return n == menuIndex ? menuUnlock : cheats[n].unlock; }

enum class Request { Inspect, MenuOnly, All, Restore };
struct Status {
    unsigned unlocked{};
    bool menu{};
    bool hidden{};
    bool hiddenPresent{};
};

// A saved address is an identity check only. Always look up the item again before use.
struct Change {
    uint8_t* address{};
    uint8_t original{};
};
using Changes = std::array<Change, menuIndex + 1>;
struct History {
    void* manager{};
    void* table{};
    Changes changed{};
};

// Xbox story data, resolved on demand, never on a background thread.
const char* update(Request request, History& history, Status& result);
const char* checkAccess(const Cheat& cheat);

namespace detail {
struct Table {
    void* manager;
    void* buckets;
    uint8_t* (*find)(void*, uint32_t);
    bool (*check)(uint32_t, int);
};

const char* transact(Table table, Request request, History& history, Status& result);
} // namespace detail
} // namespace deck
