// Part of loader.c: who speaks. A voice comes to the sound's thread as a recording's address and nothing more, so where several play as one
// character (two on Peach, or one beside plain Peach) it is worked out here, once for all mods, or two of them would both answer, or neither.
// It is known by the sound asked for just before (cl_sound): each voice has a number of its own there, and most come with the player. Other sounds
// do too (steps, jumps), so it is learnt which are voices: `voice_of` for each recording the sound it came with, `other` those after which nobody spoke.
// MP1's minigames and MP2's boards name no player with a voice. There it is told by the movements: whoever cries out has as a rule just begun another
// one. So each model is known by its data (a copy of a model has the same) with whose it is, and looked at once a frame.
enum { SOON = 100, RECENT = 16, RECORDINGS = 256, MODELS = 0x800D03F8, MODEL = 0xC0, SEEN = 128, KNOWN = 64, LATE = 50 }; // (SOON and LATE in milliseconds: of older movements about half were wrong)
static struct { int id, chr, outfit; DWORD at; } asked_for[RECENT]; // (at: 0 for none; the game's thread writes, the sound's reads)
static struct { uint32_t at; int id; } voice_of[RECORDINGS]; static uint8_t other[0x1000]; static volatile LONG next_asked;
static struct { uint32_t data; int chr, outfit; } known_as[KNOWN]; static int next_known;
static struct { uint32_t data; int moves; DWORD at; } movers[SEEN]; // (at: when it began what it does now; 0: long ago, or has spoken since)
static int heard_most[4]; // how often each of the party was guessed to have spoken with nothing to tell by
static int tells(void) { static int on = -1; if (on < 0) on = getenv("LOADER_VOICES") != NULL; return on; } // (tests)
static uint32_t ram_word(uint8_t* rdram, uint32_t a) { return *(uint32_t*)(rdram + (a & 0x1FFFFFFC)); }
static uint32_t model_at(uint8_t* rdram, int m) {
    const uint32_t all = ram_word(rdram, MODELS), at = all + m * MODEL;
    return all >= 0x80000000 && at < 0x80800000 - MODEL ? at : 0;
}
static int known(uint32_t data) { for (int k = 0; k < KNOWN && data; k++) if (known_as[k].data == data) return k; return -1; }
// void cl_model(model): one is being made (-1), or was
__declspec(dllexport) void cl_model(uint8_t* rdram, Registers* ctx) {
    const int m = (int)ctx->r[4]; const uint32_t at = m >= 0 && m < SEEN ? model_at(rdram, m) : 0, data = at ? ram_word(rdram, at + 0x64) : 0;
    if (m < 0) { opened_chr = -1; return; }
    int k = known(data);
    if (!data || (k < 0 && opened_chr < 0)) return;
    if (k < 0) { k = next_known; next_known = (next_known + 1) % KNOWN; }
    known_as[k].chr = opened_chr; known_as[k].outfit = opened_outfit; known_as[k].data = data;
}
static void watch_models(uint8_t* rdram) {
    const DWORD now = GetTickCount();
    for (int m = 0; m < SEEN; m++) {
        const uint32_t at = model_at(rdram, m), data = at ? ram_word(rdram, at + 0x64) : 0; const int k = known(data);
        if (k < 0 || known_as[k].chr < 0) { movers[m].data = 0; continue; }
        const uint32_t first = ram_word(rdram, at), second = ram_word(rdram, at + 4); // (its movement: byte 2; the one it goes over into: byte 6, 0xFF for none)
        const int into = second >> 8 & 0xFF, moves = into != 0xFF ? into : first >> 8 & 0xFF;
        if (movers[m].data != data) { movers[m].data = data; movers[m].moves = moves; movers[m].at = 0; }
        else if (movers[m].moves != moves) { movers[m].moves = moves; movers[m].at = now ? now : 1; }
    }
}
static int moved_last(uint8_t* rdram, int chr) { // the outfit of who plays that character and moved last, or -1
    int best = -1; const DWORD now = GetTickCount();
    watch_models(rdram);
    for (int m = 0; m < SEEN; m++) {
        const int k = movers[m].data && movers[m].at && now - movers[m].at < LATE ? known(movers[m].data) : -1;
        if (k >= 0 && known_as[k].chr == chr && (best < 0 || (int32_t)(movers[m].at - movers[best].at) > 0)) best = m;
    }
    if (best < 0) return -1;
    movers[best].at = 0;
    return known_as[known(movers[best].data)].outfit;
}
// void cl_sound(id, player; -1: not told): one starts
__declspec(dllexport) void cl_sound(uint8_t* rdram, Registers* ctx) {
    const int id = (int)ctx->r[4] & 0xFFF, player = (int)ctx->r[5]; const DWORD now = GetTickCount();
    if (!installed) return;
    for (int k = 0; k < RECENT; k++) if (asked_for[k].at && now - asked_for[k].at > SOON) { // (nobody spoke)
        int voice = 0; for (int w = 0; w < RECORDINGS; w++) voice |= voice_of[w].at && voice_of[w].id == asked_for[k].id;
        if (!voice) other[asked_for[k].id] = 1;
        asked_for[k].at = 0;
    }
    if (player < 0 || player > 3) return;
    // The game's own table of players goes by whose turn it is, the party's by seat: the controller is the seat.
    const uint32_t is = 0xD1108 + 0x38 * player; const int seat = rdram[(is + 2) ^ 3] & 3, chr = rdram[(is + 3) ^ 3], p = chr == party_chr[seat] ? seat : player;
    const int k = (int)(InterlockedIncrement(&next_asked) & (RECENT - 1));
    if (tells()) fprintf(stderr, LOG "sound %X for player %d: %d in %d\n", id, player, party_chr[p], party_outfit[p]);
    asked_for[k].at = 0; asked_for[k].id = id; asked_for[k].chr = party_chr[p]; asked_for[k].outfit = party_outfit[p]; asked_for[k].at = now ? now : 1;
}
static int spoke(uint8_t* rdram, int chr, uint32_t recording) {
    int p, n = 0, first = -1, best = -1, had = -1, least = -1, w = 0; const DWORD now = GetTickCount();
    for (p = 0; p < 4; p++) if (party_chr[p] == chr) { if (first < 0) first = party_outfit[p]; else if (party_outfit[p] != first) n = 1; }
    if (first < 0 || !n) return first; // (nobody, or all alike)
    while (w < RECORDINGS - 1 && voice_of[w].at && voice_of[w].at != recording) w++;
    for (int k = 0; k < RECENT; k++) {
        if (!asked_for[k].at || now - asked_for[k].at > SOON || asked_for[k].chr != chr) continue;
        const int id = asked_for[k].id, score = voice_of[w].at == recording && id == voice_of[w].id ? 2 : other[id] ? 0 : 1;
        if (score > had || (score == had && (int32_t)(asked_for[k].at - asked_for[best].at) < 0)) best = k, had = score; // (of two alike the first asked for is the first heard)
    }
    const int moved = moved_last(rdram, chr);
    if (best >= 0) {
        if (tells()) fprintf(stderr, LOG "recording %X: told %d (moved: %d)\n", recording, asked_for[best].outfit, moved);
        voice_of[w].id = asked_for[best].id; voice_of[w].at = recording; other[asked_for[best].id] = 0; asked_for[best].at = 0;
        return asked_for[best].outfit;
    }
    // Not told: who just moved, or else each in turn.
    for (p = 0; p < 4; p++) if (party_chr[p] == chr && (moved < 0 || party_outfit[p] == moved) && (least < 0 || heard_most[p] < heard_most[least])) least = p;
    if (least < 0) return first;
    heard_most[least]++;
    if (tells()) fprintf(stderr, LOG "recording %X: %s %d\n", recording, moved < 0 ? "in turn" : "moved", party_outfit[least]);
    return party_outfit[least];
}
// The mods ask one after another about the same voice: the first one's answer goes for all, till one asks again.
static int speaks(uint8_t* rdram, const Character* who, uint32_t recording) {
    static struct { unsigned asked; uint32_t about; int answer; DWORD at; } last[BASES];
    const int k = kind_of(who), chr = who->chr; const DWORD now = GetTickCount();
    if (k < 0 || !installed) return -1;
    if (last[chr].asked & 1u << k || last[chr].about != recording || now - last[chr].at > SOON) { last[chr].asked = 0; last[chr].about = recording; last[chr].at = now; last[chr].answer = spoke(rdram, chr, recording); }
    last[chr].asked |= 1u << k;
    return last[chr].answer;
}
