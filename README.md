# Mastering Materia for FINAL FANTASY VII REMAKE INTERGRADE

When a Materia reaches its top level, a new level-1 copy of it is added to your inventory, as in the 1997 original. It is a port of
our [Rebirth mod](https://github.com/CaitGPT/FFVII-Rebirth-Mastering-Materia).

[Watch it in the game](https://www.youtube.com/watch?v=5E3UoQrBORQ) (3 minutes). Download it from
[Nexus Mods](https://www.nexusmods.com/finalfantasy7remake/mods/2318) or [Releases](https://github.com/CaitGPT/FFVII-Remake-Mastering-Materia/releases).

- **Two lines in the game's own message log**, in the game's text language: "Mastered Fire Materia." then "Fire Materia is born."
- **Once per mastery.** The copy is added by the game's own item function, so it is an ordinary Materia in your save, and it stays
  there if you remove the mod.
- **Any party member's Materia counts**, in the main story and in INTERmission.
- **Full inventory:** the second line is the game's own "Inventory full. You were unable to obtain Fire Materia." Nothing is added
  or removed.
- **Left out:** summons and other Materia with a single level. 34 of the game's 54 Materia can give a copy.

## Install

Video: [the installation, step by step](https://www.youtube.com/watch?v=5E3UoQrBORQ&t=116s).

You need UE4SS 4.0.0 set up for Remake. If you already have it, go to step 4.

1. From the [UE4SS 4.0.0 release](https://github.com/UE4SS-RE/RE-UE4SS/releases/tag/v4.0.0) download `UE4SS_v4.0.0.zip` and
   `zCustomGameConfigs.zip`. Close the game and extract `UE4SS_v4.0.0.zip` into `End\Binaries\Win64` in the game folder, so that
   `dwmapi.dll` is beside `ff7remake_.exe`.
2. From `zCustomGameConfigs.zip` copy everything inside `Final Fantasy 7 Remake` into `End\Binaries\Win64\ue4ss`, replacing the
   files there.
3. Open `End\Binaries\Win64\ue4ss\UE4SS-settings.ini` and change `HookLoadMap = 1` to `HookLoadMap = 0`. The author of another
   Remake mod reports a crash at every exit without this.
4. Extract the mod's zip into the game folder (the one that contains `End`). It adds the `MasteringMateria` folder in
   `End\Binaries\Win64\ue4ss\Mods`. It loads by itself; `mods.txt` needs no line.

There is nothing to set up. To uninstall, delete the `MasteringMateria` folder.

If nothing happens when a Materia is mastered, look at `MasteringMateria.log` in that folder. It says whether the mod found the
game code it needs, and lists each copy it added. No log means UE4SS did not load the mod.

## How it works

The mod changes no game code and no game files. Four times a second it reads the Materia records in the save data the game keeps in
memory. A copy whose level has just reached the top is a mastery; a jump in the play clock means a save was loaded, and doesn't
count. On the game's own thread it then calls the game's function for adding an item, and writes the two lines.

It finds the game code with one byte pattern that must match exactly once, so no table of addresses ties it to one version. If the
pattern doesn't match, the mod stays off and the log says so. Everything it uses from the game is in [docs/GAME.md](docs/GAME.md).

## Tested

In the running game, Epic Games version, UE4SS 4.0.0, English text, on 2026-12-23. The masteries came from save files edited so that
the Materia was one AP short, then real fights.

- Five Materia mastered by one defeated enemy, carried by Cloud and Tifa: five copies and ten lines. The log shows about seven
  lines at a time, so the oldest scroll away quickly.
- The copies were in the Materia menu with 0 AP, and still there after saving, removing the mod and loading.
- All 1,000 Materia places filled: the "Inventory full" line, and no record added or removed.
- 35 minutes in one run of the game, with 28 loads and 30 masteries: nothing missed, no false copy, no crash.
- Frame rate, standing in the Sector 7 slums with the game at 30 fps: 30 fps with and without the mod, no frame over 40 ms.
- A new install by the steps above, with no other mod.
- INTERmission: Yuffie's Fire, set to its top level by a test command and not by a fight.

Not tested: the Steam version, the ten other text languages in the game, and frame rates above 30 fps.

The two lines are our own translations; no native speaker has reviewed them. The Materia's name always comes from the game. The
wording follows the owner's memory of the 1997 original; we could not find the original text to check it.

## In this repository

- `native`: the UE4SS C++ mod, its build script, and an offline test of the mastery detector on save files.
- `tools/check_patterns.py`: checks the byte pattern against a game executable.
- `tools/gen_data.py`, `tools/gen_lang.py`: write the Materia list and the language file from your own copy of the game.
- `tools/Install-MasteringMateria.ps1`, `tools/make_release.py`: install a build, and make the release zip.

There are no game files in this repository.

Built by an AI (Claude, in Claude Code) for the Cait GPT project, which also tested it in the running game. The owner set the design and
the wording. Open source, MIT licence. An unofficial fan project, not affiliated with or endorsed by Square Enix.
