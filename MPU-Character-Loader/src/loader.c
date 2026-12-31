// The character loader: ../README.md, and ../docs/MAKING-A-CHARACTER.md for how to add a character.
// New characters stand on one of the game's own: to the games each is that character in outfit 8 * kind + k. So they go wherever an
// outfit does: saves, online rooms, matches. The lists are part of the program and a mod's own code can't reach them, so this library
// extends them in memory while the game runs: the program's file is never touched. Made for Mario Party Ultimate 1.0.7: each place is
// compared with what it should be first, and where any differs (another version) nothing at all is changed. Unloading puts everything back.
// The characters are libraries of their own, which tell this one about themselves (loader.h): it knows none of them by name.
#define _CRT_SECURE_NO_WARNINGS
#include <windows.h>
#include <psapi.h>
#include <stdint.h>
#include <string.h>
#include <stdio.h>
#include <stdlib.h>
#include "loader.h"

__declspec(dllexport) uint32_t recomp_api_version = 1;
typedef struct { uint64_t r[32]; } Registers; // (the start of recomp_context)

#define COUNT(a) (sizeof(a) / sizeof((a)[0]))
#define LOG "[characters] "
enum { OUTFITS = 7, BLACK_FUR = 6, PEACH = 2, DONKEY_KONG = 5, KINDS = MOST_KINDS, LOOKS = 8 * KINDS, BASES = 2 };
static const int kBases[BASES] = { DONKEY_KONG, PEACH }; // whom the new ones are layered on (one more: each table by base here, and last_worn has a byte for four)
// The characters that are on, by kind. (What they say is kept here: their libraries may go before this one.)
static struct { int chr, outfits, flags; char name[8][16], shout[8][12], outfit[8][24]; void (*face)(uint8_t*, int, int, int); } kinds[KINDS];
static int mods; // a bit for each kind that is on (1: Black Fur)
static int outfits_of(int kind) { return kind == 0 ? OUTFITS : kinds[kind].outfits ? kinds[kind].outfits : 6; }
static int look_of(int outfit) { const int kind = outfit >> 3 & (KINDS - 1); return kind == 0 ? 0 : kinds[kind].flags & EACH_A_LOOK ? outfit : 8 * kind; }
static const char* shout(int look) { return kinds[look >> 3].shout[look & 7]; }
static int base_of(int chr) { chr &= 7; return chr == DONKEY_KONG ? 0 : chr == PEACH ? 1 : -1; }
#define BLACK (mods & 1)
static int kind_on(int kind) { return kind > 0 && kind < KINDS && mods >> kind & 1; }
static uint8_t* exe;
#define AT(type, rva) ((type*)(exe + (rva)))
#define party_players  AT(volatile LONG, 0x22E1290)
#define party_costumes AT(volatile LONG, 0x23F2960)
#define mg_players     AT(volatile LONG, 0x22E1250)
#define mg_costumes    AT(volatile LONG, 0x23F2920)
#define page_now      (*AT(volatile int, 0x23F28F4))
#define picker_from   (*AT(volatile int, 0x22D9080))
#define last_worn     (*AT(volatile int, 0x23F75A8)) // ... a spare number of its State, which an online match takes back with the rest: a byte for each of kBases
static int last_of(int base) { return last_worn >> 8 * base & 0xFF; }
static void set_last(int base, int c) { last_worn = (last_worn & ~(0xFF << 8 * base)) | (c & 0xFF) << 8 * base; }
enum { PICKER = 13, PARTY = 1 };

static const char** names; // the game's six, Black Fur, none; then each character's eight places (in the page near the program)

static int fits(int chr, int c) { // the outfit as that character can wear it
    if (c < 0 || c >= 8 * KINDS || (c & 7) >= outfits_of(c >> 3)) return 0;
    if (c >= 8) return kinds[c >> 3].chr == (chr & 7) && kind_on(c >> 3) ? c : c & 7;
    return c == BLACK_FUR && !((chr & 7) == DONKEY_KONG && BLACK) ? 0 : c;
}
static int dressed(int chr) { return ((uint8_t (*)(int))(exe + 0x1DBAB0))(chr) & 1; }

// The game's own functions of these names (ultimate_ui.cpp), with a seventh.
static int worn(int chr, int c) { return dressed(chr) ? fits(chr, c) : 0; }
static const char* costume_name(int chr, int c) { return dressed(chr) ? names[fits(chr, c)] : "-"; }
// The outfit nearest `want` that is free, of the same one of the Kongs.
static int choosing, listing; // a character is being chosen; an outfit list is being made
static int nearest(int chr, int want, int now, int (*is_free)(int p, int chr, int c), int p) {
    const int kind = (choosing ? now : want) >> 3, first = 8 * kind, n = outfits_of(kind);
    if (listing && now >> 3 != kind) return -1; // (another Kong's)
    for (int k = 0; k < n; k++) {
        const int c = first + ((want & 7) + k) % n;
        if (worn(chr, c) == c && is_free(p, chr, c)) return c;
    }
    return -1;
}
static int free_in_party(int p, int chr, int c) {
    for (int o = 0; o < 4; o++) if (o != p && ((party_players[o] ^ chr) & 7) == 0 && worn(chr, party_costumes[o]) == c) return 0;
    return 1;
}
static int free_outfit(int p, int chr, int want) { return nearest(chr, want, fits(chr, party_costumes[p & 3]), free_in_party, p); }
// ... and in an online room.
#define ROOM_PORTS 0x22D81A8 // (std::strings: "-", nobody's)
static int room_chr(int p) { return ((int (*)(int))(exe + 0x1DCB70))(p); }
static int room_costume(int p) { return ((int (*)(int))(exe + 0x1DCBB0))(p); }
static int free_in_room(int p, int chr, int c) {
    for (int o = 0; o < 4; o++) {
        const uint8_t* port = AT(uint8_t, ROOM_PORTS + 32 * o);
        const char* name = *(const uint64_t*)(port + 24) >= 16 ? *(const char* const*)port : (const char*)port;
        if (o != p && !(*(const uint64_t*)(port + 16) == 1 && name[0] == '-') && room_chr(o) == (chr & 7) && worn(chr, room_costume(o)) == c) return 0;
    }
    return 1;
}
static int free_costume(int p, int chr, int want) { return nearest(chr, want, fits(chr, room_costume(p)), free_in_room, p); }
static void (*pick_costume_was)(void*, int, int, void*, void*);
static void pick_costume(void* from, int player, int now, void* take, void* free) {
    listing = 1;
    pick_costume_was(from, player, now, take, free);
    listing = 0;
}
static void (*wear_was)(const int*, const int*, const int*);
static void wear(const int* chrs, const int* costumes, const int* pads) {
    int c[4];
    for (int p = 0; p < 4; p++) c[p] = fits(chrs[p], costumes[p]);
    wear_was(chrs, c, pads);
}
// A list opened over a list (two buttons at once) would go back to itself for ever: it goes back where the first one would.
static void (*open_list_was)(void*);
static void open_list(void* it) {
    const int before = picker_from, over = page_now == PICKER;
    open_list_was(it);
    if (over) picker_from = before == PICKER ? PARTY : before;
}
// Free Play's list asks nobody what fits: it is as long as the character's.
static const uint32_t kFreePlay[3] = { 0x1DFCF0, 0x1DFDC8, 0x1DFE21 };
static void (*free_play_was)(int);
static void put(uint32_t rva, const void* from, size_t n);
static int mg_whose = -1, mg_kind; // whose list it is, if he is one of the characters (the list is the plain one, and what comes of it his)
static void free_play(int p) {
    const int kind = fits(mg_players[p & 3], mg_costumes[p & 3]) >> 3;
    const uint8_t n = (mg_players[p & 3] & 7) == DONKEY_KONG && BLACK && !kind ? OUTFITS : kind ? outfits_of(kind) : OUTFITS - 1;
    mg_whose = kind ? p & 3 : -1; mg_kind = kind;
    if (kind) mg_costumes[p & 3] &= 7;
    for (int k = 0; k < 3; k++) if (*AT(uint8_t, kFreePlay[k]) != n) put(kFreePlay[k], &n, 1);
    free_play_was(p);
}

static void (*leave_list_was)(void);
static void leave_list(void) {
    if (mg_whose >= 0) mg_costumes[mg_whose] = 8 * mg_kind + mg_costumes[mg_whose] % outfits_of(mg_kind);
    mg_whose = -1;
    leave_list_was();
}

// What the player a model is read for wears (mpu_whose.cpp); `read`: it is, and counts. Mario Party's own loader only asks,
// and reads what it knows no costume for as it is: the black fur is counted for it, or the next Donkey Kong would be taken
// for this one again.
static int just_read[BASES], logs = -1;
static int (*worn_by_was)(int, uint32_t, int, int);
static int worn_by(int chr, uint32_t file, int scene, int read) {
    read &= 0xFF; // (a bool)
    int c = worn_by_was(chr, file, scene, read);
    const int base = base_of(chr);
    if (base < 0 || file == 0) return c;
    if (!read && c == BLACK_FUR) c = worn_by_was(chr, file, scene, 1);
    set_last(base, c);
    just_read[base] = 1;
    if (logs < 0) logs = getenv("GREEN_DK_LOG") != NULL; // (tests)
    if (logs > 0) fprintf(stderr, LOG "scene %X reads %X (%d) for %d: outfit %d\n", scene, file, read, chr & 7, c);
    return c < 8 ? c : kinds[c >> 3 & (KINDS - 1)].flags & PLAIN_MODEL ? 0 : c & 7; // (the outfit's own model; the rest is the mod's)
}
static int installed;
#include "loader_screen.inl"

typedef struct { uint32_t at; uint8_t n, was[8], to[8]; } Patch;
#define LIMIT(at, a, b) { at, 1, { a }, { b } }
#define AS_IS32(at) { at, 4, { 0xAB, 0xAA, 0xAA, 0x2A }, { 0 } } // "% 6" by multiplying: times 0 leaves the number alone
#define AS_IS8(at) { at, 4, { 0xAB, 0, 0, 0 }, { 0 } }
static const Patch kPatches[] = {
    AS_IS32(0x1918E5), AS_IS32(0x191923), AS_IS32(0x191961), AS_IS32(0x1919A5), // wear()
    AS_IS32(0x2351C6), AS_IS32(0x23522E), AS_IS32(0x2352A6), AS_IS32(0x235313), // mpu_wear()
    AS_IS8(0x1A1B5D), AS_IS8(0x1A1B73), AS_IS8(0x1A1BB3), AS_IS8(0x1A1BDB), // the saves
    AS_IS8(0x1A1CF2), AS_IS8(0x1A1D08), AS_IS8(0x1A1D6B), AS_IS8(0x1A1DA1),
    AS_IS8(0x1D3932), AS_IS8(0x20CD69), // a room's save, a guest's pick
    LIMIT(0x20D52C, 5, 125), LIMIT(0x20D52E, 5, 125), LIMIT(0x20D554, 5, 125), LIMIT(0x20D577, 5, 125), LIMIT(0x20D59A, 5, 125), // what a guest is shown
    LIMIT(0x233E48, 5, 125), LIMIT(0x233E7A, 5, 125), LIMIT(0x233EAC, 5, 125), LIMIT(0x233EDE, 5, 125), // a match's party
    // The party remembered: up to 3k + 2 (k: 0 a computer's level, 1 an outfit), now 9k + 116: outfits to 125. (One
    // number too many in the line and the game drops the whole party. Levels are 0 to 2 as the game writes them.)
    { 0x190A54, 2, { 0x40, 0x02 }, { 0xC0, 0x74 } }, { 0x190A90, 2, { 0x40, 0x02 }, { 0xC0, 0x74 } },
    LIMIT(0x190A5B, 5, 125), LIMIT(0x190A97, 5, 125), // ... and Free Play's
    LIMIT(0x1954DD, 7, 127), LIMIT(0x195506, 7, 127), LIMIT(0x19552F, 7, 127), LIMIT(0x195558, 7, 127), // a match's outfits: & 7
    LIMIT(0x1CED8F, 6, 126), LIMIT(0x1CEE2E, 6, 126), LIMIT(0x1CEF31, 6, 126), // the list
    LIMIT(0x1DFCF0, 6, 7), LIMIT(0x1DFDC8, 6, 7), LIMIT(0x1DFE21, 6, 7), // Free Play's
};
typedef struct { uint32_t at; uint8_t n, was[8]; void* to; void** old; } Detour; // (`was`: whole instructions where there's an `old`, no addresses in them)
static const Detour kDetours[] = {
    { 0x191860, 5, { 0x56, 0x48, 0x83, 0xEC, 0x20 }, (void*)worn, NULL },
    { 0x1B6300, 5, { 0x56, 0x48, 0x83, 0xEC, 0x20 }, (void*)costume_name, NULL },
    { 0x1DB710, 5, { 0x41, 0x57, 0x41, 0x56, 0x41 }, (void*)free_outfit, NULL },
    { 0x235180, 5, { 0x41, 0x56, 0x56, 0x57, 0x53 }, (void*)wear, (void**)&wear_was },
    { 0x235710, 6, { 0x41, 0x57, 0x41, 0x56, 0x41, 0x55 }, (void*)worn_by, (void**)&worn_by_was },
    { 0x1D7D70, 5, { 0x55, 0x41, 0x57, 0x41, 0x56 }, (void*)open_list, (void**)&open_list_was },
    { 0x1DFC20, 5, { 0x55, 0x41, 0x57, 0x41, 0x56 }, (void*)free_play, (void**)&free_play_was },
    { 0x1DBAE0, 6, { 0x41, 0x57, 0x41, 0x56, 0x41, 0x55 }, (void*)free_costume, NULL },
    { 0x1CED30, 5, { 0x55, 0x41, 0x57, 0x41, 0x56 }, (void*)pick_costume, (void**)&pick_costume_was },
    { 0x1DE470, 5, { 0x55, 0x41, 0x57, 0x41, 0x56 }, (void*)leave_list, (void**)&leave_list_was },
    { 0x1B4E20, 5, { 0x55, 0x41, 0x57, 0x41, 0x56 }, (void*)build_chooser, (void**)&build_chooser_was },
    { 0x1D0AC0, 5, { 0x55, 0x41, 0x57, 0x41, 0x56 }, (void*)show_chooser, (void**)&show_chooser_was },
    { 0x11530B0, 5, { 0x55, 0x41, 0x57, 0x41, 0x56 }, (void*)set_src, (void**)&set_src_was },
    { 0x11AB3D0, 7, { 0x48, 0x83, 0xEC, 0x28, 0x44, 0x89, 0xC0 }, (void*)queue_image, (void**)&queue_image_was },
};
static const uint32_t kTables[] = { 0x1CEE67, 0x1DFCE7 }; // lea of the names
static const uint8_t kLea[2][3] = { { 0x48, 0x8D, 0x0D }, { 0x48, 0x8D, 0x3D } };
#define NAMES 0x1AB3AE0


static void put(uint32_t rva, const void* from, size_t n) {
    DWORD was;
    if (!VirtualProtect(exe + rva, n, PAGE_EXECUTE_READWRITE, &was)) return;
    memcpy(exe + rva, from, n);
    VirtualProtect(exe + rva, n, was, &was);
    FlushInstructionCache(GetCurrentProcess(), exe + rva, n);
}
static uint8_t* near_page(void) { // within reach of the program's own jumps
    for (uint64_t d = 0x10000; d < 0x70000000; d += 0x10000) {
        uint8_t* p = VirtualAlloc(exe - d, 0x2000, MEM_RESERVE | MEM_COMMIT, PAGE_READWRITE);
        if (p != NULL) return p;
    }
    return NULL;
}
static int32_t reach(const uint8_t* to, uint32_t rva_after) { return (int32_t)(to - (exe + rva_after)); }

static int as_expected(void) {
    const IMAGE_NT_HEADERS* nt = (const IMAGE_NT_HEADERS*)(exe + ((const IMAGE_DOS_HEADER*)exe)->e_lfanew);
    if (nt->OptionalHeader.SizeOfImage < 0x2400000) return 0;
    for (size_t i = 0; i < COUNT(kPatches); i++) if (memcmp(exe + kPatches[i].at, kPatches[i].was, kPatches[i].n) != 0) return 0;
    for (size_t i = 0; i < COUNT(kDetours); i++) if (memcmp(exe + kDetours[i].at, kDetours[i].was, kDetours[i].n) != 0) return 0;
    for (size_t i = 0; i < COUNT(kTables); i++) {
        int32_t d;
        memcpy(&d, exe + kTables[i] + 3, 4);
        if (memcmp(exe + kTables[i], kLea[i], 3) != 0 || kTables[i] + 7 + d != NAMES) return 0;
    }
    return strcmp(*AT(const char*, NAMES), "Normal outfit") == 0 && strcmp(AT(const char*, NAMES)[5], "Mystery Land") == 0;
}
static uint8_t *page, *code;
static uint8_t* room_for(const void* f) { // (jmp [rip])
    uint8_t* at = code;
    memcpy(at, "\xFF\x25\0\0\0\0", 6); memcpy(at + 6, &f, 8); code += 16;
    return at;
}
static void names_made(void) { // the outfits' names, by number
    for (int c = 8; c < 8 * KINDS; c++) names[c] = kind_on(c >> 3) && kinds[c >> 3].outfit[c & 7][0] ? kinds[c >> 3].outfit[c & 7] : names[(c & 7) % 6];
}
static void install(void) {
    exe = (uint8_t*)GetModuleHandleW(NULL);
    if (!as_expected() || (page = near_page()) == NULL) {
        fprintf(stderr, LOG "this isn't the version of the game the character loader was made for (or an old character mod is on as well): nothing is changed\n");
        return;
    }
    names = (const char**)page; // (the first half stays open to writing, the second is code)
    memcpy((void*)names, AT(const char*, NAMES), 6 * sizeof(char*));
    names[6] = names[7] = "Black Fur";
    names_made();
    code = page + 0x1000;
    party_jump = room_for((void*)party_chosen); mg_jump = room_for((void*)mg_chosen);
    uint8_t* stubs[COUNT(kDetours)];
    DWORD was;
    for (size_t i = 0; i < COUNT(kDetours); i++) {
        const Detour* d = &kDetours[i];
        stubs[i] = room_for(d->to);
        if (d->old == NULL) continue;
        const uint8_t* rest = exe + d->at + d->n;
        *d->old = code; // its first instructions, then the rest of it
        memcpy(code, d->was, d->n); memcpy(code + d->n, "\xFF\x25\0\0\0\0", 6); memcpy(code + d->n + 6, &rest, 8); code += 32;
    }
    VirtualProtect(page + 0x1000, 0x1000, PAGE_EXECUTE_READ, &was);
    for (size_t i = 0; i < COUNT(kTables); i++) { const int32_t d = reach(page, kTables[i] + 7); put(kTables[i] + 3, &d, 4); }
    for (size_t i = 0; i < COUNT(kDetours); i++) {
        uint8_t jump[5] = { 0xE9 };
        const int32_t d = reach(stubs[i], kDetours[i].at + 5);
        memcpy(jump + 1, &d, 4);
        put(kDetours[i].at, jump, 5);
    }
    for (size_t i = 0; i < COUNT(kPatches); i++) put(kPatches[i].at, kPatches[i].to, kPatches[i].n);
    installed = 1;
    fprintf(stderr, LOG "ready\n");
}
// Places that characters want for themselves: each has a chain, the last comer first, the program's own function at its end.
static struct { uint32_t at; uint8_t n, was[8]; uint8_t *stub, *rest; int count; struct { int kind; void* to; void** old; } by[KINDS]; } places[16];
static void code_put(uint8_t* at, const void* from, size_t n) { // (put() is for the program's own places; the page is before those)
    DWORD was;
    if (VirtualProtect(at, n, PAGE_EXECUTE_READWRITE, &was)) { memcpy(at, from, n); VirtualProtect(at, n, was, &was); FlushInstructionCache(GetCurrentProcess(), at, n); }
}
static void linked(int i) {
    void* next = places[i].rest;
    for (int k = 0; k < places[i].count; k++) { *places[i].by[k].old = next; next = places[i].by[k].to; }
    if (places[i].count) code_put(places[i].stub + 6, &next, 8);
}
static int detour(int kind, uint32_t at, const uint8_t* was, int n, void* to, void** old) {
    int i = 0;
    if (!installed || n < 5 || n > 8 || kind < 0 || kind >= KINDS) return 0;
    while (i < (int)COUNT(places) && places[i].at != at && places[i].at != 0) i++;
    if (i == COUNT(places)) return 0;
    if (places[i].at == 0) {
        for (size_t k = 0; k < COUNT(kDetours); k++) if (at < kDetours[k].at + kDetours[k].n && kDetours[k].at < at + n) return 0; // (the loader's own)
        uint8_t* p = code; uint8_t rest[22]; const uint8_t* on = exe + at + n; const void* none = to;
        memcpy(rest, was, n); memcpy(rest + n, "\xFF\x25\0\0\0\0", 6); memcpy(rest + n + 6, &on, 8);
        if (memcmp(exe + at, was, n) != 0 || p + 48 > page + 0x2000) return 0;
        code_put(p, "\xFF\x25\0\0\0\0", 6); code_put(p + 6, &none, 8); code_put(p + 16, rest, n + 14);
        code += 48;
        places[i].at = at; places[i].n = (uint8_t)n; memcpy(places[i].was, was, n); places[i].stub = p; places[i].rest = p + 16;
    }
    if (places[i].n != n || places[i].count == KINDS) return 0;
    const int first = places[i].count == 0, c = places[i].count++;
    places[i].by[c].kind = kind; places[i].by[c].to = to; places[i].by[c].old = old;
    linked(i);
    if (first) { uint8_t jump[5] = { 0xE9 }; const int32_t d = reach(places[i].stub, at + 5); memcpy(jump + 1, &d, 4); put(at, jump, 5); }
    return 1;
}
static void undone(int kind) { // that character's
    for (int i = 0; i < (int)COUNT(places); i++) {
        int n = 0; const int had = places[i].count;
        for (int k = 0; k < had; k++) if (places[i].by[k].kind != kind) places[i].by[n++] = places[i].by[k];
        if (n == had) continue;
        places[i].count = n;
        if (n == 0) put(places[i].at, places[i].was, 5);
        linked(i);
    }
}
static void uninstall(void) {
    if (!installed) return;
    for (int k = 0; k < KINDS; k++) undone(k);
    installed = 0;
    for (size_t i = 0; i < COUNT(kPatches); i++) put(kPatches[i].at, kPatches[i].was, kPatches[i].n);
    for (size_t i = 0; i < COUNT(kDetours); i++) put(kDetours[i].at, kDetours[i].was, 5);
    for (size_t i = 0; i < COUNT(kTables); i++) { const int32_t d = reach(exe + NAMES, kTables[i] + 7); put(kTables[i] + 3, &d, 4); }
    // (the page stays: a thread may be on its way back through it; what the screen still has of ours does nothing from now on)
    DWORD was;
    const void* f = exe + 0x1DBAB0; // (dressed(): of no effect)
    if (VirtualProtect(page + 0x1000, 0x1000, PAGE_READWRITE, &was)) {
        memcpy((uint8_t*)party_jump + 6, &f, 8); memcpy((uint8_t*)mg_jump + 6, &f, 8);
        VirtualProtect(page + 0x1000, 0x1000, PAGE_EXECUTE_READ, &was);
    }
}
// Whose the model of his being opened is: the last read one's, where it was read just before. Some are read for nobody
// (heads, small ones), or once for all: the game doesn't know whose these are. They go to who was looked up last, or,
// where everybody was before the first, around in the party's order. Once for each model, though every mod may ask.
#define party_chr    AT(int, 0x22E47B0)
#define party_outfit AT(int, 0x23F7580)
static const uint32_t kChanceTime[BASES] = { 21854, 23540 }; // the size of their model in MP1's Chance Time (MP1's files 5/0x9F, 6/0x9F)
#define looked_up(chr) (AT(int, 0x23F77EC)[chr]) // the player with that character looked up last
#define worn_alone(chr) (AT(int, 0x23F7550)[chr]) // what the character wears, where there is one of them
static const uint32_t kTargets[BASES] = { 10142, 10138 }; // ... and of theirs on a target in MP2's Archer-ival (MP2's files 0x27/2, 0x27/5)
static struct { uint32_t model; int had[4]; } seen[64]; // how often each player has had each model in this scene
static int seens, seen_in = -1, models[4];              // how many of them, which scene, and each player's models in all
static void scene_anew(int scene) { seens = 0; seen_in = scene; memset(models, 0, sizeof models); }
enum { DUELS = 49, LAST_ALONE = 71 };
static int round_the_party(uint32_t model, int scene, int base) {
    const int chr = kBases[base], up = looked_up(chr);
    int of[4], n = 0, best = -1, i = 0;
    for (int p = 0; p < 4; p++) if (party_chr[p] == chr) of[n++] = p;
    if (n < 2) return worn_alone(chr);
    if (scene != seen_in) scene_anew(scene);
    if (scene == 0x48 && model == kTargets[base] && up >= 0 && up < 4 && party_chr[up] == chr) return party_outfit[up]; // (each looked up right before)
    while (i < seens && seen[i].model != model) i++;
    if (i == 64) return last_of(base);
    if (i == seens) { seens++; seen[i].model = model; for (int p = 0; p < 4; p++) seen[i].had[p] = 0; }
    // Who has not had this one yet; of those, who has had the fewest of any (in a 1 vs. 3 game the one's is another file, and comes first).
    // In MP3's duels and its games for one (scene: the minigame's number) not everybody plays: a picture there is of somebody who has a model.
    int playing = 0;
    if (model & 0x80000000 && scene >= DUELS && scene <= LAST_ALONE && scene != 0x48) for (int k = 0; k < n; k++) playing |= models[of[k]] > 0;
    for (int k = 0; k < n; k++) {
        const int p = of[k];
        if (playing && models[p] == 0) continue;
        if (best < 0 || seen[i].had[p] < seen[i].had[best] || (seen[i].had[p] == seen[i].had[best] && models[p] < models[best])) best = p;
    }
    // The party's last one is no sign by himself: where all are looked up first, he is always the latest. But the model of MP1's
    // Chance Time (known by its size) is loaded for one player at a time, who was looked up just before.
    const int alone = scene == 0x48 && model == kChanceTime[base];
    if (up >= 0 && up < 4 && !(playing && models[up] == 0) && (alone || up != of[n - 1]) && party_chr[up] == chr && seen[i].had[up] == seen[i].had[best] &&
        models[up] <= models[best]) best = up;
    seen[i].had[best]++;
    if (!(model & 0x80000000)) models[best]++; // (a picture's number has the highest bit)
    return party_outfit[best];
}
// Ultimate itself said whose this model is (last_of()): it counts as one of theirs too.
static void counts_for(int outfit, int chr) {
    int best = -1;
    for (int p = 0; p < 4; p++) if (party_chr[p] == chr && party_outfit[p] == outfit && (best < 0 || models[p] < models[best])) best = p;
    if (best >= 0) models[best]++;
}
static int asked_of(int kind, uint32_t model, int scene, int known) {
    static struct { int asked, answer; uint32_t about; } all[BASES]; // (each base character's models are asked about by its own mods)
    const int which = 1 << kind, base = kind ? base_of(kinds[kind].chr) : 0;
    if (!installed || base < 0) return 0;
    if (known == 2) { scene_anew(scene); memset(all, 0, sizeof all); return 0; }
    #define asked all[base].asked
    #define answer all[base].answer
    #define about all[base].about
    // (The mods ask one after another about the same thing. A picture is known by its number; a model isn't by its size, as the
    // mod before may just have changed it.)
    if (asked & which || (about ^ model) & 0x80000000 || (model & 0x80000000 && about != model)) asked = 0;
    about = model;
    if (asked == 0) {
        if (scene != seen_in) scene_anew(scene);
        answer = known && just_read[base] ? last_of(base) : round_the_party(model, scene, base);
        if (logs < 0) logs = getenv("GREEN_DK_LOG") != NULL; // (tests)
        if (logs) fprintf(stderr, LOG "scene %X opens %u%s: outfit %d\n", scene, model, known ? just_read[base] ? "" : " (again)" : " (other)", answer);
        if (known && just_read[base]) counts_for(last_of(base), kBases[base]);
        if (known) just_read[base] = 0;
    }
    asked |= which;
    return answer;
    #undef asked
    #undef answer
    #undef about
}

// The controller of the party's p-th. (The compiler took that array of Ultimate's apart: the four stand in these places, not in a row.)
static int party_pad(int p) { static const uint32_t k[4] = { 0x23F7590, 0x22E47C0, 0x22E47C8, 0x22E47CC }; return *AT(int, k[p]); }
// What the one with that character at a controller wears: by the party's places (party_pad()), else the first one's.
static int outfit_at(int chr, int pad) {
    int one = 0;
    for (int p = 3; p >= 0; p--) if (party_chr[p] == chr) {
        if (party_pad(p) == pad) return party_outfit[p];
        one = party_outfit[p];
    }
    return one;
}
static int look_now(int chr) { // whose name his is, given now: all of him are that one, or that is who was looked up last (0: plain)
    int kind = -1, same = 1, is = 0;
    for (int p = 0; p < 4; p++) {
        if (party_chr[p] != chr) continue;
        const int k = look_of(party_outfit[p]);
        if (kind >= 0 && k != kind) same = 0;
        kind = k;
        if (looked_up(chr) == p) is = k;
    }
    is = kind < 0 ? 0 : same ? kind : is;
    return is > 0 && is < LOOKS && kind_on(is >> 3) ? is : 0;
}
// Whose look the winners' name is, of those with that character: by the coins each was given for it (MP1's, MP2's or, for g = 2,
// MP3's own numbers). -1: not to be told (nobody yet, or two of them who aren't alike). A duel has places there: 0, 1.
static int winner_look(uint8_t* rdram, int chr, int g) {
    const uint32_t base = *AT(uint32_t, 0x23EFFE0);
    int look = -1;
    for (int p = 0; p < 4; p++) {
        const uint32_t at = g == 0 ? base + 0xF32BA + p * 0x30 : g == 1 ? base + 0xFD2CC + p * 0x34 : 0x800D1110 + p * 0x38;
        #define B_(a) rdram[((a) & 0x1FFFFFFF) ^ 3]
        const int won = (int16_t)(B_(at) << 8 | B_(at + 1));
        if (getenv("GREEN_DK_COINS")) { static int was[3][4]; if (was[g][p] != won) fprintf(stderr, LOG "game %d: player %d (controller %d; there %d %d %d %d) has won %d\n", g, p, B_(0x800D1108 + p * 0x38 + 2), party_pad(0), party_pad(1), party_pad(2), party_pad(3), was[g][p] = won); } // (tests)
        if ((B_(0x800D1108 + p * 0x38 + 3) & 7) != chr || won <= 1) continue;
        const int l = look_of(outfit_at(chr, B_(0x800D1108 + p * 0x38 + 2)));
        if (look >= 0 && l != look) return -1;
        look = l;
        #undef B_
    }
    return look;
}
static int one_look(int chr) { // of all who play that character; different ones of one kind (singers): the kind's first; else 0
    int look = -1;
    for (int p = 0; p < 4; p++) if (party_chr[p] == chr) {
        const int l = look_of(party_outfit[p]);
        if (look >= 0 && l >> 3 != look >> 3) return 0;
        look = look >= 0 && l != look ? look & ~7 : l;
    }
    return look > 0 ? look : 0;
}
static int first_look(int chr) { // (every PC of a match has the same party)
    for (int p = 0; p < 4; p++) if (party_chr[p] == chr && look_of(party_outfit[p])) return look_of(party_outfit[p]);
    return 0;
}
#define BYTE(a) rdram[((a) & 0x1FFFFFFF) ^ 3]
static uint32_t word_at(uint8_t* rdram, uint32_t a) { return BYTE(a) << 24 | BYTE(a + 1) << 16 | BYTE(a + 2) << 8 | BYTE(a + 3); }
static int colour_at(uint8_t* rdram, uint32_t a) { return BYTE(a) << 8 | BYTE(a + 1); }
// MP3's results show a character by their number, so two who play as one (green and brown, or two singers) would look alike.
// The sheet has faces for all eight, of whom four play at most: the first look keeps the character's own place (the plain one
// if there is one), and any other gets that of somebody who isn't playing. 
static int stand_in(int place) {
    int at[4], taken = 0;
    for (int p = 0; p < 4; p++) at[p] = -1, taken |= party_chr[p] >= 0 ? 1 << party_chr[p] : 0;
    #define LOOK(p) look_of(party_outfit[p])
    for (int p = 0; p < 4; p++) if (party_chr[p] >= 0) {
        int first = p;
        for (int q = 3; q >= 0; q--) if (party_chr[q] == party_chr[p] && (LOOK(q) == 0 || (LOOK(first) != 0 && q < first))) first = q;
        for (int q = 0; q < p; q++) if (party_chr[q] == party_chr[p] && LOOK(q) == LOOK(p)) at[p] = at[q];
        if (at[p] < 0 && LOOK(p) == LOOK(first)) at[p] = party_chr[p];
        for (int c = 0; c < 8 && at[p] < 0; c++) if (!(taken >> c & 1)) at[p] = c, taken |= 1 << c;
    }
    return at[place];
}
static int place_at(int pad) { for (int p = 0; p < 4; p++) if (party_chr[p] >= 0 && party_pad(p) == pad) return p; return -1; }
// MP2's messages: Ultimate itself writes " LUIGI " and " PEACH " anew as each message starts (they may be Waluigi's and Daisy's).
// Its program has a letter each in eight instructions (mov byte [..], letter; no text is read), so for whoever has Peach's name
// it is those eight that are changed, and put back.
static void peachs_text(int kind) {
    static const uint32_t kLetter[8] = { 0x14B780, 0x14B79A, 0x14B7B5, 0x14B7D0, 0x14B7E7, 0x14B802, 0x14B81D, 0x14B838 };
    static int now = 0, able = -1;
    char say[9] = " PEACH ";
    if (able < 0) {
        able = 1;
        for (int i = 0; i < 8; i++) if (exe[kLetter[i] - 3] != 0xC6 || exe[kLetter[i]] != (uint8_t)say[i]) able = 0;
    }
    if (!able || kind == now) return;
    now = kind;
    if (kind && strlen(shout(kind)) <= 5) { memset(say, 0, sizeof say); sprintf(say, " %s ", shout(kind)); }
    for (int i = 0; i < 8; i++) put(kLetter[i], &say[i], 1);
}
static int spelled(const char* name, uint8_t* to) {
    const size_t n = strlen(name);
    if (n == 0 || n > 5) return 0;
    for (size_t i = 0; i < n; i++) if (name[i] < 'A' || name[i] > 'Z') return 0;
    memset(to, 0, 12);
    for (size_t i = 0; i < n; i++) to[2 * i] = 0x82, to[2 * i + 1] = (uint8_t)(0x60 + name[i] - 'A');
    return 1;
}
// The two Face Lifts have names of their own for their corners, in letters of two bytes each (0x82, 0x60 + n), 12 bytes a name:
// Peach's, then Luigi's. Hers is changed while everybody with it has one name, and put back.
static void face_lift_named(uint8_t* rdram, uint32_t base, int g, int look) { // (look: 0 for Peach)
    const uint32_t at = base + ((g ? 0x80109B30 : 0x800FC90C) & 0x7FFFFF);
    uint8_t to[12]; int known = 0;
    for (int i = 0; i < 5; i++) if (BYTE(at + 12 + 2 * i) != 0x82 || BYTE(at + 13 + 2 * i) != 0x60 + "LUIGI"[i] - 'A') return; // (not there)
    if (!spelled("PEACH", to)) return;
    for (int l = 0; l < LOOKS && !known; l++) { // (is it one of ours, or hers?)
        uint8_t say[12]; int i = 0;
        if (l && (l < 8 || !kind_on(l >> 3) || kinds[l >> 3].chr != PEACH || look_of(l) != l)) continue;
        if (!spelled(l ? shout(l) : "PEACH", say)) continue;
        while (i < 12 && BYTE(at + i) == say[i]) i++;
        known = i == 12;
    }
    if (look) spelled(shout(look), to); // (a name too long: PEACH stays)
    if (known) for (int i = 0; i < 12; i++) BYTE(at + i) = to[i];
}
// MP1 and MP2 run in memory of their own, and have the names for the letters after their minigames there ("DK WON!"):
// a table of where each is. The characters' are put in the page Ultimate keeps there for itself (0x802F0000), 32 bytes
// for each of kBases.
static int same_there(uint8_t* rdram, uint32_t at, const char* s) { for (;; s++, at++) { if (BYTE(at) != (uint8_t)*s) return 0; if (!*s) return 1; } }
static void theirs_named(uint8_t* rdram, int which) {
    static const uint32_t kPlaces[2] = { 0x800C624C, 0x800CD028 }; // MP1's and MP2's, by character
    static uint32_t all_was[BASES][2];
    uint32_t* was = all_was[which];
    const int chr = kBases[which];
    const uint32_t base = *AT(uint32_t, 0x23EFFE0); // (ultimate_vm.cpp's base, and which game is there)
    const int g = *AT(int, 0x22D7300);
    if (base < 0x80800000 || base >= 0xA0000000 || g < 0 || g > 1) return;
    // The coins may come right after the text: where the name there and the winner's are of one length, it can still be put right.
    const int won = winner_look(rdram, chr, g);
    #define CALLED(l) ((l) ? shout(l) : chr == PEACH ? "PEACH" : "DK")
    if (won >= 0) for (int place = 0; place < (g == 1 && chr == PEACH ? 2 : 1); place++) { // (its place in the page, and in MP2 where Ultimate has its " PEACH ")
        const uint32_t at = place ? base + 0x2F8030 : base + 0x2F0080 + 32 * which;
        char is[16], to[16]; const int n = sprintf(to, g ? " %s " : "%s", CALLED(won));
        for (int l = 0; l < LOOKS; l++) {
            if (l == won || (l && (l < 8 || !kind_on(l >> 3) || kinds[l >> 3].chr != chr || look_of(l) != l))) continue;
            if (sprintf(is, g ? " %s " : "%s", CALLED(l)) == n && same_there(rdram, at, is)) { for (int i = 0; i < n; i++) BYTE(at + i) = (uint8_t)to[i]; break; }
        }
    }
    if (chr == PEACH) { if (g == 1) peachs_text(won >= 0 ? won : look_now(chr)); face_lift_named(rdram, base, g, one_look(chr)); }
    #define THERE(a) (base + ((a) & 0x7FFFFF))
    #define PUT(a, v) do { const uint32_t a_ = (a), v_ = (v); for (int b_ = 0; b_ < 4; b_++) BYTE(a_ + b_) = (uint8_t)(v_ >> (24 - 8 * b_)); } while (0)
    // Not while a message is under way: its letters were made for the name there was, and another length would run over.
    // Each game has eight places for messages: byte 1 says one is there, and its step (0: no letters yet) is a half at +4
    // in MP1's, +8 in MP2's. At step 0 it is just in time: MP1 loads its data anew right when the winner's comes.
    for (int k = 0; k < 8; k++) {
        const uint32_t message = THERE(g ? 0x800F9570 + k * 0x74 : 0x800ED740 + k * 0x68);
        if (getenv("GREEN_DK_SLOTS") && BYTE(message + 1)) fprintf(stderr, LOG "message %d: kind %d there %d step %d name %08X\n", k, BYTE(message), BYTE(message + 1), colour_at(rdram, message + (g ? 8 : 4)), word_at(rdram, THERE(kPlaces[g] + 4 * chr))); // (tests)
        if (BYTE(message + 1) && colour_at(rdram, message + (g ? 8 : 4))) return;
    }
    const uint32_t place = THERE(kPlaces[g] + 4 * chr), now = word_at(rdram, place), page_at = base + 0x2F0080; // (addresses are where they are here)
    if (now < page_at || now >= page_at + 32 * BASES) {
        uint32_t at = now;
        if (now < base || now >= base + 0x400000) return;
        while (BYTE(at) == ' ') at++;
        if (BYTE(at) != (chr == PEACH ? 'P' : 'D') || BYTE(at + 1) != (chr == PEACH ? 'E' : 'K')) return;
        was[g] = now;
    }
    if (was[g] == 0) return;
    const int winner = winner_look(rdram, chr, g);
    int kind = winner >= 0 ? winner : look_now(chr);
    // Two of him in one team, side by side: only the short name fits ("DK DK WINS!"). Who won: halves from +8 (MP2: +12) on.
    if (chr == DONKEY_KONG) for (int k = 0; k < 8; k++) {
        const uint32_t who = THERE(g ? 0x800F9570 + k * 0x74 : 0x800ED740 + k * 0x68);
        const uint32_t first = who + (g ? 12 : 8);
        if (BYTE(who + 1) && colour_at(rdram, first) == DONKEY_KONG && colour_at(rdram, first + 2) == DONKEY_KONG) kind = 0;
    }
    const uint32_t mine = kind ? page_at + 32 * which : was[g];
    if (kind) {
        char say[24];
        const int n = sprintf(say, g ? " %s " : "%s", shout(kind)); // (MP2 has a space on either side)
        for (int i = 0; i <= n; i++) BYTE(mine + i) = (uint8_t)say[i];
    }
    if (now != mine) PUT(place, mine);
}
// void cl_frame(): once a frame. (The loader's own part in the games: loader_n64.c)
__declspec(dllexport) void cl_frame(uint8_t* rdram, Registers* ctx) { (void)ctx; if (installed && *AT(uint32_t, 0x23EFFE0)) for (int b = 0; b < BASES; b++) theirs_named(rdram, b); }
// void cl_scene(scene): one begins, maybe the same again (MP1's and MP2's minigames are all scene 0x48).
static void scene_begins(int scene) { asked_of(0, 0, scene, 2); }
__declspec(dllexport) void cl_scene(uint8_t* rdram, Registers* ctx) { (void)rdram; scene_begins((int)ctx->r[4]); }

// The characters come and go.
static int add(const Character* who) {
    const char* no = NULL; const int k = who->kind;
    if (!installed) return 0;
    if (who->version != LOADER_VERSION) no = "is made for another version of the character loader";
    else if (k < 0 || k >= KINDS || base_of(who->chr) < 0 || (k && (who->outfits < 1 || who->outfits > 6 || who->face == NULL))) no = "doesn't say rightly who it is";
    else if (mods >> k & 1) no = "has the number of a character that is on already";
    if (no) { fprintf(stderr, LOG "%s %s: left out\n", who->mod, no); return 0; }
    if (k) {
        memset(&kinds[k], 0, sizeof kinds[k]);
        kinds[k].chr = who->chr; kinds[k].outfits = who->outfits; kinds[k].flags = who->flags; kinds[k].face = who->face;
        for (int i = 0; i < 8; i++) {
            const int from = who->flags & EACH_A_LOOK && who->of[i].name ? i : 0;
            snprintf(kinds[k].name[i], 16, "%s", who->of[from].name); snprintf(kinds[k].shout[i], 12, "%s", who->of[from].shout);
            snprintf(kinds[k].outfit[i], 24, "%s", who->of[i].outfit ? who->of[i].outfit : who->flags & EACH_A_LOOK ? kinds[k].name[i] : "");
        }
        faces_due |= 1 << k;
    }
    mods |= 1 << k;
    names_made();
    fprintf(stderr, LOG "%s is number %d\n", who->mod, k);
    return 1;
}
static void drop(int kind) { if (kind >= 0 && kind < KINDS) { if (installed) undone(kind); mods &= ~(1 << kind); if (installed) names_made(); } }
static Loader mine;
__declspec(dllexport) const Loader* mpu_loader(void) { return installed ? &mine : NULL; }
static void tell(const Loader* what) { // the characters' libraries that are there already, or still
    HMODULE all[1024]; DWORD size = 0;
    if (!K32EnumProcessModules(GetCurrentProcess(), all, sizeof all, &size)) return;
    for (DWORD i = 0; i < size / sizeof all[0] && i < COUNT(all); i++) {
        void (*to)(const Loader*) = (void (*)(const Loader*))(void*)GetProcAddress(all[i], "character_loader");
        if (to) to(what);
    }
}
BOOL WINAPI DllMain(HINSTANCE dll, DWORD why, LPVOID ending) {
    if (why == DLL_PROCESS_ATTACH) {
        DisableThreadLibraryCalls(dll);
        install();
        if (!installed) return TRUE;
        const Loader it = { LOADER_VERSION, add, drop, scene_begins, asked_of, look_of, shout, outfit_at, look_now, one_look, first_look, winner_look, stand_in, place_at,
                            AT(int, 0x22E47B0), AT(int, 0x23F7580), detour };
        mine = it;
        tell(&mine);
    } else if (why == DLL_PROCESS_DETACH && ending == NULL && installed) { tell(NULL); uninstall(); }
    return TRUE;
}
