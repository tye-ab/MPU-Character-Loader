// What the character loader (loader.c, CharacterLoader.dll) and the characters' own libraries say to each other. How to make a character: ../docs/MAKING-A-CHARACTER.md
#pragma once
#include <stdint.h>

#define LOADER_DLL L"CharacterLoader.dll"
enum {
    LOADER_VERSION = 1, // goes up only when a mod made for the one before would no longer work
    MOST_KINDS = 32,    // characters: 1 to 31 (0: the game's own, and Black Fur, which is an outfit). A save has a byte for 8 * kind + outfit
    FIRST_GIVEN = 8,    // the loader gives out the kinds from here on; 1 to 7 are for mods from before 1.1.0, which had their own built in
    SOUND_ROOM = 0x400000,
    ANY_KIND = -1,      // a Character's kind: the loader gives one (see kind_of)
    // A Character's flags:
    EACH_A_LOOK = 1,    // each outfit is somebody with a name and face of their own (Miku's four singers)
    PLAIN_MODEL = 2,    // the character is always made from the base character's plain model, whatever the outfit
    STARTS_FIRST = 4,   // chosen anew, the character wears their first outfit, not the one the player had on before
    OWN_PLACES = 8,     // the mod draws its face on Rockin' Raceway's scoreboard at stand_in()'s place (since loader 1.1.0)
};
typedef struct {
    int version;     // LOADER_VERSION
    const char* mod; // the mod's id in its .toml ("mpu_tundra"): with ANY_KIND the kind is made from it. Also for messages
    int kind;        // ANY_KIND. (0: Black Fur)
    int chr;         // whom the character is layered on: 0 Mario, 1 Luigi, 2 Peach, 3 Yoshi, 4 Wario, 5 Donkey Kong, 6 Waluigi, 7 Daisy (before 1.1.0 only 2 and 5)
    int outfits;     // 1 to 6
    int flags;
    struct {
        const char *outfit, // in the outfit list (NULL: what the game calls that outfit)
                   *name,   // on the character screen ("Tundra"); up to 15 letters
                   *shout;  // in the games' letters ("TUNDRA"): capitals and spaces, up to 11; MP2's messages have room for 7 on Luigi, Peach, Waluigi and Daisy, or keep that name
    } of[8];                // (name and shout: the first one's, unless EACH_A_LOOK)
    void (*face)(uint8_t* rgba, int w, int h, int outfit); // makes the base character's portrait for the menus into this one's
} Character;

// An outfit is a number: 8 * kind + which. A look says whose name and pictures go with it: 8 * kind, or with EACH_A_LOOK the outfit itself. 0: the game's own.
typedef struct {
    int version;
    int  (*add)(const Character* who); // 0: refused (a line in the log says why)
    void (*drop)(int kind);
    void (*scene)(int scene);          // a scene begins
    int  (*asked)(int kind, uint32_t model, int scene, int known); // which outfit a model being opened (its size), or a picture (0x80000000 | file), is for
    int  (*look_of)(int outfit);
    const char* (*shout)(int look);
    int  (*outfit_at)(int chr, int pad); // what that character wears at a controller
    int  (*look_now)(int chr);         // whose name the character's is, given now; 0: the game's own
    int  (*one_look)(int chr);         // the look of all who play that character; different ones of one kind: the kind's first; else 0
    int  (*first_look)(int chr);       // the first player's look who isn't plain, for what there is one of for everybody
    int  (*winner_look)(uint8_t* rdram, int chr, int game); // game: 0 to 2. -1: not to be told
    int  (*stand_in)(int place);       // whose place in MP3's sheet of results the party's p-th has
    int  (*place_at)(int pad);         // who in the party has that controller, or -1
    const int *party_chr, *party_outfit; // the four who play
    // For what only one character needs of the program (a voice): `to` is called instead of its function at `at`, and *old is that function, or
    // the next mod's that wants it too: pass on what isn't yours. was: its first n (5 to 8) bytes, whole instructions with no addresses in them.
    // 0: refused (another version of the game). Undone as the character goes.
    int  (*detour)(int kind, uint32_t at, const uint8_t* was, int n, void* to, void** old);
    // Since 1.1.0. The kind a mod's character has now (-1: none). Ask each time, don't keep it: it can change as another mod comes or goes.
    int  (*kind_of)(const Character* who);
    // Since 1.1.0. For voices: where in the ROM's addresses, past its end, this character's own recordings are to be (SOUND_ROOM bytes, nobody else's).
    // Nothing is there: the mod answers what is read from there (detour() of the program's do_dma). Goes with the kind, so ask each time.
    uint32_t (*sounds_at)(const Character* who);
    // Since 1.1.0. As one of the base character's voices starts (`recording`: where the game has it in the ROM): the outfit of the player who speaks,
    // or -1. Every mod with a voice is to ask here, each once for each voice, so that all have the same answer. For that player only what is yours is replaced.
    int  (*speaks)(uint8_t* rdram, const Character* who, uint32_t recording);
    // Since 1.1.1. For a message with two names ("X's coins go to Y"): the look of the first (place 0) or the second (1), given now. -1: not to be told.
    // Since 1.1.2 also: 2 for who comes first in MP1's results on a board, 3 for who comes last (the loader before answers -1).
    int  (*look_named)(int chr, int place);
} Loader;
// CharacterLoader.dll exports  const Loader* mpu_loader(void).
// A character's library exports  void character_loader(const Loader*): the loader calls it as it comes (NULL: as it goes), whichever is loaded first.
