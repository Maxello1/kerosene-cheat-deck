// Minimal host for the offline loader test. Never install this DLL in a game folder.
#define VICEHOOK_BUILDING
#include "main.h"
#include <cassert>

namespace {
uint32_t version;
uint64_t current, unavailable;
uint64_t args[8];
unsigned count;
using Callback = uint64_t* (*)(uint64_t, const uint64_t*, unsigned);
Callback dispatch;
}

VH_API void simulate(uint32_t build, Callback call, uint64_t absent) {
    version = build;
    dispatch = call;
    unavailable = absent;
}
VH_API uint32_t getGameVersion() { return version; }
VH_API void* getGameBase() { return nullptr; }
VH_API BOOL nativeExists(uint64_t id) { return id != unavailable; }
VH_API void nativeInit(uint64_t id) {
    assert(nativeExists(id));
    current = id;
    count = 0;
}
VH_API void nativePush64(uint64_t value) {
    assert(count < 8);
    args[count++] = value;
}
VH_API uint64_t* nativeCall() { return dispatch(current, args, count); }
