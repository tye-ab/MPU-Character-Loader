// How a mod's functions are marked for RecompModTool (N64Recomp).
#pragma once
#define RECOMP_IMPORT(mod, func) \
    _Pragma("GCC diagnostic push") _Pragma("GCC diagnostic ignored \"-Wreturn-type\"") \
    __attribute__((noinline, weak, used, section(".recomp_import." mod))) func {} \
    _Pragma("GCC diagnostic pop")
#define RECOMP_HOOK(func) __attribute__((used, section(".recomp_hook." func)))
#define RECOMP_HOOK_RETURN(func) __attribute__((used, section(".recomp_hook_return." func)))
