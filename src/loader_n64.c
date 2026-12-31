// The character loader's half in the N64's code: it tells loader.c when a scene ends, and each frame.
#include "modding.h"
typedef int s32;
extern s32 omovl; // the scene
RECOMP_IMPORT(".", void cl_frame(void))
RECOMP_IMPORT(".", void cl_scene(s32 scene))
// A scene ends: who has had which model is counted anew (even where the next is the same scene once more). Not on omOvlGotoEx,
// which Ultimate has added to itself: a hooked function is made anew from the ROM, and what Ultimate added inside it would be lost.
RECOMP_HOOK("omOvlKill") void on_scene_end(void) { cl_scene(omovl); }
RECOMP_HOOK("GMesExec") void on_frame(void) { cl_frame(); }
