#pragma once

#include "unlocks.hpp"
#include <windows.h>
#include <cstring>

namespace deck::detail {

// Xbox 1.0.2.1 only. Check both ends of the lookup and the native's lock, manager and bit test.
// These are read-only instruction signatures. The only writes are the data bytes above.
constexpr uintptr_t lockRva = 0x4B40, releaseRva = 0x4D9DAB0, mutexRva = 0xAAD44E0;
constexpr uintptr_t managerRva = 0xA922F90, findRva = 0x93E950, checkRva = 0x1500390;

inline bool matchesImage(const uint8_t* base) {
    if (!base) return false;
    const auto* dos = reinterpret_cast<const IMAGE_DOS_HEADER*>(base);
    if (dos->e_magic != IMAGE_DOS_SIGNATURE || dos->e_lfanew < 0 || dos->e_lfanew > 0x1000) return false;
    const auto* pe = reinterpret_cast<const IMAGE_NT_HEADERS64*>(base + dos->e_lfanew);
    if (pe->Signature != IMAGE_NT_SIGNATURE || pe->FileHeader.Machine != IMAGE_FILE_MACHINE_AMD64
        || pe->FileHeader.TimeDateStamp != xbox1021 || pe->OptionalHeader.Magic != IMAGE_NT_OPTIONAL_HDR64_MAGIC
        || pe->OptionalHeader.SizeOfImage != 0xB06D000) return false;

    struct Signature { uintptr_t rva; const char* bytes; size_t length; };
    static constexpr Signature signatures[] = {
        {lockRva,    "\x41\x57\x41\x56\x56\x57\x55\x53\x48\x83\xEC\x28", 12},
        {releaseRva, "\x48\x8B\x01\xFF\x49\x10\x75\x2A\x49\xB8\x00\x00", 12},
        {0x44CB87F,  "\x48\x8D\x3D\x5A\x8C\x60\x06\x48\x89\xF9\xE8\xB2\x92\xB3\xFB", 15},
        {0x44CB896,  "\xE8\xF5\x4A\x03\xFD", 5},
        {checkRva,   "\x56\x57\x48\x83\xEC\x28\x48\x8B\x3D\xF3\x2B\x42\x09", 13},
        {0x15003BD,  "\x41\xB0\x02\x48\x83\xC4\x28\x5F\x5E\xE9\x55\xE5\x43\xFF", 14},
        {0x93E938,   "\x84\x18\xEB\x03\xF6\xC3\x06\x0F\x95", 9},
        {findRva,    "\x56\x57\x53\x48\x83\xEC\x20\x48\x8D\x71\x28\x48\x89\xCB\x89\xD7", 16},
        {0x93E9D8,   "\x48\xC1\xE1\x04\x48\x8B\x7C\x08\x08\xEB\x02", 11},
    };
    for (const auto& s : signatures) {
        if (std::memcmp(base + s.rva, s.bytes, s.length) != 0) return false;
    }
    return true;
}

} // namespace deck::detail
