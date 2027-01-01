# How to make a character for the loader

A character mod is a `.nrm` (hooks in the N64's code) and a `.dll`, as in any N64Recomp mod with a native library. The loader's mod id is
`mpu_character_loader`; the header to include is `src/loader.h`.

## Numbers: nobody has to choose one

A character needs a number (a *kind*), as the games know a character only as outfit `8 * kind + k` of one of their own.
**The loader gives it.** A mod only says its id from its `.toml` (`mpu_tundra`), and there is no list to put yourself on. (Before 1.1.0 each mod had
its own built in, and two mods with one number could not be on together.)

* The number is made from the id. So it is the same on every PC, and doesn't depend on who was installed first: saves and online matches have it.
* 24 characters fit (kinds 8 to 31). Should two ids come to one number, the second in the order of the ids goes to the next that is free. That is the same on every PC with the same mods.
  Only then a number can change, as such a mod is added or removed: a save made before may show the wrong one of the two.
* So a mod **asks each time** (`loader->kind_of(&kMe)`) and never writes the number down, in its code or anywhere else.
* **Keep your id.** With another id you are another character to old saves.
* Mods made for loader 1.0.0 have kinds 1 to 7 built in, and still work.

The character screen was tried with eleven new ones beside the game's eight.

## On whom: any of the game's eight

`chr` says whose moves, voice places and model sizes yours starts from: 0 Mario, 1 Luigi, 2 Peach, 3 Yoshi, 4 Wario, 5 Donkey Kong, 6 Waluigi, 7 Daisy.
(Loader 1.1.0 on; before, only 2 and 5.) That one stays in the game as they are.

* Their models are known by the names of their pictures, which end in `_DEF`: in MP2 and MP3 `c000` Mario, `c001` Luigi, `c002` Peach, `c003` Yoshi, `c004` Wario, `c005` Donkey Kong,
  `c300` Waluigi, `c301` Daisy; in MP1 `ma_l_`/`mario_`, `lu_`/`luigi_`, `pe_lod`/`peach_`, `c003`, `wario_`, `donlod`/`donky`. The names of bones don't tell (Waluigi's are Luigi's).
* **Give the pictures of a changed model new names.** The game keeps a picture by its name: with the old one, the plain character beside yours gets your colours, or you theirs.
* **Plain colours:** give each material of yours a shade (its first colour) of exactly half its light (its second). That is how the loader (1.2.0 on) tells yours in MP1's Paddle Battle, where a
  strong second light turns parts without a picture white.

## What a character mod needs

1. **In its `.toml`:** `dependencies = [ "mpu_character_loader:1.1.2" ]`. The game then switches the loader on with the mod, or says that it is missing.
2. **In its DLL:** `src/loader.h`, a `Character`, and these two:

       static void face(uint8_t* rgba, int w, int h, int outfit) { /* Peach's portrait comes in; paint yours over it */ }
       static const Character kMe = { LOADER_VERSION, "mpu_my_character" /* your id */, ANY_KIND, 2 /* Peach */, 4, PLAIN_MODEL | STARTS_FIRST,
           { { "Red Sash", "Rosa", "ROSA" }, { "Blue Sash" }, { "Green Sash" }, { "Purple Sash" } }, face };
       static const Loader* loader;
       #define KIND (loader->kind_of(&kMe)) // the number you have now
       __declspec(dllexport) void character_loader(const Loader* it) { // called by the loader, whichever of the two is there first
           loader = it && it->version == LOADER_VERSION && it->kind_of && it->add(&kMe) ? it : NULL;
       }
       // in DllMain, as it is attached:
       //     HMODULE m = GetModuleHandleW(LOADER_DLL);
       //     const Loader* (*get)(void) = m ? (void*)GetProcAddress(m, "mpu_loader") : NULL;
       //     if (get) character_loader(get());
       // as it is detached (with `ending` NULL):  if (loader) loader->drop(KIND);

   `loader` is NULL without a loader: every function of yours must then do nothing.
3. **Leave to the loader:** the places in the program that it changes itself (`kPatches` and `kDetours` in `src/loader.c`).
4. **Do yourself:** the character's models and small pictures, as the game reads them, and the name in Mario Party 3's messages. `asked()` below
   says whose a model or picture is.

## What to ask the loader

| | |
|---|---|
| `asked(kind, model or 0x80000000 \| file, scene, known)` | which outfit the model or picture being read is for |
| `look_of(outfit)`, `shout(look)` | whose name goes with it, and that name in capitals |
| `one_look(chr)` | the look of everybody playing that character, or 0 if they differ: for pictures there is only one of for all |
| `first_look(chr)` | the first new one in the party: MP2's Face Lift, one face for everybody |
| `outfit_at(chr, controller)`, `look_now(chr)`, `winner_look(...)` | names in messages and for the winner |
| `stand_in(place)`, `place_at(controller)` | MP3's RESULTS sheet |
| `look_named(chr, place)` | in a message with two names ("X's coins go to Y"): the look of the first (0) or the second (1), or -1. In MP1's and MP2's Chance Time it reads giver and receiver from the game. Since 1.1.2 also 2 and 3: who is first and last on MP1's final RESULTS |
| `speaks(rdram, &kMe, recording)` | as one of the base character's voices starts: the outfit of the player who speaks, or -1. Ask once for each voice |
| `kind_of(&kMe)` | your number now |
| `sounds_at(&kMe)` | for a voice: the start of 4 MB of ROM addresses that are yours alone |
| `detour(kind, address, first bytes, how many, to, &old)` | a place in the program that only this character needs, a voice for one. Several mods can have the same one: each passes on to `old` what isn't its own |

A voice's recordings are given addresses past the ROMs' end: `sounds_at()` says where, so voices of several mods don't meet either.

## Whose is it? (how the loader tells)

* The party (`party_chr`, `party_outfit`, `party_pad()`) is in the order the players **sit** in. The game's own `GwPlayer` is in **turn order**: a board draws
  that. What is counted off one after another goes by turn order (`turn_order()`).
* When somebody else was looked up since the last model or picture was opened, it is theirs. Over all minigames that was right for 360 of the 364 models
  whose owner is known; the other four are in two games, which are left out. Only without such a change does the count decide.
* In names: "1st is ..." to "4th is ..." on MP1's boards come one to a message, each in the next place: the place is the turn.
  "... LOST!" after Game Guy's games is a text of its own in double-width letters (message kind 25), not the message the game has for a loser.
