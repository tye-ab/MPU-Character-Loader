// The character loader's own page, and the button on the Mods page (ultimate_settings.inl's build_mods()) that leads to it: the guest list. Each character that is on is a ticket; On: they are
// offered on this PC's character screens, Off: they aren't (they stay loaded, so saved parties go on; online they count as not there: identity_of()). At once.
// Made with the program's own functions; the button before its "Open Mods Folder" button. What is off is kept in character_loader_off.txt, beside mods.json.
#include "loader_menu_art.inl"
#define MENU_CTX   ((void*)(exe + 0x22D8628))
#define MODS_PAGE  (*AT(uint8_t*, 0x23F3F90))
#define HIGH(rva, e, v) ((void (*)(void*, float))(exe + (rva)))(e, v)
static void* menu_jump; // to menu_pressed, in the page that stays
static struct { void *button, *back, *face, *badge, *name, *state; int colour; } cards[KINDS];
static void *menu_page, *menu_count, *menu_all; // menu_page: the Mods page our part is on
static int menu_again;
static char ids[KINDS][64]; // the mods of the kinds that weren't given one (Black Fur; those from before 1.1.0)
enum { EVERYBODY = 1000, GO_IN, GO_BACK };
enum { FANNED = 6, PLACES = KINDS - FIRST_GIVEN };
static char turned_away[32][64]; static int turned; // the mods there was no number left for
static struct { void *button, *face[FANNED], *count; int who[FANNED]; } door; // the button on the Mods page that leads to our own
static uint8_t *guests, *guests_first; // our own page, and where it starts
static int inside, going; // on our page; where a press goes

static int is_on(int kind) { return mods >> kind & 1; }
static int is_skin(int kind) { return kind == 0; } // an outfit of one of the game's own, no character: a clothes tag among the Skins, not a ticket
static const char* id_of(int kind) {
    for (int i = 0; i < givens; i++) if (given[i].kind == kind) return given[i].id;
    return kind ? ids[kind] : "mpu_black_fur_dk"; // (he says another name)
}

// --- who is off ---
static char off[64][64]; static int offs = -1;
static FILE* off_file(const wchar_t* how) {
    wchar_t at[1024]; HMODULE dll; FILE* f = NULL;
    if (!GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT, (LPCWSTR)(void*)off_file, &dll)) return NULL;
    const DWORD n = GetModuleFileNameW(dll, at, 900);
    if (n == 0 || n >= 900) return NULL;
    for (int k = 0; k < 2; k++) { wchar_t* s = wcsrchr(at, L'\\'); if (s == NULL) return NULL; *s = 0; } // (the folder over mods)
    wcscat(at, L"\\character_loader_off.txt");
    _wfopen_s(&f, at, how);
    return f;
}
static void offs_read(void) {
    if (offs >= 0) return;
    offs = 0;
    FILE* f = off_file(L"r");
    if (f == NULL) return;
    while (offs < 64 && fscanf(f, "%63s", off[offs]) == 1) offs++;
    fclose(f);
}
static int off_at(const char* id) { offs_read(); for (int i = 0; i < offs; i++) if (strcmp(off[i], id) == 0) return i; return -1; }
static int id_off(const char* id) { return off_at(id) >= 0; }
static int is_off(int kind) { return id_off(id_of(kind)); }
static int online(void) { return (((uint8_t (*)(void))(exe + 0x187B20))() & 1) || (*AT(uint8_t, 0x23F84C1) & 1); } // online::in_room(), or mp_netplay's match_on
static void put_off(int kind, int to) {
    const char* id = id_of(kind); const int i = off_at(id);
    if (to && i < 0 && offs < 64 && id[0]) strcpy(off[offs++], id);
    else if (!to && i >= 0) { if (i != --offs) strcpy(off[i], off[offs]); }
}
static void offs_keep(void) {
    FILE* f = off_file(L"w");
    if (f == NULL) { fprintf(stderr, LOG "who is off couldn't be written down\n"); return; }
    for (int i = 0; i < offs; i++) fprintf(f, "%s\n", off[i]);
    fclose(f);
}

// --- pictures --- (their names: up to 15 letters)
static void art_made(void) {
    static int done = 0;
    static const struct { const char* name; const unsigned char* at; size_t n; } all[] = {
#define ART(x) { "?/mpu_cl_" #x, kArt_##x, sizeof kArt_##x }
        ART(banner), ART(t_r), ART(t_b), ART(t_y), ART(t_g), ART(t_off), ART(t_lit), ART(on), ART(off),
        ART(g_on), ART(g_off), ART(g_lit), ART(h_c), ART(h_s), ART(door), ART(door_l) };
    if (done) return;
    done = 1;
    for (size_t i = 0; i < COUNT(all); i++) {
        String name = { { "" }, strlen(all[i].name), 15 };
        strcpy(name.text.in, all[i].name);
        const Bytes b = { (char*)all[i].at, (char*)all[i].at + all[i].n, (char*)all[i].at + all[i].n };
        CALL(0x11AB3B0, &name, &b);
    }
}
static int face_name(int kind, int asleep, char* to) { // (0: no picture of theirs yet)
    static char made[KINDS][64]; // whose the grey one of each number is
    const int b = kind ? kinds[kind].chr : DONKEY_KONG;
    static int skins; // a bit for each whose picture is there
    if (!asleep && !is_skin(kind)) { face_of(8 * kind, to); return 1; }
    sprintf(to, asleep ? "?/mpu_cl_no_%02x" : "?/mpu_cl_sk_%02x", kind);
    if (asleep ? strcmp(made[kind], id_of(kind)) == 0 : skins >> kind & 1) return 1;
    if (faces[b].rgba == NULL || faces[b].n < 4 * (size_t)faces[b].w * faces[b].h) return 0;
    Bytes copy = { malloc(faces[b].n) };
    if (copy.begin == NULL) return 0;
    memcpy(copy.begin, faces[b].rgba, faces[b].n);
    copy.end = copy.room = copy.begin + faces[b].n;
    if (!is_skin(kind)) kinds[kind].face((uint8_t*)copy.begin, (int)faces[b].w, (int)faces[b].h, 0);
    for (size_t i = 0; !kind && i < (size_t)faces[b].w * faces[b].h; i++) { // Donkey Kong's brown: black
        uint8_t* p = (uint8_t*)copy.begin + 4 * i;
        if (p[0] > p[1] + 18 && p[1] > p[2] && p[1] * 100 < p[0] * 68 && p[1] * 100 > p[0] * 30 && p[0] < 190) { const int l = (p[0] + p[1] + p[2]) / 3; p[0] = (uint8_t)(l * 45 / 100 + 6); p[1] = (uint8_t)(l * 45 / 100 + 6); p[2] = (uint8_t)(l * 55 / 100 + 12); }
    }
    for (size_t i = 0; asleep && i < (size_t)faces[b].w * faces[b].h; i++) {
        uint8_t* p = (uint8_t*)copy.begin + 4 * i; const int l = (p[0] * 77 + p[1] * 150 + p[2] * 29) >> 8;
        p[0] = (uint8_t)(l * 150 / 255 + 14); p[1] = (uint8_t)(l * 152 / 255 + 12); p[2] = (uint8_t)(l * 190 / 255 + 30);
    }
    String name = { { "" }, strlen(to), 15 };
    strcpy(name.text.in, to);
    queue_image_was(&name, &copy, faces[b].w, faces[b].h);
    free(copy.begin);
    if (asleep) strcpy(made[kind], id_of(kind)); else skins |= 1 << kind;
    return 1;
}

// --- the tickets ---
static void classed(void* e, const char* name, int on) {
    String s = { { "" }, strlen(name), 15 };
    strcpy(s.text.in, name);
    ((void (*)(void*, const String*, char))(exe + 0x11530A0))(e, &s, (char)on);
}
static void src_of(void* image, const char* name) { const View v = { name, strlen(name) }; set_src_was(image, &v); }
static void* picture(void* in, const char* name, float x, float y, float w, float h) {
    String s = { { "" }, strlen(name), 15 };
    strcpy(s.text.in, name);
    void* e = CALL(0x6B150, MENU_CTX, in, &s);
    CALL(0x115C8D0, e, 0);
    SIZED(0x115CA30, e, x); SIZED(0x115CB50, e, y); SIZED(0x115CEA0, e, w); SIZED(0x115D060, e, h);
    CALL(0x1164FE0, e, 0); // (not to be pointed at itself)
    return e;
}
static void* line(void* in, const char* text, float y, float w, float size) { // letters in the middle of a ticket
    void* e = CALL(0x1A3600, MENU_CTX, in, text, 1);
    CALL(0x115C8D0, e, 0);
    SIZED(0x115CA30, e, 0); SIZED(0x115CB50, e, y); SIZED(0x115CEA0, e, w);
    SIZED(0x1160E40, e, size); SIZED(0x1161020, e, size * 1.15f);
    CALL(0x11613B0, e, 2); CALL(0x1164FE0, e, 0);
    return e;
}
static void pressed_does(void* button, int what) {
    void* f[8] = { exe + 0x1AB3F58, menu_jump, (void*)(uint64_t)what };
    f[7] = f;
    CALL(0x114E550, button, f);
}
static void door_refresh(void) {
    int chars = 0, skins = 0, away = 0; char text[96], face[24];
    if (door.button == NULL) return;
    for (int k = 0; k < KINDS; k++) if (is_on(k)) { if (is_skin(k)) skins++; else { chars++; away += is_off(k); } }
    for (int i = 0; i < FANNED; i++) if (door.face[i] && face_name(door.who[i], is_off(door.who[i]), face)) src_of(door.face[i], face);
    int n = 0;
    if (chars || !skins) n += sprintf(text + n, chars == 1 ? "%d character" : "%d characters", chars);
    if (skins) n += sprintf(text + n, skins == 1 ? "%s%d skin" : "%s%d skins", n ? ", " : "", skins);
    if (away) n += sprintf(text + n, ", %d asleep", away);
    set_text(door.count, text);
}
static void give_out(void); static void names_made(void); // (loader.c)
static const char* notice; // why the last press did nothing
static void menu_refresh(void) { // (the settings' context is open)
    static const char* const colours[4] = { "?/mpu_cl_t_r", "?/mpu_cl_t_b", "?/mpu_cl_t_y", "?/mpu_cl_t_g" };
    int all = 0, coming = 0;
    if (menu_page == NULL || menu_page != (void*)MODS_PAGE) return;
    for (int kind = 0; kind < KINDS; kind++) {
        if (!is_on(kind) || cards[kind].button == NULL) continue;
        const int not = is_off(kind); char face[24];
        if (is_skin(kind)) src_of(cards[kind].back, not ? "?/mpu_cl_g_off" : "?/mpu_cl_g_on");
        else {
            all++; coming += !not;
            src_of(cards[kind].back, not ? "?/mpu_cl_t_off" : colours[cards[kind].colour & 3]);
        }
        if (face_name(kind, not, face)) src_of(cards[kind].face, face);
        src_of(cards[kind].badge, not ? "?/mpu_cl_off" : "?/mpu_cl_on");
        set_text(cards[kind].state, not ? "Off" : "On");
        set_color(cards[kind].state, not ? 0xFFC8B4B4 : 0xFF4AE3FF);
        set_color(cards[kind].name, not ? 0xFFDCCCCC : 0xFFFFFFFF);
    }
    door_refresh();
    char text[96];
    if (menu_count == NULL) return;
    if (notice) { sprintf(text, "%s", notice); notice = NULL; }
    else if (coming == all) sprintf(text, all == 1 ? "Your guest is coming to the party!" : "All %d guests are coming to the party!", all);
    else if (coming == 0) sprintf(text, "Nobody is coming... Just the original cast tonight.");
    else sprintf(text, "%d of %d guests are coming to the party.", coming, all);
    set_text(menu_count, text);
    set_text(menu_all, coming == all ? "Everyone Off" : "Everyone On");
}
static void menu_pressed(int what) {
    if (!installed) return;
    if (what == GO_IN || what == GO_BACK) { going = what; CALL(0x22EB00); return; }
    if (online()) notice = "Not now: you are playing online."; // (the others were told who is on as the room opened)
    else if (what == EVERYBODY) {
        int all = 0, coming = 0;
        for (int k = 0; k < KINDS; k++) if (is_on(k) && !is_skin(k)) { all++; coming += !is_off(k); }
        for (int k = 0; k < KINDS; k++) if (is_on(k) && !is_skin(k)) put_off(k, coming == all);
    } else if (what >= 0 && what < KINDS && is_on(what)) put_off(what, !is_off(what));
    if (!notice) { offs_keep(); give_out(); names_made(); }
    CALL(0x22EB00); // (refresh_mods() with the page open for changes: ours is done with it)
}
static const char* called(int kind) { return kind ? kinds[kind].name[0] : "Black Fur DK"; }
static void* a_row(void* page, float gap) { return ((void* (*)(void*, int, float, int))(exe + 0x1A3960))(page, 0, gap, 5); }
static void* heading(void* row, const char* name) { // a ribbon, in its row
    void* place = CALL(0x1A34E0, MENU_CTX, row);
    CALL(0x115C8D0, place, 1); SIZED(0x115CEA0, place, 210); SIZED(0x115D060, place, 50); HIGH(0x1160290, place, 0);
    return picture(place, name, 0, -2, 210, 60);
}
static uint8_t* card(void* row, int k, float w, float h, const char* back, const char* lit) {
    uint8_t* b = CALL(0x1A3700, MENU_CTX, row, "", 6);
    classed(b, "mpb", 0); classed(b, "mpb-large", 0); classed(b, "mpb-basic", 0); classed(b, "mpu-art", 1);
    SIZED(0x115D5E0, b, 0); HIGH(0x1160290, b, 0);
    SIZED(0x115CEA0, b, w); SIZED(0x115D060, b, h); SIZED(0x115D310, b, h); SIZED(0x115D4F0, b, h);
    cards[k].button = b;
    cards[k].back = picture(b, back, 0, 0, w, h);
    classed(picture(b, lit, 0, 0, w, h), "mpu-lit", 1);
    pressed_does(b, k);
    return b;
}
static void guests_made(const int* list, int n, int skins);
static void menu_made(void* mods_page) {
    int list[KINDS], n = 0, skins = 0, fan = 0; char face[24];
    memset(cards, 0, sizeof cards); memset(&door, 0, sizeof door);
    menu_page = mods_page; menu_count = menu_all = NULL; inside = 0;
    for (int k = 0; k < KINDS; k++) { // (the characters, by name)
        if (!is_on(k)) continue;
        if (is_skin(k)) { skins++; continue; }
        int i = n++;
        for (; i > 0 && _stricmp(called(list[i - 1]), called(k)) > 0; i--) list[i] = list[i - 1];
        list[i] = k;
    }
    if (faces_due) faces_made();
    art_made();
    // The button: a stage with the first of them on it
    uint8_t* b = CALL(0x1A3700, MENU_CTX, mods_page, "", 6);
    classed(b, "mpb", 0); classed(b, "mpb-large", 0); classed(b, "mpb-basic", 0); classed(b, "mpu-art", 1);
    SIZED(0x115D5E0, b, 0); HIGH(0x1160290, b, 0);
    SIZED(0x115CEA0, b, 940); SIZED(0x115D060, b, 164); SIZED(0x115D310, b, 164); SIZED(0x115D4F0, b, 164);
    door.button = b;
    picture(b, "?/mpu_cl_door", 0, 0, 940, 164);
    classed(picture(b, "?/mpu_cl_door_l", 0, 0, 940, 164), "mpu-lit", 1);
    for (int i = 0; i < n && fan < FANNED; i++) door.who[fan++] = list[i];
    for (int k = 0; k < KINDS && fan < FANNED; k++) if (is_on(k) && is_skin(k)) door.who[fan++] = k;
    const float size = 92, room = 366, apart = fan > 1 ? (room - size) / (float)(fan - 1) : 0, step = apart < 84 ? apart : 84;
    const float from = 534 + (room - size - step * (float)(fan - 1)) / 2;
    for (int i = 0; i < fan; i++) {
        face_name(door.who[i], 0, face);
        door.face[i] = picture(b, face, from + step * i, i % 2 ? 24.0f : 36.0f, size, size);
    }
    door.count = line(b, "", 98, 515, 27);
    pressed_does(b, GO_IN);
    guests_made(list, n, skins);
    menu_refresh();
}
static void guests_made(const int* list, int n, int skins) { // our own page, beside the program's
    void* row; char face[24];
    if (guests == NULL || PARENT(guests) != *AT(void*, 0x23F3F60)) guests = ((void* (*)(void*, int, float, int))(exe + 0x1A3960))(*AT(void*, 0x23F3F60), 1, 14, 2);
    else CALL(0x114FDB0, guests);
    void* const page = guests;
    ((void (*)(void*, float, int))(exe + 0x115CEA0))(page, 100, 2);
    CALL(0x115FEB0, page, NONE);
    guests_first = NULL;
    void* top = CALL(0x1A34E0, MENU_CTX, page);
    CALL(0x115C8D0, top, 1); SIZED(0x115CEA0, top, 980); SIZED(0x115D060, top, 128); HIGH(0x1160290, top, 0);
    picture(top, "?/mpu_cl_banner", 0, -6, 980, 141);
    if (n + skins == 0) { // nobody: three blank tickets
        CALL(0x1A3600, MENU_CTX, page, "The guest list is empty!", 2);
        row = a_row(page, 14);
        for (int i = 0; i < 3; i++) {
            void* blank = CALL(0x1A34E0, MENU_CTX, row);
            CALL(0x115C8D0, blank, 1); SIZED(0x115CEA0, blank, 200); SIZED(0x115D060, blank, 256); HIGH(0x1160290, blank, 0);
            picture(blank, "?/mpu_cl_t_off", 0, 0, 200, 256);
            set_color(line(blank, "?", 30, 200, 120), 0xFFD0B8B8);
            set_color(line(blank, "Your guest", 196, 200, 25), 0xFFD0B8B8);
        }
        CALL(0x1A3600, MENU_CTX, page, "Put MPUCL characters in the mods folder, then start the game again.", 2);
        CALL(0x1A3600, MENU_CTX, page, "They get their ticket here by themselves.", 1);
    }
    // Characters: tickets, as large as they can be in what is left of the page's 1080 in one row, two, ...
    if (n) {
        const float left = (skins ? 580.0f : 720.0f) - (turned ? 50 : 0); // (of the page's 1080)
        float w = 0; int rows = 1;
        for (int r = 1; r <= 4; r++) {
            const int a_row = (n + r - 1) / r; float it = 1500.0f / a_row;
            if (it > 236) it = 236;
            if (it > (left / r - 14) * 360 / 460) it = (left / r - 14) * 360 / 460;
            if (it > w + 4) { w = it; rows = r; }
        }
        if (w < 84) w = 84;
        const float s = w / 360, h = 460 * s;
        row = a_row(page, 22);
        heading(row, "?/mpu_cl_h_c");
        menu_count = CALL(0x1A3600, MENU_CTX, row, "", 2);
        menu_all = ((void* (*)(void*, void*, const char*, int, int))(exe + 0x1AB830))(MENU_CTX, row, "", 2, 0x30);
        SIZED(0x115CEA0, menu_all, 230);
        pressed_does(menu_all, EVERYBODY);
        for (int nth = 0; nth < n; nth++) {
            const int k = list[nth];
            if (nth % ((n + rows - 1) / rows) == 0) row = a_row(page, 2);
            uint8_t* b = card(row, k, w, h, "?/mpu_cl_t_off", "?/mpu_cl_t_lit");
            if (guests_first == NULL) guests_first = b;
            cards[k].colour = nth;
            face_name(k, 0, face);
            cards[k].face = picture(b, face, 56 * s, 36 * s, 248 * s, 248 * s);
            const size_t long_ = strlen(called(k)); float size = 50 * s;
            if (long_ > 9) size = size * 9 / (float)long_;
            cards[k].name = line(b, called(k), 300 * s - size * .6f, w, size);
            cards[k].state = line(b, "On", 356 * s, w, 46 * s);
            cards[k].badge = picture(b, "?/mpu_cl_on", 252 * s, 4 * s, 104 * s, 104 * s);
        }
    }
    // Skins: clothes tags, with whose they are
    if (skins) {
        row = a_row(page, 14);
        heading(row, "?/mpu_cl_h_s");
        for (int k = 0; k < KINDS; k++) {
            if (!is_on(k) || !is_skin(k)) continue;
            uint8_t* b = card(row, k, 372, 126, "?/mpu_cl_g_off", "?/mpu_cl_g_lit");
            if (guests_first == NULL) guests_first = b;
            face_name(k, 0, face);
            cards[k].face = picture(b, face, 68, 14, 92, 92);
            cards[k].name = line(b, "Black Fur", 16, 180, 32);
            void* whose = line(b, "Donkey Kong", 51, 180, 21);
            cards[k].state = line(b, "On", 76, 180, 26);
            SIZED(0x115CA30, cards[k].name, 160); SIZED(0x115CA30, whose, 160); SIZED(0x115CA30, cards[k].state, 160);
            cards[k].badge = picture(b, "?/mpu_cl_on", 322, 2, 46, 46);
        }
    }
    if (turned) {
        char text[120];
        sprintf(text, turned == 1 ? "The party is full: %d more character had to stay outside (there is room for %d)." : "The party is full: %d more characters had to stay outside (there is room for %d).", turned, PLACES);
        CALL(0x1A3600, MENU_CTX, page, text, 1);
    }
    void* leave = CALL(0x1A3700, MENU_CTX, page, "Back", 2);
    pressed_does(leave, GO_BACK);
    if (guests_first == NULL) guests_first = leave;
}
static void looked_at(void* button) { CALL(0x1177960, MENU_CTX, button); CALL(0x1153AB0, button); }
static void go(int in) { // (the settings' context is open)
    inside = in;
    CALL(0x115FEB0, MODS_PAGE, in ? NONE : FLEX);
    CALL(0x115FEB0, guests, in ? FLEX : NONE);
    CALL(0x115FEB0, *AT(void*, 0x23F4060), in ? NONE : FLEX); // (the page's Back: ours has its own)
    looked_at(in ? guests_first : door.button);
}

// --- where it comes in ---
static void (*refresh_mods_was)(void);
static void refresh_mods(void) {
    const int to = going;
    refresh_mods_was(); menu_refresh();
    going = 0;
    if (to && door.button != NULL && menu_page == (void*)MODS_PAGE) go(to == GO_IN);
}
static void back(void) { // settings::back() (ultimate_settings.inl), all of it: its first instructions can't be moved
    const int now = *AT(int, 0x23F4068), from = *AT(int, 0x22D862C);
    if (*AT(uint8_t, 0x23F40E8)) return;                                         // (a button is waited for)
    if (inside && guests != NULL && now == 4) { go(0); return; }                 // from our page to the Mods page
    if (now == 6) { CALL(0x11C4110); ((void (*)(int))(exe + 0x1AE310))(1); }     // Assign Players: to Controls
    else if (now == 7) CALL(0x1A3C40);                                           // a question
    else if (now == 0 || now == from || (now <= 3 && *AT(uint8_t, 0x23F4010))) CALL(0x1A3C60); // closed
    else ((void (*)(int))(exe + 0x1AE310))(0);
}
static void* (*button_was)(void*, void*, const char*, int);
static void* button_made(void* ctx, void* parent, const char* text, int style) {
    if (text == (const char*)(exe + 0x1AE2A74)) menu_made(parent); // "Open Mods Folder"
    return button_was(ctx, parent, text, style);
}
static int is_ours(const String* id) {
    const char* s = id->room >= 16 ? id->text.out : id->text.in;
    if (strcmp(s, "mpu_character_loader") == 0) return 1;
    for (int k = 0; k < KINDS; k++) if (is_on(k) && strcmp(s, id_of(k)) == 0) return 1;
    for (int i = 0; i < turned; i++) if (strcmp(s, turned_away[i]) == 0) return 1;
    return 0;
}
static Bytes* (*mod_details_was)(Bytes*, const String*);
static Bytes* mod_details(Bytes* to, const String* game) { // for the Mods page: without us and the characters, who have their own place there
    enum { EACH = 0xE8 };
    Bytes* all = mod_details_was(to, game);
    if (_ReturnAddress() != (void*)(exe + 0x1ACCED)) return all;
    char* end = all->end; char it[EACH];
    for (char* p = all->begin; p < end; ) {
        if (!is_ours((const String*)p)) { p += EACH; continue; }
        end -= EACH; // (they go to the end, which is then left out: a few letters of memory are lost)
        memcpy(it, p, EACH); memmove(p, p + EACH, end - p); memcpy(end, it, EACH);
    }
    all->end = end;
    return all;
}
// What a room's players compare (mp_netplay's identity_of(): the program, the mods that are on, the settings) leaves out who is off here, so that a player
// who doesn't have them at all can play along. Ours are in the order of their ids: the game wants the same order of
// both, and that depends on who was installed first.
typedef struct { uint8_t kind, pad[7]; String id, version; uint8_t code[16]; String name; } Item; // netplay::GameItem
_Static_assert(sizeof(Item) == 0x78, "GameItem");
static const char* said(const String* s) { return s->room >= 16 ? s->text.out : s->text.in; }
static Bytes* (*identity_of_was)(Bytes*, const String*, int);
static Bytes* identity_of(Bytes* to, const String* game, int rom) {
    enum { MOD = 3 };
    Bytes* set = to; identity_of_was(to, game, rom); // (it gives nothing back: its only caller knows that)
    Item* end = (Item*)set->end; Item* last = NULL;
    for (Item* p = (Item*)set->begin; p < end; ) {
        int away = 0; const char* id = said(&p->id); Item it;
        if (p->kind != MOD || !is_ours(&p->id)) { p++; continue; }
        if (strcmp(id, "mpu_character_loader") != 0) { // (the loader itself always counts: it changes the games' own names and letters a little, with nobody on as well)
            away = 1; // (no number left for it: it does nothing)
            for (int k = 0; k < KINDS; k++) if (is_on(k) && strcmp(id, id_of(k)) == 0) away = is_off(k);
        }
        if (away) { end--; it = *p; memmove(p, p + 1, (char*)end - (char*)p); *end = it; continue; } // (to the end, which is left out: a few letters of memory are lost)
        if (last == NULL) last = p; // (the first of ours)
        for (Item* q = last; q < p; q++) if (is_ours(&q->id) && strcmp(said(&q->id), said(&p->id)) > 0) { it = *q; *q = *p; *p = it; }
        p++;
    }
    set->end = (char*)end;
    for (const Item* p = (const Item*)set->begin; p < end; p++) if (p->kind == MOD) fprintf(stderr, LOG "online: %s %s\n", said(&p->id), said(&p->version));
    return set;
}
static void* (*new_page_was)(int, float);
static void* new_page(int which, float gap) { return menu_again && which == 4 ? MODS_PAGE : new_page_was(which, gap); }
static void (*show_was)(int);
static void show_page(int which) {
    if (inside && guests != NULL) CALL(0x115FEB0, guests, NONE);
    inside = 0;
    if (which == 4 && MODS_PAGE != NULL && menu_page != (void*)MODS_PAGE) { // it was made before the characters were there (on the start page), or for others
        CALL(0x114FDB0, MODS_PAGE);
        *AT(void*, 0x23F4250) = *AT(void*, 0x23F4248); *AT(void*, 0x23F4260) = NULL; // (its buttons)
        menu_again = 1;
        CALL(0x1ACC60);
        menu_again = 0;
        if (menu_page == NULL) menu_page = MODS_PAGE;
    }
    if (which == 4 && door.button != NULL && menu_page == (void*)MODS_PAGE) *AT(void*, 0x23F4040) = door.button; // (looked at first)
    show_was(which);
}
