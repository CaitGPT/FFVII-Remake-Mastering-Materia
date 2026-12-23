# How we built Mastering Materia for Remake

The mod is a port of our [Rebirth mod](https://github.com/CaitGPT/FFVII-Rebirth-Mastering-Materia/blob/main/docs/HOW-WE-BUILT-IT.md).
An AI (Claude, in Claude Code) wrote it and tested it in the running game; the owner set the design. This is what was the same in
Remake, what was different, and what we got wrong.

## The same

- The design: watch the Materia records, notice a level that has just reached the top, add the copy with the game's own function,
  and write two lines in the message log.
- The save data holds one 32-byte record for each Materia. The message log is called the same way, by name, through UE4SS.
- Remake has the same eleven text languages, so our two lines came over unchanged.

## Different

- **Where things are.** Remake has 1,000 Materia records in one list; Rebirth has 4,096 in four parts. The level sits at the start
  of the record and not in the middle. We found the layout by comparing 100 save files with the game's Materia table, then read
  the game's own "add a Materia" code, which writes the same fields.
- **Which copy is which.** Remake gives each new copy a number one higher than the last. The mod uses it to tell a copy that has
  levelled up from another copy that has taken its place in the list.
- **Finding the game's code.** Rebirth's version needs five byte patterns. In Remake one is enough: the code that hands out
  an item reward contains the address of the save data, the place of the inventory in it, and the call that adds an item.
- **A full inventory.** Rebirth's add removes an unequipped Materia to make room. Remake's adds nothing and says nothing. In both,
  the mod checks first and shows the game's own refusal.
- **UE4SS.** Remake needed UE4SS 4.0.0, and our code was written for 3.0.1. Two things changed in the code: how a game string
  is read, and how the hook is registered.

## What we got wrong

- The first build was made against UE4SS 3.0.1, before we knew which version works in Remake. It was never run.
- For the first real fight we picked the guards at the start of the game. They give no AP, so nothing could be mastered.
- The second fight stood still for two and a half minutes: a tutorial panel had paused the game, and our test script did not look
  for one.
- The Language page in the game's options changes the voices only. The text language comes from the store's launcher.
- Our install script failed in Windows PowerShell when no file was named. We found it when we took the mod out after the first test.

## What the release test showed

- One defeated enemy mastered five Materia at once. Every copy was added, but ten lines are more than the log shows at a time.
- We filled all 1,000 Materia places in a save file. The game's refusal appeared and no record changed.
- 28 loads and 30 masteries in one 35-minute run gave 25 copies and 5 refusals, which is what the saves should give.
- 30 fps with and without the mod in the same spot. The game was limited to 30 fps there, so this doesn't show the cost at
  higher frame rates.
- The Steam version and the other text languages have not been tried in the game.
