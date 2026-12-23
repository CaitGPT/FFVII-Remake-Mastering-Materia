# What Mastering Materia needs from FINAL FANTASY VII REMAKE INTERGRADE

Read from the Epic executable (`ff7remake_.exe`, UE 4.18), the game's Materia table and text, and 100 downloaded saves,
on 2026-12-22; confirmed by the first game test on 2026-12-23 where noted. Addresses are offsets from the image base for this build only;
the mod finds them by one code pattern (`native/src/sites.hpp`, checked by `tools/check_patterns.py`).

## Save object and block

| What | Where (Epic build) | How the mod gets it |
| --- | --- | --- |
| Save object (`0xB6DF0` bytes), created lazily by the game | global `+0x57E06E8` | read from the reward function's code |
| Save block (= the save file from offset `0x10`) | object `+0x880` | constant; the game's Materia add uses it |
| Inventory | `*(object + 0xB6D90)` | read from the reward function's code |
| Materia manager | `*(object + 0xB6D98)` | not used |

Inside the block:

| What | Where |
| --- | --- |
| Play time, whole seconds, int64 | `+0x2A0` (rises through a 37-save chapter set) |
| Materia record `i` (0-999), 32 bytes | `+0x1830 + i*0x20` |
| ... level, owner (9 = nobody), obtained | `+0`, `+1`, `+2` (bytes) |
| ... item UniqueID (0 = free record), AP | `+4`, `+8` (int32) |
| ... time obtained, acquisition serial | `+0x10` (int64), `+0x18` (int32, the highest + 1 for each new copy) |
| "New Materia arrive at their top level" | byte `+0x397` (0 in all 101 saves; the add reads it) |

## Functions

| Function (Epic) | What it does |
| --- | --- |
| `B07810(const FName* key, int32 count)` | the reward list's item case: AddItemNum, then a game event (kind 7) |
| `B235C0` AddItemNum`(inventory, const FName* key, int32 count)` | the generic add. Category 12 (Materia): `B32420` once per copy, then the inventory's refresh |
| `B32420(materiaMgr, int32 item, int32 level, int32 ap, bool)` | first record with item 0 gets level (or LvMax when `+0x397` is set), owner 9, obtained 1, AP, time, serial. **No free record: returns 0 and writes nothing** (Rebirth removes an unequipped Materia instead) |
| `94D7B0()` | the save object accessor (creates it if missing; the mod reads the global instead) |

The `FEndDataBaseInventory::AddItemNum` log strings are in the exe but no code refers to them (compiled-out logs).

## Materia table

54 rows. `LvMax` > 1 for 34; every Summon (Category 4) has `LvMax` 1, so Summons never give birth. No `LevelUpType`
column (Rebirth has one). `ExpNextLv_Array` holds the AP per level.

## Text

The same 11 languages as Rebirth (`us jp fr de it es mx br cn tw kr`). Materia names follow Rebirth's rule (English,
Spanish, Mexican Spanish and Portuguese names include "Materia"). `$level_sys_treasure_not_get_materia` exists; in
several languages it is two or three lines, so the mod puts it on one line in the log.

`EndMenuAPI` has `GetString`, `GetItemMessageLogIconKind` and `AddMessageLog_AnyThread`, as in Rebirth. Remake has no
`EEndMenuLogOptionFlags` (Rebirth's "inventory full" option). `AddMessageLog_AnyThread` takes Icon (enum, +0), Message
(FString, +8) and Effect (enum, +0x18). `EEndMenuIconKind::Materia` is 9; the icon comes from `GetItemMessageLogIconKind`.
Lines sent while the main menu is open are held and shown when it closes. The log wraps long lines itself.

## Confirmed in the game (Epic, UE4SS 4.0.0, 2026-12-23)

- UE4SS 4.0.0 loads a C++ mod from `ue4ss\Mods\<Mod>\dlls\main.dll` with an empty `enabled.txt`; its `ProcessEvent` pre-hook
  sees `ReceiveTick` and `BlueprintModifyCamera`. The process's first thread is the game thread.
- A copy added through AddItemNum shows in the Materia menu, can be equipped, and survives a save and reload.
- AP is given per defeated enemy, during the fight, so a Materia can master mid-fight. The game then logs
  "X improved!" itself, before the mod's lines.
- INTERmission uses the same save block and records. At the title there are 0 records.
- With all 1,000 records in use, the refusal is shown and the saved records are unchanged.
- Several Materia can master on one defeated enemy. The log shows about seven lines at a time.
- The text language follows the Epic launcher (`-epiclocale`); the Language page in the game's Options changes voices only.

## Open questions

1. The Steam executable (not on the build PC): run `tools/check_patterns.py` on it.
2. The cost of the hook above 30 fps. At the 30 fps limit there is none to see: 1,800 frames in 60 s with and without the mod, longest
   36 ms and 34 ms.
