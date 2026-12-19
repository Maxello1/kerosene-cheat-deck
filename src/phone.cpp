#include "phone.hpp"
#include "unlocks.hpp"
#include "nativecaller.h"

namespace deck {
namespace {
constexpr uint64_t playerPed = 0x6471F11FF69D8A77, exists = 0xD1F0E9882BD42914;
constexpr uint64_t dead = 0x18AFB44582A4E077, character = 0xC2AFEF69CD5E1C47;
constexpr uint64_t characterKey = 0xE14D40F7F7B2B95D, phoneTask = 0x7D0DA88AD501AD08;
constexpr uint64_t setNext = 0x045C4FA1175DA798, wanted = 0xF6740262543ACD06;
constexpr uint32_t raiseWanted = 0xB4D6E48E;

// GTA's input action hashes. The phone uses the game menu actions, including TAB_LEFT /
// TAB_RIGHT for the shoulders. The on-screen hint calls the same buttons wheel and cover.
constexpr uint32_t up = 0x911CB09E, down = 0x4403F97F, left = 0xAD7FCC5B, right = 0x65F9EC5B;
constexpr uint32_t tabLeft = 0xCBD5B26E, tabRight = 0x110AD1D2;
constexpr uint32_t wheel = 0xAC4BD4F1, cover = 0xDE794E3E, phone = 0x4CF871D0;

uint32_t direction(char button) {
    switch (button) {
    case 'U': return up;
    case 'D': return down;
    case 'L': return left;
    case 'R': return right;
    default: return 0;
    }
}

bool press(uint32_t action, int group = 0) {
    return action && vh::invoke<bool>(setNext, group, action, 1.0f);
}

bool menuButton(uint32_t action) {
    // The local gameplay and frontend input groups can be backed by different pads.
    const bool game = press(action);
    return press(action, 2) || game;
}

bool shoulders(bool both) {
    const bool lb = menuButton(tabLeft);
    if (!press(wheel) && !lb) return false;
    if (!both) return true;
    const bool rb = menuButton(tabRight);
    return press(cover) || rb;
}

bool hasPhone(Ped ped) { return vh::invoke<bool>(phoneTask, ped, FALSE); }

} // namespace

const char* storyPlayer(Ped& player) {
    if (getGameVersion() != xbox1021) return "Requires Xbox game build 1.0.2.1.";
    for (auto id : {playerPed, exists, dead, character, characterKey})
        if (!nativeExists(id)) return "Player natives unavailable. Check ViceHook.";
    player = vh::invoke<Ped>(playerPed);
    if (!player.valid() || !vh::invoke<bool>(exists, player) || vh::invoke<bool>(dead, player))
        return "Load a story save and enter free roam first.";
    const Entity person = vh::invoke<Entity>(character, player);
    const uint32_t key = person.valid() ? vh::invoke<uint32_t>(characterKey, person) : 0;
    if (key != 0x072B3FF4 && key != 0xD058819F) return "Switch back to Jason or Lucia first.";
    return nullptr;
}

void Phone::advance(Step next) {
    state = next;
    elapsed = 0;
}

const char* Phone::begin(const Cheat& choice, Ped player) {
    if (!nativeExists(phoneTask) || !nativeExists(setNext)) return "Phone controls unavailable. Use the manual code.";
    *this = {};
    cheat = &choice;
    ped = player;
    if (choice.unlock == raiseWanted && nativeExists(wanted)) wantedBefore = vh::invoke<int>(wanted, ped);
    advance(hasPhone(ped) ? Step::Settle : Step::Open);
    return nullptr;
}

const char* Phone::step(double dt) {
    // Advance at most one edge per tick, including two identical directions in succession.
    if (!cheat || ++ticks > 1200 || dt > 1.0) return "Input timed out. Select the cheat to retry.";
    if (vh::invoke<Ped>(playerPed) != ped || !vh::invoke<bool>(exists, ped) || vh::invoke<bool>(dead, ped))
        return "Stopped because the player changed.";
    elapsed += dt > 0 ? dt : 1.0 / 60.0;
    constexpr double tap = 0.050;
    constexpr auto refused = "Game refused phone input. Use the manual code.";
    constexpr auto sent = "Code sent. Check the game for the effect.";

    if (state == Step::Result) {
        if (wantedBefore >= 0 && vh::invoke<int>(wanted, ped) > wantedBefore) return "Wanted level increased.";
        return elapsed >= 0.6 ? sent : nullptr;
    }
    const bool open = hasPhone(ped);
    if (state == Step::Open || state == Step::Wait) {
        if (open) advance(Step::Settle);
        else if (state == Step::Open) {
            const bool dpad = menuButton(up);
            if (!press(phone) && !dpad) return refused;
            if (elapsed >= tap) advance(Step::Wait);
        } else if (elapsed > 3.0) return "Open the phone in free roam and select the cheat again.";
        return nullptr;
    }

    // Never enter bumper or D-pad sequences into normal gameplay. A phone closing on
    // the last edge is allowed. A one-frame native automatically releases on a stop.
    if (!open) return sentLast ? sent : "Phone closed. Entry stopped.";
    if (state == Step::Settle) {
        if (elapsed >= 0.35) advance(Step::Left);
        return nullptr;
    }
    if (!shoulders(state != Step::Left)) return refused;
    switch (state) {
    case Step::Left:
        if (elapsed >= 0.08) advance(Step::Both);
        break;
    case Step::Both:
        if (elapsed >= 0.16) advance(Step::Press);
        break;
    case Step::Press:
        if (!menuButton(direction(cheat->code[cursor]))) return refused;
        sentLast = !cheat->code[cursor + 1];
        if (elapsed >= tap) advance(Step::Release);
        break;
    case Step::Release:
        if (elapsed >= tap) {
            if (cheat->code[++cursor]) advance(Step::Press);
            else if (wantedBefore >= 0) advance(Step::Result);
            else return sent;
        }
        break;
    default: break;
    }
    return nullptr;
}

} // namespace deck
