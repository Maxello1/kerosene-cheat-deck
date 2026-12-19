#pragma once

#include "unlocks.hpp"
#include <cassert>
#include <chrono>
#include <cstdio>

namespace tests {
using namespace deck;
struct MockTable {
    std::array<uint8_t, menuIndex + 1> values{};
    size_t missing = SIZE_MAX;
    size_t alias = SIZE_MAX;
    size_t failReadback = SIZE_MAX;

    static size_t index(uint32_t key) {
        for (size_t i = 0; i <= menuIndex; ++i) if (keyAt(i) == key) return i;
        assert(false);
        return 0;
    }
    static uint8_t* find(void* manager, uint32_t key) {
        auto& m = *static_cast<MockTable*>(manager);
        const size_t i = index(key);
        if (m.missing == i) return nullptr;
        return &m.values[m.alias == i ? 0 : i];
    }
};

inline MockTable* current;
inline bool check(uint32_t key, int group) {
    assert(group == 0);
    const auto index = MockTable::index(key);
    return index != current->failReadback && (current->values[index] & unlockedBit);
}
inline const char* change(MockTable& t, Request request, History& h, Status& s) {
    current = &t;
    return detail::transact({&t, t.values.data(), MockTable::find, check}, request, h, s);
}

inline void transactions() {
    MockTable table;
    History h{};
    Status status{};
    // Preserve other bits (including the high bit) and two already earned cheats.
    table.values[0] = 0x82;
    table.values[5] = 0xAD;
    table.values[35] = 0x6;
    table.values[menuIndex] = 0x40;
    const auto original = table.values;

    assert(!change(table, Request::Inspect, h, status));
    assert(!status.menu && !status.hidden && status.unlocked == 2 && table.values == original);
    assert(change(table, Request::Restore, h, status));
    assert(!change(table, Request::MenuOnly, h, status));
    assert(status.menu && table.values[menuIndex] == 0x42 && status.unlocked == 2);
    for (size_t i = 0; i < menuIndex; ++i) assert(table.values[i] == original[i]);
    assert(!change(table, Request::All, h, status));
    assert(status.menu && status.hidden && status.unlocked == 61);
    const auto all = table.values;
    for (size_t i = 0; i <= menuIndex; ++i) assert(all[i] == (original[i] | 2));
    assert(!change(table, Request::All, h, status) && table.values == all);

    MockTable other = table;
    assert(change(other, Request::Restore, h, status) && other.values == all);
    table.values[4] ^= 0x40;
    assert(change(table, Request::Restore, h, status) && table.values[menuIndex] == 0x42);
    table.values[4] ^= 0x40;
    assert(!change(table, Request::Restore, h, status) && table.values == original);
    for (auto index : {size_t(0), size_t(7), menuIndex}) {
        table.missing = index;
        assert(change(table, Request::All, h, status) && !h.manager && table.values == original);
    }
    table.missing = hiddenIndex;
    assert(!change(table, Request::All, h, status));
    assert(!status.hiddenPresent && !status.hidden && status.unlocked == 61);
    assert(!change(table, Request::Restore, h, status) && table.values == original);
    table.missing = SIZE_MAX;
    table.alias = 23;
    assert(change(table, Request::All, h, status) && table.values == original);
    table.alias = SIZE_MAX;
    table.failReadback = 50;
    assert(change(table, Request::All, h, status) && !h.manager && table.values == original);
    table.failReadback = SIZE_MAX;
    table.values[menuIndex] = 15; // post-story save
    assert(!change(table, Request::All, h, status));
    assert(!change(table, Request::Restore, h, status) && table.values[menuIndex] == 15);

    using Clock = std::chrono::steady_clock;
    const auto start = Clock::now();
    for (unsigned i = 0; i < 500; ++i) {
        assert(!change(table, Request::All, h, status));
        assert(!change(table, Request::Restore, h, status));
    }
    const double ms = std::chrono::duration<double, std::milli>(Clock::now() - start).count();
    std::printf("Unlock, restore, conflict and rollback cases passed. Mean simulated operation %.3f ms.\n", ms / 1000);
}
} // namespace tests
