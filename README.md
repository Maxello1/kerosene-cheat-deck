# Cheat Deck for Kerosene

Unlock GTA VI's story-mode cheat menu and **all 61 standard cheats** in one press, even before the credits. You can skip the usual challenges without changing your challenge progress. Search by name, effect or button sequence. Highlight a cheat for its description, then select it to have Cheat Deck enter the code on the in-game phone.

[**Download Cheat Deck v0.1.1**](https://github.com/Maxello1/kerosene-cheat-deck/releases/download/v0.1.1/CheatDeck-v0.1.1.zip) · [Release notes](https://github.com/Maxello1/kerosene-cheat-deck/releases/tag/v0.1.1) · [SHA-256](https://github.com/Maxello1/kerosene-cheat-deck/releases/download/v0.1.1/CheatDeck-v0.1.1.zip.sha256) · [All effects, codes and challenges](CHEATS.md)

> [!WARNING]
> **Use a separate manual save.** The early-access flag can reveal other post-story menus. Autosaves and manual saves may keep those changes. Using a cheat can disable saving and achievements for the session.

## Install

Requires Windows x64, GTA VI **Xbox Series 1.0.2.1** in offline story mode, and Kerosene with ViceHook. Built with [Kerosene 0.13.5-alpha](https://github.com/ACDevkit/Kerosene/releases/tag/v0.13.5-alpha) and its [add-on API 1.3](https://kerosene.gg/docs/addons/). The main menus support API 1.1 and newer.

1. Close the game. If you need Kerosene, install it with ViceHook first. For VODKA use the **larp** ZIP from the [Kerosene release](https://github.com/ACDevkit/Kerosene/releases/tag/v0.13.5-alpha).
2. Extract **CheatDeck-v0.1.1.zip**. Copy `mods/CheatDeck.asi` into the folder containing `Kerosene.asi` and `ViceHook.dll`. On VODKA or Larp, that is the emulator's `mods` folder. If updating, replace the previous `CheatDeck.asi`.
3. Load your spare save and enter free roam as Jason or Lucia.
4. Open Kerosene with **F4** on VODKA or Larp, or **RB + D-pad Left** on a controller. Choose **Addons → Cheat Deck → Unlock Menu + All Cheats**.
5. Check **Last Check** for `61/61`. Search for `tank`, highlight **Hauners Rhino Tank** and press **Enter** or **A** to send the code. Give the phone time to finish.

To uninstall, close the game and remove `CheatDeck.asi`. Removing the file leaves saved progress as it is.

## What gets skipped

**Unlock Menu + All Cheats** sets the shared early-access flag and each individual unlock bit. You can try it before the credits with no challenge progress. For example, the Rhino normally requires all Survival challenges and the LAZER requires all 80 challenges. The add-on asks for neither. It leaves challenge progress and mission completion alone.

The add-on verifies each bit with the game's unlock check. Free roam, a usable phone and the right situation for the effect still matter. Unlocking the full list can cause a brief pause.

## VODKA test results

The in-game test of v0.1.0 on VODKA with Kerosene 0.13.5-alpha showed **61/61** standard cheats unlocked. Cheat Deck finished 16 phone entries across eight different cheats. Individual effects still need checking in game. Version 0.1.1 keeps the same unlock and phone logic and updates the in-game help and installation guide.

**Known issue — Super Jump.** This extra [hidden cheat](CHEATS.md#hidden-cheat) had no effect in the VODKA test. `+ Jump` means its record was unlocked. It is separate from the 61 standard cheats.

## Run a cheat

Choose a category or **Search All Cheats**. Try `ammo`, `tank` or `neon`. Press **Enter** or **A** on a row and let the phone finish. Select the same row during entry to cancel. Once the code finishes, repeating a toggle normally switches that effect off. Rewards and vehicle spawns can be repeated.

| Option | What it does |
| --- | --- |
| **Unlock Menu + All Cheats** | Enables the shared menu flag, all 61 standard unlocks and Super Jump if its record exists. Challenge counters stay unchanged. |
| **Repeat Last Cheat** | Sends the previous selection again. On API 1.3 you can assign a key or controller combo under **Unlocks & Controls**. It starts unbound. |
| **Check Unlocks** | Reads the current menu flag, standard unlock count and hidden entry. Use this after loading a save. |
| **Unlock Menu Only** | Enables early menu access and leaves individual unlocks alone. |
| **Restore Unlocks** | Reverts the bits changed by this add-on during this session if the table and those values still match. Use this before changing saves or reloading plug-ins. |

**Restore Unlocks** cannot reverse an active effect, undo an on-disk save or lift session restrictions. Reload your untouched save for a clean start. If you have earned new unlocks or changed saves, use the spare save instead of relying on the restore snapshot.

### If the effect does not appear

- **Code sent** means the input sequence finished. Check GTA's own message or the effect before repeating it.
- Return to free roam, close other phone apps, open the phone home screen and try again. A cheat that repairs a vehicle needs you inside one. Boats need nearby water.
- For manual entry, close Kerosene, open the phone, hold **LB + RB** or **L1 + R1**, and tap the [D-pad sequence](CHEATS.md). Each letter means Up, Down, Left or Right.
- If the game layout is unrecognized, edits are disabled. Check the game build and `ViceHook.log`.

[Report a problem](https://github.com/Maxello1/kerosene-cheat-deck/issues/new) with the cheat name, emulator, game build, Kerosene version, **Last Check** result and what happened. Remove personal paths from any log snippets.

## Build and test

Install the Visual Studio x64 C++ build tools. From a developer shell in this repository, put the Kerosene source beside this folder or set `KEROSENE_SDK` to an existing checkout.

```bat
git clone --depth 1 --branch v0.13.5-alpha https://github.com/ACDevkit/Kerosene.git ..\Kerosene
build.cmd test
```

`build.cmd` builds only `build\CheatDeck.asi`. From PowerShell, `.\package.ps1` runs the tests, builds the ZIP and checks every packaged file against its source. The test DLL in `build\sim` is a stub. Keep it out of the game folder.

The test host loads the compiled ASI, checks the Workshop manifest, exercises API 1.1, 1.2 and 1.3, and records the button edges of every cheat at 20, 60 and 144 simulated FPS. Separate cases cover missing records, repeated unlocks, pre-existing progress, restore conflicts, rollback, search, cancellation, missing natives, phone timeouts and character changes. To check a local image's nine signatures without executing it, run `build\sim\tests.exe "path\to\game_scarlett_master.exe"` from the repository root.

The locked-story simulation runs the real menu callbacks with a synthetic unlock table. It starts before the story gate with every cheat locked, checks the menu-only action, unlocks everything, enters every available code and verifies an exact restore. It runs with both 61 and 62 records.

### How it works

The unlock action checks the game build and instruction signatures, resolves the requested story records under the game lock, compares their current states with the game's own check, and only sets the `0x02` unlock bit. It verifies changes and attempts rollback on a mismatch. The add-on never opens save files directly.

Selecting a cheat checks its unlock and the shared menu flag again. It uses ViceHook's `SET_CONTROL_VALUE_NEXT_FRAME` to open the phone, waits for the phone task and sends the shoulder and directional inputs. It stops if the phone disappears early, the player changes, or a request times out. There is no per-frame callback while idle. Search uses the compiled catalog and runs only when the query changes.

### Sources

- [Polygon](https://www.polygon.com/gta-6-cheat-codes-list-unlock/) lists the 61 standard cheats. [Leonidapedia](https://www.leonidapedia.wiki/cheats/) supplies the full button list, unlock conditions and hidden entry. [PC Gamer](https://www.pcgamer.com/games/grand-theft-auto/gta-6-cheats-list/) and [GTA BOOM](https://www.gtaboom.com/gta-6-cheats-9nd6) describe the story restrictions and phone controls.
- [EizoVoid's research](https://github.com/Eizovoid/GTA-VI-61-CheatCodes-Unlocker/blob/main/src/cheats.csv) maps the standard unlock IDs to codes. [Save Garage](https://github.com/NotHGM/save-garage/blob/main/engine/cheatdata.py) documents the shared marker and Super Jump ID. Those projects describe save data. Cheat Deck works on the running Xbox build.
- The [Kerosene SDK](https://github.com/ACDevkit/Kerosene/tree/v0.13.5-alpha/sdk/vicehook) and [ViceHook native table](https://github.com/0x000NULL/vicehook/blob/main/data/natives-1794606036.json) provide the game calls. No game assets or runtime dependencies are bundled.
