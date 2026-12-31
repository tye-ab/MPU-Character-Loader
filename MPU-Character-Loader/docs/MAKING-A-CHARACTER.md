# How to make a character for the loader

A character mod is a `.nrm` (hooks in the N64's code) and a `.dll`, as in any N64Recomp mod with a native library. The loader's mod id is
`mpu_character_loader`; the header to include is `src/loader.h`.

## Numbers

A character is a *kind*, 1 to 15, on one of the game's own characters (for now Peach, 2, or Donkey Kong, 5). To the games it is that
character in outfit `8 * kind + k` (k: 0 to 5). The number goes into saves and online matches: it must be the same on every PC, and never change.

| Kind | Outfits | Who | On |
|---|---|---|---|
| 0 | 6 | Black Fur (an outfit, not a character) | Donkey Kong |
| 1 | 8 to 13 | Green DK | Donkey Kong |
| 2 | 16 to 21 | Tundra (in development) | Donkey Kong |
| 3 | 24 to 27 | Hatsune Miku: Miku, Teto, Neru, Luka | Peach |
| 4 | 32 to 35 | taken (in development) | Peach |
| 5 to 15 | from 40 | **free: open an issue or pull request to take one** | |

Two mods with one number: the second is left out, and the log says so. The character screen has room for about six new ones.

## What a character mod needs

1. **In its `.toml`:** `dependencies = [ "mpu_character_loader:1.0.0" ]`. The game then switches the loader on with the mod, or says that it is missing.
2. **In its DLL:** `src/loader.h`, a `Character`, and these two:

       static void face(uint8_t* rgba, int w, int h, int outfit) { /* Peach's portrait comes in; paint yours over it */ }
       static const Character kMe = { LOADER_VERSION, "My Character", 5, 2 /* Peach */, 4, PLAIN_MODEL | STARTS_FIRST,
           { { "Red Sash", "Rosa", "ROSA" }, { "Blue Sash" }, { "Green Sash" }, { "Purple Sash" } }, face };
       static const Loader* loader;
       __declspec(dllexport) void character_loader(const Loader* it) { // called by the loader, whichever of the two is there first
           loader = it && it->version == LOADER_VERSION && it->add(&kMe) ? it : NULL;
       }
       // in DllMain, as it is attached:
       //     HMODULE m = GetModuleHandleW(LOADER_DLL);
       //     const Loader* (*get)(void) = m ? (void*)GetProcAddress(m, "mpu_loader") : NULL;
       //     if (get) character_loader(get());
       // as it is detached (with `ending` NULL):  if (loader) loader->drop(5);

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
| `detour(kind, address, first bytes, how many, to, &old)` | a place in the program that only this character needs, a voice for one. Several mods can have the same one: each passes on to `old` what isn't its own |

A voice's recordings are given addresses past the ROMs' end (kind 4 uses those from `0x0E000000`). Another mod with a voice needs others.
