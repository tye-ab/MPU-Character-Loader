# Character Loader for Mario Party Ultimate

**Add new playable characters to [Mario Party Ultimate](https://github.com/FuzzynessUK/MarioPartyUltimate), and use as many character mods together as you like.**

Made by **tye_ab**. For Mario Party Ultimate **1.0.7** on Windows.

![Miku, Green DK, Luka and Black Fur DK in one party](pictures/party.png)

*Four players, three mods, one party: Miku, Green DK, Luka and Black Fur DK.*

## Why it exists

I started with one mod, a Donkey Kong with black fur. Then I made a green one, and then Hatsune Miku as a character of her own.
Each worked, but each had to change the same parts of the game: the character screen, the outfit lists, the code that picks a player's
model. Two mods that change the same thing get in each other's way, and every new character would have meant doing that work again.

So I moved all the shared work into one mod, the **Character Loader**. Now a character mod only says "here is who I am, and this is how I
look", and the loader does the rest.

| Before | With the loader |
|---|---|
| Every mod changed the game in its own way | One mod makes the changes, once |
| Mods had to know about each other to work together | They don't need to know about each other at all |
| A new character meant starting over | A new character starts with the hard part done |

## What it does

![The character screen with Miku and Green DK beside the original cast](pictures/character-screen.png)

* **Character screen:** makes room for about six new characters beside the original cast.
* **Outfits:** gives each new character their own outfit list, and can add outfits to the original cast too.
* **The right look for the right player:** Donkey Kong, Green DK and Miku can all be in one party, each with their own model, icons and name.
* **All three games:** Mario Party 1, 2 and 3.
* **Your game stays as it is:** no game file is changed. Delete the mod and it's gone.

![Miku, Teto, Green DK and Black Fur DK in a minigame](pictures/minigame.png)

*Every player keeps their own model and name in the minigames, even in a Bowser suit.*

By itself the loader adds nobody: you need a character mod with it. Here are some of mine.

## Try it for yourself

Each zip has everything you need, the loader included.

| Mod | What you get | Download |
|---|---|---|
| **Green DK** | A new character with all of Donkey Kong's outfits | [GreenDK-1.1.0.zip](try-these-mods/GreenDK-1.1.0.zip) |
| **Black Fur DK** | A new outfit for Donkey Kong | [BlackFurDK-2.2.0.zip](try-these-mods/BlackFurDK-2.2.0.zip) |
| **Hatsune Miku** | A new character whose four outfits are the singers Miku, Teto, Neru and Luka | [HatsuneMiku-1.0.0.zip](try-these-mods/HatsuneMiku-1.0.0.zip) |

On a mod's page, press the download button at the top right. Making your own mod and only want the loader?
[CharacterLoader-1.0.0.zip](try-these-mods/CharacterLoader-1.0.0.zip)

![Miku's outfit list: Miku, Teto, Neru and Luka](pictures/outfit-list.png)

*Miku's outfit list. Each singer has her own look, name and icons.*

## Install

1. Download a zip from the list above and unpack it.
2. Close the game.
3. Paste `%LOCALAPPDATA%\MarioPartyUltimate\mods` into File Explorer's address bar and press Enter.
4. Copy the `.nrm` and `.dll` files into that folder. If the loader is there already, keep the newer one.
5. Start the game, open **Mods**, and check that they are switched on.

| Problem | Reason |
|---|---|
| "Missing dependency (mpu_character_loader)" | the loader's two files aren't in the mods folder |
| No new characters on the character screen | another version of the game, or a character mod made before the loader is still installed |

To remove it, delete the two files. The game's own files are never changed: the loader works on the running program only.

## Good to know

* New characters stand on one of the game's own: for now Peach or Donkey Kong.
* The character screen has room for about six new ones.
* For online play everybody should have the same mods in the same versions. **Online play hasn't been tested yet**, and neither has loading a save.

## Make a character

See [docs/MAKING-A-CHARACTER.md](docs/MAKING-A-CHARACTER.md), and take a free number from the list there.

## Build it

You need Visual Studio's C++ build tools, Git Bash, Python, an LLVM with the MIPS target, and `RecompModTool` from
[N64Recomp](https://github.com/N64Recomp/N64Recomp).

1. Copy `marioparty3.us.syms.toml` and `marioparty3.us.datasyms.toml` into this folder. Both are in the `syms` folder of the [Mario Party Ultimate source](https://github.com/FuzzynessUK/MarioPartyUltimate).
2. `build_dll.bat` makes `build/CharacterLoader.dll`.
3. `LLVM=/path/to/llvm/bin RECOMPMODTOOL=/path/to/RecompModTool.exe bash build.sh` makes `build/CharacterLoader.nrm`.

## License and credits

The loader's code: GPL-3.0 (see [LICENSE](LICENSE)), like Mario Party Ultimate. Made with N64Recomp's mod tools, and written with the help of Claude (Anthropic).

**Hatsune Miku mod:** a free fan work, not covered by the GPL. Never sell it or take money for it, donations included. Hatsune Miku and Megurine
Luka © Crypton Future Media, INC. ([guidelines](https://piapro.net/intl/en_for_creators.html)), Kasane Teto © Sen / Oyamano Mayo / TWINDRILL,
Akita Neru is a character by Smith Hioka. The full credits are in its READ ME.

An unofficial fan project, not connected with Nintendo or the makers of Mario Party Ultimate. It contains no ROMs or files from the games: you need your own. Please
don't post any here. The pictures above are screenshots of the mods in play.
