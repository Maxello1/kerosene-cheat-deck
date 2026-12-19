#include "image.hpp"
#include "main.h"

namespace deck {
namespace detail {
struct Directory {
    uint32_t capacity, used;
    void* buckets;
};

const char* access(Request request, History& history, Status& result) {
    if (getGameVersion() != xbox1021) return "Requires Xbox game build 1.0.2.1.";
    auto* const base = static_cast<uint8_t*>(getGameBase());
    using Lock = void (*)(void*);
    __try {
        if (!matchesImage(base)) return "Game layout not recognized. No changes made.";
        void* const mutex = base + mutexRva;
        reinterpret_cast<Lock>(base + lockRva)(mutex);
        __try {
            auto* const dir = *reinterpret_cast<Directory* const*>(base + managerRva);
            if (!dir || !dir->buckets || !dir->used || dir->used >= dir->capacity ||
                dir->capacity > (1u << 22) || (dir->capacity & (dir->capacity - 1)))
                return "Waiting for story data. Try again in free roam.";
            Table table{dir, dir->buckets, reinterpret_cast<decltype(Table::find)>(base + findRva),
                        reinterpret_cast<decltype(Table::check)>(base + checkRva)};
            return transact(table, request, history, result);
        } __finally {
            reinterpret_cast<Lock>(base + releaseRva)(mutex);
        }
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        return "Game data fault. Reload your spare save without saving.";
    }
}

} // namespace detail

const char* update(Request request, History& history, Status& result) {
    return detail::access(request, history, result);
}

} // namespace deck
