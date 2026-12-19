#pragma once

#include "catalog.hpp"
#include "main.h"

namespace deck {

// All controls are GTA actions for one game frame. No desktop keys, virtual devices or worker sleeps.
class Phone {
public:
    const char* begin(const Cheat& choice, Ped player);
    // Null while busy. A terminal message ends the sequence and removes the tick callback.
    const char* step(double dt);
    const Cheat* active() const { return cheat; }

private:
    enum class Step { Open, Wait, Settle, Left, Both, Press, Release, Result };
    const Cheat* cheat{};
    Ped ped{};
    Step state{};
    size_t cursor{};
    unsigned ticks{};
    double elapsed{};
    bool sentLast{};
    int wantedBefore{-1};

    void advance(Step next);
};

const char* storyPlayer(Ped& player);

} // namespace deck
