#include "unlocks.hpp"
#include "nativecaller.h"

#include <intrin.h>

namespace deck {
namespace detail {
namespace {

bool writable(uint8_t* p) {
    MEMORY_BASIC_INFORMATION region{};
    return VirtualQuery(p, &region, sizeof region) == sizeof region && region.State == MEM_COMMIT
        && (region.Protect == PAGE_READWRITE || region.Protect == PAGE_WRITECOPY)
        && region.Type != MEM_IMAGE;
}

struct Edit {
    uint8_t* target;
    uint8_t before, after;
    size_t index;
};

// The game owns the other seven bits. Never overwrite an unexpected byte, even on rollback.
bool replace(const Edit& edit, bool undo) {
    const char expected = static_cast<char>(undo ? edit.after : edit.before);
    const char desired = static_cast<char>(undo ? edit.before : edit.after);
    return _InterlockedCompareExchange8(reinterpret_cast<volatile char*>(edit.target), desired, expected) == expected;
}

const char* commit(Table table, const Edit* edits, size_t count) {
    size_t applied = 0;
    bool complete = false;
    bool reverted = true;
    __try {
        while (applied < count && replace(edits[applied], false)) ++applied;
        bool verified = applied == count;
        for (size_t i = 0; verified && i < count; ++i) {
            const Edit& edit = edits[i];
            verified = table.check(keyAt(edit.index), 0) == ((edit.after & unlockedBit) != 0);
        }
        complete = verified; // keep rollback armed until the last read returns
    } __finally {
        if (!complete) {
            while (applied) {
                if (!replace(edits[--applied], true)) reverted = false;
            }
        }
    }
    if (!reverted) return "Partial change. Reload your spare save without saving.";
    return complete ? nullptr : "Unlock check failed. Rolled back the changes.";
}

} // namespace

// Called with the same game lock used by UNLOCK_IS_UNLOCKED, without yielding.
// Resolve the whole requested set before the first write. The hidden item is optional.
const char* transact(Table table, Request request, History& history, Status& result) {
    result = {};
    const bool restoring = request == Request::Restore;
    if (restoring && !history.manager) return "No unlocks to restore in this session.";
    if (request != Request::Inspect && history.manager &&
        (table.manager != history.manager || table.buckets != history.table))
        return "Story data changed. Reload the addon before editing this save.";

    Changes next = history.changed;
    std::array<uint8_t*, menuIndex + 1> found{};
    Edit edits[menuIndex + 1]{};
    size_t count = 0;
    for (size_t i = 0; i <= menuIndex; ++i) {
        const uint32_t id = keyAt(i);
        uint8_t* const state = table.find(table.manager, id);
        if (!state && i == hiddenIndex && (request == Request::Inspect || !next[i].address)) continue;
        if (!state || !writable(state)) return "Unlock data unavailable. Try again in free roam.";
        for (size_t j = 0; j < i; ++j) {
            if (found[j] == state) return "Duplicate unlock data. No changes made.";
        }
        found[i] = state;
        const uint8_t before = *state;
        const bool on = (before & unlockedBit) != 0;
        if (table.check(id, 0) != on) return "Game and unlock table disagree. No changes made.";

        uint8_t after = before;
        if (request != Request::Inspect && next[i].address) {
            if (next[i].address != state || before != (next[i].original | unlockedBit))
                return "Unlocks changed outside Cheat Deck. No changes made.";
            if (restoring) after = next[i].original;
        } else if (!on && (request == Request::All || (request == Request::MenuOnly && i == menuIndex))) {
            next[i] = {state, before};
            after |= unlockedBit;
        }
        if (before != after) edits[count++] = {state, before, after, i};

        const bool active = (after & unlockedBit) != 0;
        if (i == menuIndex) result.menu = active;
        else if (i == hiddenIndex) {
            result.hiddenPresent = true;
            result.hidden = active;
        } else if (active) ++result.unlocked;
    }
    if (const char* error = commit(table, edits, count)) return error;
    if (restoring) history = {};
    else if (count) history = {table.manager, table.buckets, next};
    return nullptr;
}

} // namespace detail

const char* checkAccess(const Cheat& cheat) {
    // Execution only needs two public read-only native calls, even for naturally earned cheats.
    constexpr uint64_t isUnlocked = 0x49FBF18A3B499F38;
    if (!nativeExists(isUnlocked)) return "Cannot check cheat access. Check ViceHook.";
    if (!vh::invoke<bool>(isUnlocked, menuUnlock, 0)) return "Choose Unlock Menu + All Cheats first.";
    if (!vh::invoke<bool>(isUnlocked, cheat.unlock, 0)) return cheat.group == Group::Hidden
        ? "Super Jump is unavailable on this save." : "Locked. Choose Unlock Menu + All Cheats first.";
    return nullptr;
}

} // namespace deck
