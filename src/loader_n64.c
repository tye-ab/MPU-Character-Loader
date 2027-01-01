// The character loader's half in the N64's code: it tells loader.c when a scene ends, and each frame.
#include "modding.h"
typedef int s32;
extern s32 omovl; // the scene
RECOMP_IMPORT(".", void cl_frame(char* names)) // (room for the names of a team in MP3, 4 x 16, and for the players' in lists, 4 x 24)
RECOMP_IMPORT(".", void cl_scene(s32 scene))
// A scene ends: who has had which model is counted anew (even where the next is the same scene once more). Not on omOvlGotoEx,
// which Ultimate has added to itself.
RECOMP_HOOK("omOvlKill") void on_scene_end(void) { cl_scene(omovl); }
// Rockin' Raceway's scoreboard takes its four faces from a sheet by the players' characters (GwPlayer), here and nowhere else: while it does, two who
// play as one character have places of their own there (stand_in(); each character's mod draws its faces in them).
RECOMP_IMPORT(".", void cl_places(s32 on))
RECOMP_HOOK("func_80110C38_rockin_raceway") void on_board_faces(void) { cl_places(1); }
RECOMP_HOOK_RETURN("func_80110C38_rockin_raceway") void after_board_faces(void) { cl_places(0); }
RECOMP_HOOK("GMesExec") void on_frame(void) { static char names[10][16]; cl_frame(names[0]); }
// Who speaks (loader_voices.inl): each model as it is made, and each sound that starts, for a player where the game says whose it is.
typedef short s16;
RECOMP_IMPORT(".", void cl_model(s32 model))
RECOMP_HOOK("Hu3DModelCreate") void on_model(void) { cl_model(-1); }
RECOMP_HOOK_RETURN("Hu3DModelCreate") void after_model(void) { s32 v; __asm__ volatile("move %0, $2" : "=r"(v)); cl_model((s16)v); }
RECOMP_IMPORT(".", void cl_sound(s32 id, s32 player))
RECOMP_HOOK("func_80007080_main") void on_sound(s32 id, s32* options) { cl_sound(id, options ? options[2] - 1 : -1); }
