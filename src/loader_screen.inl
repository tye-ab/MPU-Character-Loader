// More places on the character screen (a ninth, a tenth: one for each character that is on), made with the program's own functions, as it makes the eight (build_chooser()).
typedef struct { void *page, *head, *button[8], *who[8], *back; } Chooser;
typedef struct { const char* at; uint64_t n; } View; // (std::string_view)
typedef struct { union { char in[16]; char* out; } text; uint64_t n, room; } String; // (std::string)
typedef struct { char *begin, *end, *room; } Bytes; // (std::vector<char>)
#define CALL(rva, ...) ((void* (*)())(exe + (rva)))(__VA_ARGS__)
#define SIZED(rva, e, v) ((void (*)(void*, float, int))(exe + (rva)))(e, v, 1) // (1: dp)
#define PARENT(e) (*(void**)((uint8_t*)(e) + 0x110))
enum { ROOM = 8, NONE = 0, FLEX = 5 };

// With up to fourteen on it the character screen keeps its two rows: four of the game's own in each, then ours. With more it has three, with more than twenty-one four,
// of one length (the first ones have one more where it doesn't come out even): the game's eight first, ours straight after them, and everything on it is smaller where that is needed. A
// character has a button in every row there may be, and the one is shown where they stand now (who is on changes while the game runs, and a button can't change rows).
enum { ROWS = 4, ACROSS = 7, WIDEST = ACROSS * 230 + (ACROSS - 1) * 14 };
#define NAME_SIZE 32 // (the two labels' letters: ui_label.cpp)
#define NAME_LINE 37
#define WHO_SIZE 26
#define WHO_LINE 30
static struct { void *page, *row[ROWS]; int rows; struct { void *button, *who; } at[ROWS][KINDS], own[2][4]; } seats[2]; // (own: the game's last four, in the second row and in the first)
static float seat_scale = 1;
static void (*size_face_was)(void*, float, float);
static void size_face(void* face, float place, float size) { // (also as somebody is looked at: larger)
    const float s = place == 210 ? seat_scale : 1; // (210: this screen's alone)
    size_face_was(face, place * s, size * s);
}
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
static int rows_for(int n) { return 8 + n <= 2 * ACROSS ? 2 : 8 + n <= 3 * ACROSS ? 3 : ROWS; } // (n of ours)
static uint8_t* one_seat(void* ctx, void* row, int k, const char* called, void (*chosen)(int), void** label) { // a character's button in that row (k: 8 * kind, or one of the game's eight)
    uint8_t* b = CALL(0x1A3700, ctx, row, "", 6);
    SIZED(0x115E8F0, b, 0); SIZED(0x115D5E0, b, 0);
    if (*(void**)(b + 0x278) != NULL) ((void (*)(void*, float))(exe + 0x115FDE0))(*(void**)(b + 0x278), 0);
    CALL(0x11605B0, b, 1); CALL(0x11600D0, b, 0);
    SIZED(0x115CEA0, b, 230); SIZED(0x115D060, b, 290); SIZED(0x115D310, b, 290); SIZED(0x115D4F0, b, 290);
    void* place = CALL(0x1A34E0, ctx, b);
    CALL(0x115C8D0, place, 1);
    SIZED(0x115CEA0, place, 210); SIZED(0x115D060, place, 210);
    ((void (*)(void*, float))(exe + 0x1160290))(place, 0);
    String src = { { "" }, k < 8 ? 12 : 13, 15 };
    if (k < 8) sprintf(src.text.in, "?/mpu_face_%d", k);
    else face_of(k, src.text.in);
    void* face = CALL(0x6B150, ctx, place, &src);
    CALL(0x115C8D0, face, 0);
    ((void (*)(void*, float, float))(exe + 0x1DEFE0))(face, 210, 168);
    void* name = CALL(0x1A3600, ctx, b, called, 2);
    *label = CALL(0x1A3600, ctx, b, "", 1);
    void** looked = (void**)(b + 0x230); // the others' own: larger and its name yellow while it is looked at
    if (looked[7] == NULL) {
        looked[0] = exe + 0x1AB3EB8; looked[1] = ctx; looked[2] = face; looked[3] = name;
        looked[7] = looked;
    }
    void* pressed[8] = { exe + 0x1AB3F58, (void*)chosen, (void*)(uint64_t)k };
    pressed[7] = pressed;
    CALL(0x114E550, b, pressed);
    CALL(0x115FEB0, b, NONE);
    return b;
}
static void seat_sized(uint8_t* b, void* who, float s) { // everything of a button
    void** looked = (void**)(b + 0x230);
    if (looked[7] != looked) return;
    void *face = looked[2], *name = looked[3], *place = PARENT(face); const float h = 290 * s;
    SIZED(0x115CEA0, b, 230 * s); SIZED(0x115D060, b, h); SIZED(0x115D310, b, h); SIZED(0x115D4F0, b, h);
    SIZED(0x115CEA0, place, 210 * s); SIZED(0x115D060, place, 210 * s);
    size_face(face, 210, 168);
    SIZED(0x1160E40, name, NAME_SIZE * s); SIZED(0x1161020, name, NAME_LINE * s);
    SIZED(0x1160E40, who, WHO_SIZE * s); SIZED(0x1161020, who, WHO_LINE * s);
}
static void seated(Chooser* c, int mg) { // who is on, each to their place: as the screen opens
    int list[KINDS], n = 0, room[ROWS];
    if (seats[mg].page != c->page) return;
    for (int kind = 1; kind < KINDS; kind++) {
        for (int r = 0; r < seats[mg].rows; r++) if (seats[mg].at[r][kind].button) CALL(0x115FEB0, seats[mg].at[r][kind].button, NONE);
        more[mg][kind].button = more[mg][kind].who = NULL;
        if (seats[mg].at[0][kind].button == NULL || is_off(kind)) continue;
        int i = n++;
        for (; i > 0 && _stricmp(kinds[list[i - 1]].name[0], kinds[kind].name[0]) > 0; i--) list[i] = list[i - 1];
        list[i] = kind;
    }
    int rows = rows_for(n);
    if (rows > seats[mg].rows) rows = seats[mg].rows;
    const int all = 8 + n, widest = (all + rows - 1) / rows, first = rows == 2 ? 4 : widest < 8 ? widest : 8; // (first: of the game's eight in the first row)
    for (int r = 0; r < ROWS; r++) {
        room[r] = r >= rows ? 0 : all / rows + (r < all % rows) - (r == 0 ? first : r == 1 ? 8 - first : 0);
        if (r >= 2 && seats[mg].row[r]) CALL(0x115FEB0, seats[mg].row[r], r < rows ? FLEX : NONE);
    }
    const float high = (860.0f - 14 * (rows - 1)) / rows / 290, wide = (WIDEST - 14.0f * (widest - 1)) / widest / 230, was = seat_scale;
    seat_scale = rows == 2 ? 1 : high < wide ? high : wide;
    for (int i = 0; i < 4 && seats[mg].own[1][i].button; i++) {
        const int up = 4 + i < first;
        CALL(0x115FEB0, seats[mg].own[!up][i].button, NONE); CALL(0x115FEB0, seats[mg].own[up][i].button, FLEX);
        c->button[4 + i] = seats[mg].own[up][i].button; c->who[4 + i] = seats[mg].own[up][i].who; // (the game's own code goes by these)
    }
    if (was != 1 || seat_scale != 1) for (int i = 0; i < 8; i++) seat_sized(c->button[i], c->who[i], seat_scale);
    for (int i = 0, r = 0; i < n; i++) {
        while (r < rows - 1 && room[r] <= 0) r++;
        room[r]--;
        void *b = seats[mg].at[r][list[i]].button, *who = seats[mg].at[r][list[i]].who;
        if (was != 1 || seat_scale != 1) seat_sized(b, who, seat_scale);
        CALL(0x115FEB0, b, FLEX);
        more[mg][list[i]].button = b; more[mg][list[i]].who = who;
    }
}
static void (*build_chooser_was)(void*, Chooser*, void*, void (*)(int), void (*)(void));
static void build_chooser(void* ctx, Chooser* c, void* parent, void (*chosen)(int), void (*left)(void)) {
    static const char* const kCalled[4] = { "Wario", "Donkey Kong", "Waluigi", "Daisy" };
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
    void* grid = PARENT(first);
    int list[KINDS], n = 0;
    for (int kind = 1; kind < KINDS; kind++) if (kind_on(kind)) { // (by name)
        int i = n++;
        for (; i > 0 && _stricmp(kinds[list[i - 1]].name[0], kinds[kind].name[0]) > 0; i--) list[i] = list[i - 1];
        list[i] = kind;
    }
    memset(&seats[mg], 0, sizeof seats[mg]);
    seats[mg].page = c->page; seats[mg].row[0] = first; seats[mg].row[1] = row;
    seats[mg].rows = rows_for(n);
    for (int i = 0; i < 4; i++) { seats[mg].own[0][i].button = c->button[4 + i]; seats[mg].own[0][i].who = c->who[4 + i]; }
    for (int i = 0; i < 4 && seats[mg].rows > 2; i++) seats[mg].own[1][i].button = one_seat(ctx, first, 4 + i, kCalled[i], chosen, &seats[mg].own[1][i].who);
    for (int r = 0; r < seats[mg].rows; r++) {
        if (r >= 2) { // another row, made as the program makes its two
            void* e = seats[mg].row[r] = CALL(0x1A34E0, ctx, grid);
            CALL(0x115FEB0, e, NONE); CALL(0x11605B0, e, 0); CALL(0x11600D0, e, 2);
            SIZED(0x1161680, e, 14); CALL(0x11541F0, e, 5);
        }
        for (int i = 0; i < n; i++) {
            seats[mg].at[r][list[i]].button = one_seat(ctx, seats[mg].row[r], 8 * list[i], kinds[list[i]].name[0], chosen, &seats[mg].at[r][list[i]].who);
            more[mg][list[i]].page = c->page;
        }
    }
}

static void (*show_chooser_was)(void*, Chooser*, int, volatile LONG*, uint64_t);
static void show_chooser(void* ctx, Chooser* c, int player, volatile LONG* chars, uint64_t alone) {
    static const uint32_t colours[4] = { 0xFF6E78FF, 0xFFFFBE78, 0xFF50D2FF, 0xFF82EB78 }; // (the players' cards')
    seated(c, chars == mg_players); // (first: the game looks at the button of the one they have)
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
    if (is && !is_off(is) && more[mg][is].button != NULL && more[mg][is].page == c->page) {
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
