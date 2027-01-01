// More places on the character screen (a ninth, a tenth: one for each character that is on), made with the program's own functions, as it makes the eight (build_chooser()).
typedef struct { void *page, *head, *button[8], *who[8], *back; } Chooser;
typedef struct { const char* at; uint64_t n; } View; // (std::string_view)
typedef struct { union { char in[16]; char* out; } text; uint64_t n, room; } String; // (std::string)
typedef struct { char *begin, *end, *room; } Bytes; // (std::vector<char>)
#define CALL(rva, ...) ((void* (*)())(exe + (rva)))(__VA_ARGS__)
#define SIZED(rva, e, v) ((void (*)(void*, float, int))(exe + (rva)))(e, v, 1) // (1: dp)
#define PARENT(e) (*(void**)((uint8_t*)(e) + 0x110))
enum { ROOM = 8, NONE = 0, FLEX = 5 };

static struct { void *page, *button, *who; } more[2][KINDS]; // Party's and rooms' screen, Free Play's; for each kind
static void (*party_was)(int);
static void (*mg_was)(int);
static void set_text(void* e, const char* text) {
    const View v = { text, strlen(text) };
    (*(void (***)(void*, const View*))e)[13](e, &v);
}
static void set_color(void* e, uint32_t rgba) { CALL(0x115FA10, e, &rgba); }

// A character was picked: k is 8 * kind for one of ours, who is their base character in that kind's outfits. (The outfit stays.)
static int as_kong(volatile LONG* outfit, int k) {
    const int had = *outfit, base = had >= 8 ? had & 7 : had;
    if (k < 8) { *outfit = base; return k; }
    *outfit = (k & ~7) + (kinds[k >> 3].flags & STARTS_FIRST && had >> 3 != k >> 3 ? 0 : base % outfits_of(k >> 3)); // (picking Miku gives Miku, not another singer)
    return kinds[k >> 3].chr;
}
static void party_chosen(int k) {
    const int p = *AT(int, 0x23F67C4) & 3;
    volatile LONG* outfit = &party_costumes[p];
    if (*AT(int, 0x22D8B98) == ROOM) outfit = ((uint8_t (*)(void))(exe + 0x1C5530))() & 1 ? (volatile LONG*)CALL(0x1DC9B0, p) : AT(volatile LONG, 0x23F6A70) + p;
    k = as_kong(outfit, k);
    choosing = 1;
    party_was(k);
    choosing = 0;
}
static void mg_chosen(int k) { mg_was(as_kong(&mg_costumes[*AT(int, 0x23F6B00) & 3], k)); }

static unsigned faces_due; // a bit for each kind whose faces are still to be made
static void faces_made(void);
static void face_of(int look, char* to) { sprintf(to, "?/mpu_face_%02x", look); } // the menus' picture of a look (the game's own have one letter)
static uint8_t* room_for(const void* f); // a jump to f in the page that stays, for what the screen keeps
static void *party_jump, *mg_jump;
static void (*build_chooser_was)(void*, Chooser*, void*, void (*)(int), void (*)(void));
static void build_chooser(void* ctx, Chooser* c, void* parent, void (*chosen)(int), void (*left)(void)) {
    const int mg = chosen == (void*)(exe + 0x1DF580);
    if (faces_due) faces_made();
    if (!mg && chosen != (void*)(exe + 0x1CFB70)) { build_chooser_was(ctx, c, parent, chosen, left); return; }
    if (mg) mg_was = chosen; else party_was = chosen;
    chosen = (void (*)(int))(mg ? mg_jump : party_jump);
    build_chooser_was(ctx, c, parent, chosen, left);
    memset(more[mg], 0, sizeof more[mg]);
    if (!(mods & ~1u)) return;
    void *row = PARENT(c->button[4]), *first = PARENT(c->button[0]);
    if (row == NULL || row == first || row != PARENT(c->button[7]) || first != PARENT(c->button[3]) || PARENT(row) != PARENT(first)) {
        fprintf(stderr, LOG "the character screen isn't as expected: no place for more characters\n");
        return;
    }
    CALL(0x11600D0, first, 2); CALL(0x11600D0, row, 2); // (both rows in the middle)
    for (int kind = 1, nth = 0; kind < KINDS; kind++) { // the first in the lower row, the second in the upper, ...
        if (!kind_on(kind)) continue;
        uint8_t* b = CALL(0x1A3700, ctx, nth++ % 2 ? first : row, "", 6);
        SIZED(0x115E8F0, b, 0); SIZED(0x115D5E0, b, 0);
        if (*(void**)(b + 0x278) != NULL) ((void (*)(void*, float))(exe + 0x115FDE0))(*(void**)(b + 0x278), 0);
        CALL(0x11605B0, b, 1); CALL(0x11600D0, b, 0);
        SIZED(0x115CEA0, b, 230); SIZED(0x115D060, b, 290); SIZED(0x115D310, b, 290); SIZED(0x115D4F0, b, 290);
        void* place = CALL(0x1A34E0, ctx, b);
        CALL(0x115C8D0, place, 1);
        SIZED(0x115CEA0, place, 210); SIZED(0x115D060, place, 210);
        ((void (*)(void*, float))(exe + 0x1160290))(place, 0);
        String src = { { "" }, 13, 15 };
        face_of(8 * kind, src.text.in);
        void* face = CALL(0x6B150, ctx, place, &src);
        CALL(0x115C8D0, face, 0);
        ((void (*)(void*, float, float))(exe + 0x1DEFE0))(face, 210, 168);
        void* name = CALL(0x1A3600, ctx, b, kinds[kind].name[0], 2);
        void* who = CALL(0x1A3600, ctx, b, "", 1);
        void** looked = (void**)(b + 0x230); // the others' own: larger and its name yellow while it is looked at
        if (looked[7] == NULL) {
            looked[0] = exe + 0x1AB3EB8; looked[1] = ctx; looked[2] = face; looked[3] = name;
            looked[7] = looked;
        }
        void* pressed[8] = { exe + 0x1AB3F58, (void*)chosen, (void*)(uint64_t)(8 * kind) };
        pressed[7] = pressed;
        CALL(0x114E550, b, pressed);
        more[mg][kind].page = c->page; more[mg][kind].button = b; more[mg][kind].who = who;
    }
}

static void (*show_chooser_was)(void*, Chooser*, int, volatile LONG*, uint64_t);
static void show_chooser(void* ctx, Chooser* c, int player, volatile LONG* chars, uint64_t alone) {
    static const uint32_t colours[4] = { 0xFF6E78FF, 0xFFFFBE78, 0xFF50D2FF, 0xFF82EB78 }; // (the players' cards')
    show_chooser_was(ctx, c, player, chars, alone);
    const int mg = chars == mg_players, room = chars == AT(volatile LONG, 0x23F6A40);
    const volatile LONG* outfits = mg ? mg_costumes : room ? AT(volatile LONG, 0x23F6A70) : party_costumes;
    for (int kind = 1; kind < KINDS + BASES; kind++) { // (the new ones, and from KINDS on those they are layered on)
        const int is = kind < KINDS ? kind : 0, chr = kind < KINDS ? kinds[kind].chr : kind - KINDS;
        if (is && (more[mg][is].button == NULL || more[mg][is].page != c->page)) continue;
        char text[64] = "";
        int first = 3, n = 0;
        for (int p = 0; p < ((alone & 0xFF) ? 1 : 4); p++) {
            if ((chars[p] & 7) != chr || fits(chr, outfits[p]) >> 3 != is) continue;
            n += sprintf(text + n, n ? ", %d" : "Player %d", p + 1);
            if (p < first) first = p;
        }
        void* who = is ? more[mg][is].who : c->who[chr];
        set_text(who, n ? text : "\xC2\xA0");
        set_color(who, colours[first]);
    }
    const int is = fits(chars[player & 3], outfits[player & 3]) >> 3;
    if (is && more[mg][is].button != NULL && more[mg][is].page == c->page) {
        CALL(0x1177960, ctx, more[mg][is].button);
        CALL(0x1153AB0, more[mg][is].button);
    }
}

// A player's face on the menus' cards.
static void (*set_src_was)(void*, const View*);
static void set_src(void* image, const View* src) {
    if (faces_due) faces_made();
    if ((mods & ~1u) && src->n == 12 && memcmp(src->at, "?/mpu_face_", 11) == 0 && src->at[11] >= '0' && src->at[11] < '8') {
        const int chr = src->at[11] - '0';
        for (int p = 0; p < 4; p++) {
            const int outfit = image == AT(void*, 0x23F6240)[p] || (p == 0 && image == *AT(void*, 0x23F5B78)) ? party_costumes[p]
                             : image == AT(void*, 0x23F57E0)[p] ? (p == mg_whose ? 8 * mg_kind + mg_costumes[p] % outfits_of(mg_kind) : mg_costumes[p]) // (while he is at his outfit list, the number is the plain one)
                             : image == *AT(void*, 0x22D8370 + 0xB0 * p) ? AT(volatile LONG, 0x23F6A70)[p] : 0;
            const int look = look_of(fits(chr, outfit));
            if (look) { char face[14]; face_of(look, face); const View his = { face, 13 }; set_src_was(image, &his); return; }
        }
    }
    set_src_was(image, src);
}

static void face_again(void) { // (Free Play changes the face only for another character, not for another outfit)
    char face[] = "?/mpu_face_0"; const int p = leaving;
    leaving = -1;
    face[11] = (char)('0' + (mg_players[p] & 7));
    const View src = { face, 12 };
    if (AT(void*, 0x23F57E0)[p]) set_src(AT(void*, 0x23F57E0)[p], &src);
}

// The menus' pictures of the game's own are kept as they are made, and each character makes theirs of them.
static struct { char* rgba; size_t n; uint32_t w, h; } faces[BASES];
static void (*queue_image_was)(const String*, const Bytes*, uint32_t, uint32_t);
static void faces_made(void) {
    for (int kind = 1; kind < KINDS; kind++) {
        const int b = kinds[kind].chr;
        if (!(faces_due >> kind & 1) || !kind_on(kind) || faces[b].rgba == NULL) continue;
        faces_due &= ~(1u << kind);
        for (int k = 0; k < (kinds[kind].flags & EACH_A_LOOK ? kinds[kind].outfits : 1); k++) {
            Bytes copy = { malloc(faces[b].n) };
            if (copy.begin == NULL) return;
            memcpy(copy.begin, faces[b].rgba, faces[b].n);
            copy.end = copy.room = copy.begin + faces[b].n;
            if (faces[b].n >= 4 * (size_t)faces[b].w * faces[b].h) kinds[kind].face((uint8_t*)copy.begin, (int)faces[b].w, (int)faces[b].h, k);
            String his = { { "" }, 13, 15 };
            face_of(8 * kind + k, his.text.in);
            queue_image_was(&his, &copy, faces[b].w, faces[b].h);
            free(copy.begin);
        }
    }
}
static void queue_image(const String* name, const Bytes* pixels, uint32_t w, uint32_t h) {
    queue_image_was(name, pixels, w, h);
    const char* called = name->room >= 16 ? name->text.out : name->text.in;
    if (name->n != 12 || memcmp(called, "?/mpu_face_", 11) != 0) return;
    const int b = called[11] >= '0' && called[11] < '8' ? called[11] - '0' : -1;
    const size_t n = pixels->end - pixels->begin;
    if (b < 0) return;
    char* copy = malloc(n);
    if (copy == NULL) return;
    memcpy(copy, pixels->begin, n);
    free(faces[b].rgba);
    faces[b].rgba = copy; faces[b].n = n; faces[b].w = w; faces[b].h = h;
    for (int kind = 1; kind < KINDS; kind++) if (kind_on(kind) && kinds[kind].chr == b) faces_due |= 1u << kind;
    faces_made();
}
