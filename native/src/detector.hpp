// Mastering Materia (Remake): which Materia copies were just mastered, from two reads of the save block's Materia
// records. No UE4SS or Windows dependency, so native/test/detector_test.cpp checks it offline on real save files.
//
// A copy counts as mastered between two reads when it is the same copy in both (same record, same item, same
// acquisition serial), its Materia can give birth (LvMax > 1: materia_data.hpp), and its level went from below LvMax to
// LvMax. A save load replaces the whole block, so a read is only compared with the one before it when the play-time
// clock moved forward by no more than the wall time between the reads (plus slack); otherwise the new read becomes the
// baseline and nothing is reported. A load of a later save of the same game, where a copy is already mastered, is
// therefore never mistaken for a mastery.
#pragma once

#include <array>
#include <cstdint>
#include <cstring>
#include <vector>

#include "materia_data.hpp"

namespace MasteringMateria
{
    // ---- Save block layout (docs/GAME.md; checked on 100 downloaded saves and in the game's own Materia add) ----
    // 1,000 records of 32 bytes. +0 level, +1 owner (9 = nobody), +2 obtained, +4 int32 item UniqueID (0 = free record),
    // +8 int32 AP, +0x10 int64 time obtained, +0x18 int32 acquisition serial (the game's add gives each new copy the
    // highest serial + 1; unique and above 0 in every used record seen).
    constexpr size_t MateriaRecords = 0x1830, MateriaSize = 32, LevelAt = 0, OwnerAt = 1, ItemAt = 4, ApAt = 8, SerialAt = 0x18;
    constexpr int MaxCopies = 1000;
    constexpr uint8_t NoOwner = 9;
    constexpr size_t PlayClockAt = 0x2A0;    // whole seconds of play, int64 (rises through a 37-save chapter set)
    constexpr size_t NewMateriaMaxedAt = 0x397;   // a byte the game's Materia add reads: when set, new copies arrive at
                                                  // their top level (0 in every save seen; no copy is born while set)
    constexpr size_t ReadSpan = NewMateriaMaxedAt + 1 > MateriaRecords + size_t(MaxCopies) * MateriaSize
                                    ? NewMateriaMaxedAt + 1 : MateriaRecords + size_t(MaxCopies) * MateriaSize;

    struct Copy { int32_t id; int32_t item; int32_t ap; uint8_t level; uint8_t owner; };   // id: the serial

    struct Read
    {
        std::array<Copy, MaxCopies> copies{};
        int64_t clock{};     // play-time seconds from the save block
        double wall{};       // our own monotonic seconds when read
        bool maxed{};        // NewMateriaMaxedAt set
        bool valid{};
    };

    inline int32_t I32(const uint8_t* b, size_t at) { int32_t v; std::memcpy(&v, b + at, 4); return v; }

    // Fills r from a copy of the save block's first ReadSpan bytes.
    inline void Decode(const uint8_t* block, double wall, Read& r)
    {
        for (int i = 0; i < MaxCopies; ++i) {
            const uint8_t* at = block + MateriaRecords + size_t(i) * MateriaSize;
            r.copies[i] = {I32(at, SerialAt), I32(at, ItemAt), I32(at, ApAt), at[LevelAt], at[OwnerAt]};
        }
        std::memcpy(&r.clock, block + PlayClockAt, sizeof(int64_t));
        r.maxed = block[NewMateriaMaxedAt] != 0;
        r.wall = wall;
        r.valid = true;
    }

    struct Mastery { int index; int32_t copy; int32_t item; uint8_t from; uint8_t to; uint8_t owner; };

    // Copies mastered between before and after; empty when the reads aren't comparable (see the file comment).
    // slack: seconds the play clock may run ahead of our wall clock between reads.
    inline std::vector<Mastery> Mastered(const Read& before, const Read& after, double slack = 3.0)
    {
        std::vector<Mastery> out;
        if (!before.valid || !after.valid) return out;
        const double played = double(after.clock - before.clock), waited = after.wall - before.wall;
        if (played < 0 || played > waited + slack) return out;   // a load (or an unreadable clock)
        for (int i = 0; i < MaxCopies; ++i) {
            const Copy& a = before.copies[i];
            const Copy& b = after.copies[i];
            if (b.item == 0 || a.item != b.item || a.id != b.id) continue;
            const MateriaRow* row = FindMateria(b.item);
            if (!row || !row->eligible) continue;
            if (a.level < row->lv_max && b.level >= row->lv_max)
                out.push_back({i, b.id, b.item, a.level, b.level, b.owner});
        }
        return out;
    }

    // Free records (the game's add takes the first one; with none it adds nothing).
    inline int FreeRecords(const Read& r)
    {
        int n = 0;
        for (const Copy& c : r.copies) n += c.item == 0;
        return n;
    }

    // How many copies of an item the player holds.
    inline int CountOf(const Read& r, int32_t item)
    {
        int n = 0;
        for (const Copy& c : r.copies) n += c.item == item;
        return n;
    }
}
