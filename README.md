# Character Loader for Mario Party Ultimate

**Add new playable characters to [Mario Party Ultimate](https://github.com/FuzzynessUK/MarioPartyUltimate), and use as many character mods together as you like.**

Made by **tye_ab**. For Mario Party Ultimate **1.0.7** on Windows.

![Trump, Jesus, Miku and Tundra in one party](pictures/party.png)

*Four players, four mods, one party: Trump, Jesus, Miku and Tundra.*

## Why it exists

I started with one mod, a Donkey Kong with black fur. Then came Hatsune Miku as a character of her own, and Tundra, a frosty Donkey Kong.
Each worked, but each had to change the same parts of the game: the character screen, the outfit lists, the code that picks a player's
model. Two mods that change the same thing get in each other's way, and every new character would have meant doing that work again.

So I moved all the shared work into one mod, the **Character Loader**. Now a character mod only says "here is who I am, and this is how I
look", and the loader does the rest.

| Before | With the loader |
|---|---|
| Every mod changed the game in its own way | One mod makes the changes, once |
| Mods had to know about each other to work together | They don't need to know about each other at all |
| Mods had to agree on who gets which slot | The loader hands out the slots |
| A new character meant starting over | A new character starts with the hard part done |

## What it does

![The character screen with Miku, Trump, Tundra and Jesus beside the original cast](pictures/character-screen.png)

* **Character screen:** makes room for about six new characters beside the original cast.
* **Outfits:** gives each new character their own outfit list, and can add outfits to the original cast too.
* **The right look for the right player:** Miku, Teto, Jesus and Peach can all be in one party, each with their own model, icons, name and voice.
* **All three games:** Mario Party 1, 2 and 3.
* **Your game stays as it is:** no game file is changed. Delete the mod and it's gone.

**[See the gallery](#gallery)** · **[Try the mods](#try-it-for-yourself)** · **[Make a character](docs/MAKING-A-CHARACTER.md)**

By itself the loader adds nobody: you need a character mod with it. Here are some of mine.

## Try it for yourself

Each zip has everything you need, the loader included.

| Mod | What you get | Download |
|---|---|---|
| **Hatsune Miku** | A new character whose four outfits are the singers Miku, Teto, Neru and Luka, each with a voice of her own | [HatsuneMiku-1.1.0.zip](try-these-mods/HatsuneMiku-1.1.0.zip) |
| **Tundra** | A new character: a frosty Donkey Kong with a toque, goggles and a puffer vest | [Tundra-1.0.1.zip](try-these-mods/Tundra-1.0.1.zip) |
| **Jesus** | A new character with a voice and four costumes: Classic Robe, Shepherd, Carpenter and Risen King | [Jesus-1.1.2.zip](try-these-mods/Jesus-1.1.2.zip) |
| **Trump** | A new character, a good-natured parody, with a voice and four costumes: Classic Suit, Golfer, Builder and Black Tie | [Trump-1.0.1.zip](try-these-mods/Trump-1.0.1.zip) |
| **Black Fur DK** | A new outfit for Donkey Kong | [BlackFurDK-2.2.0.zip](try-these-mods/BlackFurDK-2.2.0.zip) |

On a mod's page, press the download button at the top right. Making your own mod and only want the loader?
[CharacterLoader-1.1.1.zip](try-these-mods/CharacterLoader-1.1.1.zip)

## Gallery

Everything here is from the real games, running with the loader and the mods above.

### In motion

<table>
<tr>
<td align="center" width="33%"><img src="pictures/clip-ice-rink-risk.gif" alt="Ice Rink Risk"><br><sub><b>Ice Rink Risk</b>: Tundra, Jesus, Miku and Trump on thin ice</sub></td>
<td align="center" width="33%"><img src="pictures/clip-dizzy-dancing.gif" alt="Dizzy Dancing"><br><sub><b>Dizzy Dancing</b>: Teto, Jesus, Trump and Tundra</sub></td>
<td align="center" width="33%"><img src="pictures/clip-looney-lumberjacks.gif" alt="Looney Lumberjacks"><br><sub><b>Looney Lumberjacks</b>: Tundra and Luka win</sub></td>
</tr>
</table>

### All three games

<table>
<tr>
<td align="center" width="33%"><img src="pictures/mp1-board.png" alt="A party in Mario Party 1"><br><sub><b>Mario Party 1</b>: Luigi's Engine Room</sub></td>
<td align="center" width="33%"><img src="pictures/mp2-board.png" alt="A party in Mario Party 2"><br><sub><b>Mario Party 2</b>: Space Land</sub></td>
<td align="center" width="33%"><img src="pictures/party.png" alt="A party in Mario Party 3"><br><sub><b>Mario Party 3</b>: Deep Bloober Sea</sub></td>
</tr>
</table>

### Costumes

<table>
<tr>
<td align="center" width="33%"><img src="pictures/party-costumes.png" alt="Tundra, Trump, Jesus and Teto"><br><sub>Tundra in Space Land gear, Trump the builder, Jesus the Risen King, and Teto</sub></td>
<td align="center" width="33%"><img src="pictures/party-screen.png" alt="The party screen"><br><sub>Everybody in one party</sub></td>
<td align="center" width="33%"><img src="pictures/outfits-miku.png" alt="Miku's outfit list"><br><sub>Miku: four singers in one character</sub></td>
</tr>
<tr>
<td align="center" width="33%"><img src="pictures/outfits-jesus.png" alt="Jesus's outfit list"><br><sub>Jesus's costumes</sub></td>
<td align="center" width="33%"><img src="pictures/outfits-trump.png" alt="Trump's outfit list"><br><sub>Trump's costumes</sub></td>
<td align="center" width="33%"><img src="pictures/bombsketball.png" alt="Trump and Tundra win Bombsketball"><br><sub>Trump in black tie, Tundra as a pirate</sub></td>
</tr>
</table>

### On the boards

Own icons, own START signs, own emblems on Chance Time's blocks.

<table>
<tr>
<td align="center" width="33%"><img src="pictures/miku-start.png" alt="MIKU START"><br><sub>Miku's turn</sub></td>
<td align="center" width="33%"><img src="pictures/trump-start.png" alt="TRUMP START"><br><sub>Trump's turn</sub></td>
<td align="center" width="33%"><img src="pictures/tundra-start.png" alt="TUNDRA START"><br><sub>Tundra's turn</sub></td>
</tr>
<tr>
<td align="center" width="33%"><img src="pictures/chance-time-1.png" alt="Chance Time in Mario Party 1"><br><sub><b>Chance Time</b>, Mario Party 1</sub></td>
<td align="center" width="33%"><img src="pictures/chance-time-2.png" alt="Chance Time in Mario Party 2"><br><sub><b>Chance Time</b>, Mario Party 2</sub></td>
<td align="center" width="33%"><img src="pictures/day-at-the-races.png" alt="Day at the Races"><br><sub><b>Day at the Races</b>: who bet on whom</sub></td>
</tr>
</table>

### Face Lift

The minigame has a big model of the face of its own, so each character needed a new one.

<table>
<tr>
<td align="center" width="25%"><img src="pictures/face-neru.png" alt="Neru in Face Lift"><br><sub>Neru</sub></td>
<td align="center" width="25%"><img src="pictures/face-tundra.png" alt="Tundra in Face Lift"><br><sub>Tundra</sub></td>
<td align="center" width="25%"><img src="pictures/face-jesus.png" alt="Jesus in Face Lift"><br><sub>Jesus</sub></td>
<td align="center" width="25%"><img src="pictures/face-trump.png" alt="Trump in Face Lift"><br><sub>Trump</sub></td>
</tr>
</table>

### Minigames

<table>
<tr>
<td align="center" width="33%"><img src="pictures/tug-o-war.png" alt="Tug o' War"><br><sub><b>Tug o' War</b>: Bowser suits, with the right head</sub></td>
<td align="center" width="33%"><img src="pictures/shell-shocked.png" alt="Shell Shocked"><br><sub><b>Shell Shocked</b>: everybody in their own tank</sub></td>
<td align="center" width="33%"><img src="pictures/river-raiders.png" alt="River Raiders"><br><sub><b>River Raiders</b>: Tundra pulls Black Fur DK, Trump and Neru</sub></td>
</tr>
<tr>
<td align="center" width="33%"><img src="pictures/rockin-raceway.png" alt="Rockin' Raceway"><br><sub><b>Rockin' Raceway</b></sub></td>
<td align="center" width="33%"><img src="pictures/archer-ival.png" alt="Archer-ival"><br><sub><b>Archer-ival</b>: their own targets</sub></td>
<td align="center" width="33%"><img src="pictures/curtain-call.png" alt="Curtain Call"><br><sub><b>Curtain Call</b></sub></td>
</tr>
<tr>
<td align="center" width="33%"><img src="pictures/looney-lumberjacks.png" alt="Looney Lumberjacks"><br><sub><b>Looney Lumberjacks</b>: their own names when they win</sub></td>
<td align="center" width="33%"><img src="pictures/crane-game.png" alt="Crane Game"><br><sub><b>Crane Game</b></sub></td>
<td align="center" width="33%"><img src="pictures/picture-imperfect.png" alt="Picture Imperfect"><br><sub><b>Picture Imperfect</b></sub></td>
</tr>
<tr>
<td align="center" width="33%"><img src="pictures/bobsled-run.png" alt="Bobsled Run"><br><sub><b>Bobsled Run</b></sub></td>
<td align="center" width="33%"><img src="pictures/ice-rink-risk.png" alt="Ice Rink Risk"><br><sub><b>Ice Rink Risk</b></sub></td>
<td align="center" width="33%"><img src="pictures/bumper-balls.png" alt="Bumper Balls"><br><sub><b>Bumper Balls</b></sub></td>
</tr>
<tr>
<td align="center" width="33%"><img src="pictures/honeycomb-havoc.png" alt="Honeycomb Havoc"><br><sub><b>Honeycomb Havoc</b></sub></td>
<td align="center" width="33%"><img src="pictures/mushroom-mix-up.png" alt="Mushroom Mix-Up"><br><sub><b>Mushroom Mix-Up</b></sub></td>
</tr>
</table>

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

* New characters stand on one of the game's own, any of the eight.
* The character screen has room for about six new ones.
* When two different characters on the same base (Jesus and Teto, both on Peach) win as a team, a few places show one name for both.
* For online play everybody should have the same mods in the same versions. **Online play hasn't been tested yet**, and neither has loading a save.

## Make a character

See [docs/MAKING-A-CHARACTER.md](docs/MAKING-A-CHARACTER.md). The loader gives your character its slot: there is no list to sign up on.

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
Akita Neru is a character by Smith Hioka. The voices aren't the official ones. The full credits, the voices' too, are in its READ ME.

**Jesus and Trump mods:** free, unofficial fan works, not covered by the GPL. Trump is a parody without a political message, and not connected with or approved by him.
His voice is a computer's stock voice and doesn't imitate his. The voices were made with Piper; the credits are in the READ MEs.

An unofficial fan project, not connected with Nintendo or the makers of Mario Party Ultimate. It contains no ROMs or files from the games: you need your own. Please
don't post any here. The pictures above are screenshots of the mods in play.
