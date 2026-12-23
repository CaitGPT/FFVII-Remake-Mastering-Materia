// Mastering Materia (Remake): the game code it uses, found in the running game by one byte pattern that must match
// exactly once in .text. No address table: displacements, offsets and call targets are ?? in the pattern and are read
// from the matched code. If the pattern matches nowhere or more than once, nothing is called and the mod stays off,
// saying why in MasteringMateria.log. tools/check_patterns.py checks it offline against a game executable.
//
// The pattern is the game's "add an item reward" function (the reward list's item case; docs/GAME.md). Its code gives:
//   - the global that holds the save object (the save block is at +0x880), read here without calling the game's
//     accessor, which would create the object if it were missing;
//   - the offset of the inventory inside that object;
//   - the inventory's AddItemNum(inventory, const FName* key, int32 count): the add that rewards, chests and shops end
//     in. For a Materia it fills the first free record of the 1,000 (level 1, AP 0, nobody, obtained) and does nothing
//     when none is free: unlike Rebirth's, it never removes a Materia to make room.
#pragma once

#include <Windows.h>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <string>

#include "scan.hpp"

namespace MasteringMateria::Sites
{
    // 48 89 5C 24 08 ...      the function's start
    // 48 8B 05 <save>         mov rax, [save object]          (+0x0F, disp at +0x12)
    // ... the game's lazy creation of the object (BA <size> at +0x40), then 48 89 05 <save> at +0x5A (the same global)
    // 48 8B 88 <inventory>    mov rcx, [rax + inventory]      (+0x61, imm at +0x64)
    // 44 8B C7 48 8B D3 E8 <AddItemNum>                       (call at +0x6E)
    constexpr const char* RewardItem =
        "48 89 5C 24 08 48 89 74 24 10 57 48 83 EC 40 48 8B 05 ?? ?? ?? ?? 33 F6 8B FA 48 8B D9 48 85 C0 75 ?? "
        "48 8B 0D ?? ?? ?? ?? 48 85 C9 75 ?? E8 ?? ?? ?? ?? 48 8B 0D ?? ?? ?? ?? 48 8B 01 45 33 C0 BA ?? ?? ?? ?? "
        "FF 50 10 48 85 C0 74 ?? 48 8B C8 E8 ?? ?? ?? ?? EB ?? 48 8B C6 48 89 05 ?? ?? ?? ?? 48 8B 88 ?? ?? ?? ?? "
        "44 8B C7 48 8B D3 E8 ?? ?? ?? ?? E8 ?? ?? ?? ?? 48 89 74 24 30 48 89 74 24 38 40 38 70 08 75 ?? "
        "4C 8D 4C 24 30 89 74 24 20 4C 8B C3 BA 07 00 00 00";
    constexpr size_t SaveLoad = 0x0F, ObjectSize = 0x40, SaveStore = 0x5A, Inventory = 0x61, AddCall = 0x6E;
    constexpr size_t BlockInObject = 0x880;   // the save block (= the save file from offset 0x10)

    inline uintptr_t base = 0, at = 0;
    inline uintptr_t save_global = 0, add_item_num = 0;
    inline uint32_t inventory_offset = 0, object_size = 0;
    inline bool ready = false;
    inline std::string build = "unchecked";

    inline int32_t Rel(uintptr_t p) { int32_t v; memcpy(&v, reinterpret_cast<const void*>(p), 4); return v; }
    inline uint32_t U32(uintptr_t p) { uint32_t v; memcpy(&v, reinterpret_cast<const void*>(p), 4); return v; }

    inline uintptr_t Find(const char* pattern, int* count)
    {
        __try { return Scan::UniqueInText(base, pattern, count); } __except (1) { *count = -1; return 0; }
    }
    // Empty when the pattern matched once and its parts agree; otherwise why the mod stays off.
    inline std::string Check()
    {
        base = reinterpret_cast<uintptr_t>(GetModuleHandleW(nullptr));
        int count = 0;
        const uintptr_t rva = Find(RewardItem, &count);
        if (!rva)
            return std::string("the game's item reward code ") + (count > 1 ? "matched more than once" : count < 0 ? "could not be scanned" : "was not found") +
                   " in this game build; Mastering Materia stays off";
        at = base + rva;
        const uintptr_t loaded = at + SaveLoad + 7 + Rel(at + SaveLoad + 3);
        const uintptr_t stored = at + SaveStore + 7 + Rel(at + SaveStore + 3);
        object_size = U32(at + ObjectSize + 1);
        inventory_offset = U32(at + Inventory + 3);
        add_item_num = at + AddCall + 5 + Rel(at + AddCall + 1);
        char line[200];
        std::snprintf(line, sizeof(line), "reward +0x%llx, save object global +0x%llx (size 0x%x), inventory +0x%x, AddItemNum +0x%llx",
                      (unsigned long long)rva, (unsigned long long)(loaded - base), object_size, inventory_offset,
                      (unsigned long long)(add_item_num - base));
        build = line;
        if (loaded != stored) return "the save object global read and written by the reward code differ; Mastering Materia stays off";
        if (object_size <= BlockInObject + 0x50000 || inventory_offset >= object_size)
            return "the save object's size or inventory offset is not as expected; Mastering Materia stays off";
        save_global = loaded;
        ready = true;
        return {};
    }
    inline const std::string& Build() { return build; }

    // The save object, or null before the game made it. Never creates it.
    inline uint8_t* Object()
    {
        if (!ready) return nullptr;
        __try { return *reinterpret_cast<uint8_t**>(save_global); } __except (1) { return nullptr; }
    }
    // The save block (layout in detector.hpp), or null.
    inline uint8_t* Save()
    {
        uint8_t* o = Object();
        return o ? o + BlockInObject : nullptr;
    }

    using AddItemNumFn = void(__fastcall*)(void* inventory, const void* key, int32_t count);
    // Game thread only.
    inline bool AddItem(const void* fname, int32_t count)
    {
        uint8_t* o = Object();
        if (!o) return false;
        __try {
            void* inventory = *reinterpret_cast<void**>(o + inventory_offset);
            if (!inventory) return false;
            reinterpret_cast<AddItemNumFn>(add_item_num)(inventory, fname, count);
            return true;
        } __except (1) { return false; }
    }
}
