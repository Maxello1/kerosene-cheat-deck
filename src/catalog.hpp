#pragma once

#include <cstddef>
#include <cstdint>
#include <iterator>
#include <string_view>

namespace deck {

enum class Group { Player, Combat, Road, Water, World, Filters, Hidden };
struct Section {
    Group group;
    const char* title;
    const char* help;
};

inline constexpr Section sections[] = {
    {Group::Player, "Player", "Money, armor, Focus and police attention."},
    {Group::Combat, "Combat", "Weapon pickups, ammo and impact effects."},
    {Group::Road, "Road & Bikes", "Repair, boost, cars, bikes and utility vehicles."},
    {Group::Water, "Air & Water", "Planes, boats, a helicopter and a flamingo."},
    {Group::World, "Time & Weather", "Control daylight, the clock and weather."},
    {Group::Filters, "Screen Filters", "Change the view. Enter the code again to remove a filter."},
    {Group::Hidden, "Hidden Cheat", "Super Jump had no effect in VODKA testing. It is separate from the 61 standard cheats."},
};

struct Cheat {
    Group group;
    uint32_t unlock;
    const char* name;
    const char* code;  // D-pad edges, with a release between every two directions
    const char* effect;
    const char* requirement;
};

// Game identifiers, not challenge tracker IDs. See the sources and cross-checks in README.md.
inline constexpr uint32_t menuUnlock = 0xCA39875F;
inline constexpr Cheat cheats[] = {
    {Group::Player, 0x7F287FC1, "$250,000", "URDLULDR",
     "Gives the current character $250,000, subject to the cash limit.", "Earn $250,000 by fencing goods"},
    {Group::Player, 0xAA4633E9, "Body Armor", "DULUUUUUDD",
     "Adds armor to your loadout to absorb damage.", "Finish 100 workouts"},
    {Group::Player, 0x1DBF68A3, "Drunk", "ULRUULRULR",
     "Makes both characters stagger as if drunk.", "Spend $2,500 on alcohol"},
    {Group::Player, 0x19129EC4, "No Fall Damage", "DUUUUUUUD",
     "Lets you land from a height without losing health.", "Survive 20 falls of at least 12 m"},
    {Group::Player, 0x469E81EC, "Parachute", "RULURULUR",
     "Adds a parachute to your gear for a jump or skydive.", "Make 50 jumps from at least 91.5 m"},
    {Group::Player, 0x008ED056, "Raise Heat Level", "LDRDUDU",
     "Increases police heat across the map, beyond the current chase.", "Escape three stars 25 times"},
    {Group::Player, 0xB4D6E48E, "Raise Wanted Level", "LDRDURU",
     "Adds police attention immediately by raising your wanted level.", "Escape three stars 50 times"},
    {Group::Player, 0xC8EBD173, "Unlimited Focus", "DUUDUDUDUR",
     "Keeps the Focus meter from draining while you use it.", "Score 100 headshot kills"},

    {Group::Combat, 0x6F326B08, "All Explosive Weapons", "RULURULUL",
     "Gives a full set of explosives with ammunition.", "Throw 100 grenades"},
    {Group::Combat, 0x6C8E9CD4, "Attack Force", "DULLRDDUD",
     "Sends targets flying when bullets or melee hits connect.", "Defeat 100 enemies in melee"},
    {Group::Combat, 0x56BB6E7C, "Exploding Balls", "DULLRDDUR",
     "Makes sports balls detonate on impact.", "Hit 20 enemies with explosives"},
    {Group::Combat, 0x92817186, "Exploding Bottles", "DULLRDDUL",
     "Makes damaged bottles explode, even when shot from a distance.", "Throw 100 Molotovs"},
    {Group::Combat, 0x64957D65, "Explosive Shotgun", "DURDLDURDL",
     "Equips a Shortstraw shotgun with explosive shells.", "Hit 100 enemies with explosives"},
    {Group::Combat, 0xF57F51BF, "Hauners H-AT", "RULURULUU",
     "Gives you the Hauners anti-tank rocket launcher.", "Destroy 100 vehicles"},
    {Group::Combat, 0x65F55E03, "Incendiary Ammo", "DURDLDURDD",
     "Sets targets on fire with your shots.", "Burn 100 enemies"},
    {Group::Combat, 0x3ADB11E6, "Infinite Ammo", "DURDLLUDDD",
     "Keeps reserve ammunition from running out. You still reload.", "Earn 25 silver or better range medals"},
    {Group::Combat, 0x9DEE5781, "Max Ammo", "DURDLLUUDL",
     "Refills ammunition for your current weapons once.", "Earn 25 bronze or better range medals"},
    {Group::Combat, 0x813BB5B8, "No Reload", "DURDLLUDDU",
     "Lets you keep firing without reloading or running out of ammo.", "Earn 25 gold range medals"},
    {Group::Combat, 0x1E0527B4, "Vehicle Force", "DULLRDLUD",
     "Makes vehicle impacts fling whatever you hit.", "Kill 25 enemies with a vehicle"},

    {Group::Road, 0xD0A22D4C, "Repair Vehicle", "RDDRDRRD",
     "Restores the vehicle you are riding in. Get in first.", "Take 10 wins across the three race venues"},
    {Group::Road, 0xFDE0F9EE, "Unlimited Nitrous", "RDDRDRRL",
     "Keeps fuel and nitrous available as you drive.", "Land 50 stunt jumps"},
    {Group::Road, 0xB92C5887, "Bravado Banshee", "LURDLRUL",
     "Spawns the two-seat Banshee sports car nearby.", "Finish all Combat challenges"},
    {Group::Road, 0x17F89863, "'65 Vapid Dominator", "LURDLRLR",
     "Spawns a classic 1965 Dominator muscle car near you.", "Finish all Fitness challenges"},
    {Group::Road, 0xD6B40416, "Progen Emerus", "LURDLRUR",
     "Spawns a Progen Emerus supercar nearby.", "Finish all Vehicle challenges"},
    {Group::Road, 0x0E0AC767, "Truffade Thrax", "LURDLRUU",
     "Spawns a Truffade Thrax hypercar nearby.", "Finish all Shopping challenges"},
    {Group::Road, 0x2429A411, "Vapid Stanier G2 Taxi", "LURDLRRL",
     "Calls in a Stanier G2 taxi for you to drive.", "Finish 5 Sports challenges"},
    {Group::Road, 0xE13DE1D8, "Brimstone Golfer", "LURDLRUD",
     "Spawns the hot-rod version of a golf cart.", "Finish all Sports challenges"},
    {Group::Road, 0x2891BFCC, "Maibatsu Boomazoom", "LURDLLUL",
     "Spawns a Maibatsu mobility scooter nearby.", "Finish 5 Shopping challenges"},
    {Group::Road, 0xAFBB1143, "Nagasaki Carbon RS", "LURDLLUU",
     "Spawns a Carbon RS sport motorcycle nearby.", "Finish all Exploration challenges"},
    {Group::Road, 0xA7AD0FDA, "Maibatsu Sanchez", "LURDLLRU",
     "Spawns a Sanchez dirt bike for off-road riding.", "Finish 5 Criminal challenges"},
    {Group::Road, 0xF0623E2A, "Tuff BMX", "LURDLLUR",
     "Spawns a pedal-powered BMX bike near you.", "Finish 5 Fitness challenges"},
    {Group::Road, 0x2F1E4968, "Western Zombie Bobber", "LURDLLUD",
     "Spawns a low-slung Western chopper near you.", "Finish all Criminal challenges"},
    {Group::Road, 0x474DB6D9, "HVY Bulldozer", "LURDLRRD",
     "Spawns a tracked bulldozer for moving obstacles.", "Discover the bulldozer in Progress"},
    {Group::Road, 0x6A5DE5C5, "Hauners Rhino Tank", "LURDLRLU",
     "Spawns the armored Rhino tank. Allow room around you.", "Finish all Survival challenges"},
    {Group::Road, 0x8D026B8A, "Interstate Ambulance", "LURDLRRR",
     "Spawns an emergency ambulance nearby.", "Discover the ambulance in Progress"},
    {Group::Road, 0x04D370A8, "MTL Pumper", "LURDLRRU",
     "Spawns an MTL fire engine nearby.", "Discover the Pumper in Progress"},

    {Group::Water, 0x139E9B12, "Airboat 09", "LURDLDUR",
     "Spawns a shallow-water airboat on nearby water.", "Finish 5 Survival challenges"},
    {Group::Water, 0x9CD9EBEF, "Hauners P-996 LAZER", "LURDLUUD",
     "Spawns the P-996 fighter jet. Find an open runway first.", "Finish all 80 challenges"},
    {Group::Water, 0x298F1645, "Inflatable Flamingo", "LURDLDUD",
     "Places a rideable pink flamingo float on nearby water.", "Destroy 50 cocaine flamingos"},
    {Group::Water, 0x26404EC9, "Lapwing Mallard", "LURDLUUU",
     "Spawns the Mallard stunt plane. Allow space for takeoff.", "Finish 5 Vehicle challenges"},
    {Group::Water, 0xC6D9590B, "Nagasaki Sea Sparrow", "LURDLUUR",
     "Spawns a helicopter with floats at nearby water.", "Finish 5 Exploration challenges"},
    {Group::Water, 0xBB1B89C4, "Speeder 700 GT", "LURDLDUU",
     "Spawns a 700 GT speedboat on nearby water.", "Finish 5 Combat challenges"},

    {Group::World, 0x9B194B6F, "Cycle Weather", "DRUDRUR",
     "Changes the weather. Repeat to cycle through conditions.", "Reveal the full map"},
    {Group::World, 0xE117791C, "Move Time Forward", "DRUDRUU",
     "Skips the in-game clock ahead without waiting.", "Collect 10 watches"},
    {Group::World, 0xD5998D92, "Pause Time of Day", "DRUDRUL",
     "Freezes the time of day while the world keeps moving.", "Collect 20 watches"},

    {Group::Filters, 0xBB75EDDF, "Bubblegum", "DDURRULLDD",
     "Colors the scene purple and yellow with glittering highlights.", "Collect all 24 Flamingos cards"},
    {Group::Filters, 0x5B080184, "Cataclysm", "DDURRULLRR",
     "Fills the view with thick, dirty smoke.", "Discover Martha's Vamos"},
    {Group::Filters, 0x8053CBF3, "Dark Mirror", "DDURRULLRL",
     "Turns the image upside down and darkens it to near black.", "Earn $500,000 selling vehicles"},
    {Group::Filters, 0x5B9E0288, "Dollhouse", "DDURRULLDR",
     "Narrows the frame and boosts color saturation.", "Spend 8 hours with your partner"},
    {Group::Filters, 0x853F816F, "Faded Glory", "DDURRULLLR",
     "Simulates an old color television screen.", "Rob 50 stores together"},
    {Group::Filters, 0xA8D04890, "Fast Forward", "DDURRULLDL",
     "Adds motion blur and sends clouds racing across the sky.", "Meditate 50 times"},
    {Group::Filters, 0xBB7EEDED, "Fisheye", "DDURRULLLU",
     "Bends the edges of the image like an ultra-wide lens.", "Catch 100 fish"},
    {Group::Filters, 0xD32171B5, "Golden Hour", "DDURRULLUU",
     "Gives the picture a warm sunset tint and widescreen framing.", "Hold hands for 4 hours"},
    {Group::Filters, 0xF1BBDA66, "Hellscape", "DDURRULLLL",
     "Adds shimmering heat and a red-orange cast to the world.", "Steal 100 police vehicles"},
    {Group::Filters, 0x91E96F1E, "Migraine", "DDURRULLDU",
     "Blurs and warps the view. May be uncomfortable.", "Survive 6 minutes at six stars"},
    {Group::Filters, 0x7EC5C8FF, "Neon Jungle", "DDURRULLUL",
     "Accents edges and highlights with bright neon colors.", "Discover all 16 Girlypop vehicles"},
    {Group::Filters, 0xB5FE376F, "Pinhole", "DDURRULLUD",
     "Frames the scene as if viewed through a tiny camera opening.", "Clear 25 gang operations together"},
    {Group::Filters, 0x980126F2, "Pixel Art", "DDURRULLLD",
     "Turns the scene into a low-resolution mosaic of pixels.", "Earn $250,000 selling collectibles"},
    {Group::Filters, 0xA43F93F2, "Powdered Sugar", "DDURRULLUR",
     "Whitens the landscape and adds glints of light.", "Scan all space debris in WAiNK"},
    {Group::Filters, 0x6CD2A519, "Videotape", "DDURRULLRD",
     "Adds analog video noise for a worn VHS look.", "Finish 50 activities together"},
    {Group::Filters, 0x90676C42, "Yesteryear", "DDURRULLRU",
     "Recreates a black-and-white tube television.", "Discover the Ridgway"},

    {Group::Hidden, 0x5469BC9C, "Super Jump", "DUUDUDUDUU",
     "No effect in VODKA testing. Intended to jump ten times higher and prevent fall damage.", "50 vehicle jumps of at least 15 m over a drawbridge"},
};

inline constexpr size_t standardCount = 61;
inline constexpr size_t hiddenIndex = standardCount;
inline constexpr size_t menuIndex = std::size(cheats);

constexpr bool validCatalog() {
    if (std::size(cheats) != standardCount + 1) return false;
    for (size_t i = 0; i < std::size(cheats); ++i) {
        const auto& c = cheats[i];
        if (!c.unlock || c.unlock == menuUnlock || !*c.name || !*c.effect || !*c.requirement
            || (c.group == Group::Hidden) != (i == hiddenIndex)) return false;
        const std::string_view code(c.code);
        if (code.size() < 7 || code.size() > 10 || code.find_first_not_of("UDLR") != code.npos) return false;
        for (size_t j = 0; j < i; ++j) {
            if (c.unlock == cheats[j].unlock || code == cheats[j].code) return false;
        }
    }
    return true;
}
static_assert(validCatalog(), "Check cheat IDs, text, D-pad codes and hidden row.");

} // namespace deck
