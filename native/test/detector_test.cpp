// Offline check of detector.hpp on real Remake save files: detector_test <before.sav> <after.sav>
// Prints the masteries between the two saves as if they were read in one session (their play clocks apart), then runs
// fixed synthetic cases on the first file. Exit code 0 when every synthetic case passes.
#include <cstdio>
#include <fstream>
#include <iterator>
#include <vector>

#include "../src/detector.hpp"

using namespace MasteringMateria;

static bool Load(const char* path, Read& r, double wall)
{
    std::ifstream f(path, std::ios::binary);
    std::vector<uint8_t> b((std::istreambuf_iterator<char>(f)), {});
    if (b.size() < 0x10 + ReadSpan) return false;
    Decode(b.data() + 0x10, wall, r);   // the save block is the file from offset 0x10
    return true;
}

static int failures = 0;
static void Expect(bool ok, const char* what)
{
    std::printf("%s %s\n", ok ? "PASS" : "FAIL", what);
    if (!ok) ++failures;
}

int main(int argc, char** argv)
{
    if (argc < 3) { std::puts("usage: detector_test <before.sav> <after.sav>"); return 2; }
    static Read a, b;
    if (!Load(argv[1], a, 0) || !Load(argv[2], b, 0)) { std::puts("unreadable save"); return 2; }
    std::printf("before: %d copies, %d free, clock %lld; after: %d copies, clock %lld\n", MaxCopies - FreeRecords(a), FreeRecords(a),
                (long long)a.clock, MaxCopies - FreeRecords(b), (long long)b.clock);
    b.wall = double(b.clock - a.clock);   // as if read continuously
    for (const auto& m : Mastered(a, b))
        std::printf("mastered record %d serial %d item %d %d -> %d owner %d\n", m.index, m.copy, m.item, m.from, m.to, m.owner);

    // Synthetic cases on the first save: a copy below its top level that can give birth.
    static Read x, y;
    x = a; y = a;
    int c = -1;
    const MateriaRow* row = nullptr;
    for (int i = 0; i < MaxCopies && c < 0; ++i) {
        const MateriaRow* r = FindMateria(x.copies[i].item);
        if (x.copies[i].item && r && r->eligible && x.copies[i].level < r->lv_max) { c = i; row = r; }
    }
    Expect(c >= 0, "the first save holds a copy below its top level");
    if (c < 0) return 1;
    std::printf("using record %d %s level %d of %d\n", c, row->name, x.copies[c].level, row->lv_max);
    y.wall = x.wall + 60; y.clock = x.clock + 60;
    y.copies[c].level = row->lv_max;
    auto m = Mastered(x, y);
    Expect(m.size() == 1 && m[0].index == c && m[0].to == row->lv_max, "reaching LvMax is one mastery");
    Expect(Mastered(y, y).empty(), "no change, no mastery");
    Read z = y; z.clock = y.clock + 3600; z.wall = y.wall + 5;   // a later save loaded: the clock jumps ahead
    Expect(Mastered(x, z).empty(), "a load of a later save is not a mastery");
    Read back = y; back.clock = x.clock - 100; back.wall = y.wall + 1;
    Expect(Mastered(x, back).empty(), "the clock going back (an older save) is not a mastery");
    Read other = y; other.copies[c].id = x.copies[c].id + 5000;
    Expect(Mastered(x, other).empty(), "another copy (new serial) in the record is not a mastery");
    Read item = y; item.copies[c].item = row->item == 10001 ? 10002 : 10001;
    Expect(Mastered(x, item).empty(), "a different item in the record is not a mastery");
    if (row->lv_max > 2) {
        Read part = x; part.wall = x.wall + 10; part.clock = x.clock + 10; part.copies[c].level = uint8_t(row->lv_max - 1);
        Expect(Mastered(x, part).empty(), "a level below LvMax is not a mastery");
    }
    int summon = -1;
    for (int i = 0; i < MaxCopies; ++i) if (x.copies[i].item >= 14001 && x.copies[i].item < 15000) { summon = i; break; }
    if (summon >= 0) {
        Read s = x; s.wall = x.wall + 10; s.clock = x.clock + 10; s.copies[summon].level = 4;
        Expect(Mastered(x, s).empty(), "a Summon Materia is left out");
    }
    Expect(FreeRecords(x) > 0, "a free record exists");
    Expect(CountOf(x, row->item) >= 1, "CountOf finds the copy's Materia");
    std::printf("%d failure(s)\n", failures);
    return failures ? 1 : 0;
}
