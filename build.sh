#!/bin/bash
# Builds build/CharacterLoader.nrm (Git Bash). LLVM: the bin folder of an LLVM that has the MIPS target. RECOMPMODTOOL: N64Recomp's RecompModTool.
set -e
cd "$(dirname "$0")"; mkdir -p build
: "${LLVM:?set LLVM to the bin folder of an LLVM with the MIPS target}" "${RECOMPMODTOOL:?set RECOMPMODTOOL to RecompModTool.exe}"
[ -f marioparty3.us.syms.toml ] || { echo "copy marioparty3.us.syms.toml and marioparty3.us.datasyms.toml here first (see README.md)"; exit 1; }
"$LLVM/clang" -target mips -mips2 -mabi=32 -O2 -G0 -mno-abicalls -mno-odd-spreg -mno-check-zero-division -fomit-frame-pointer -ffast-math -fno-unsafe-math-optimizations -fno-builtin -Wall -Wextra -Wno-unused-parameter -Wno-unused-function -nostdinc -ffunction-sections -c src/loader_n64.c -o build/loader_n64.o
python -I mkld.py src/loader_n64.c
"$LLVM/ld.lld" build/loader_n64.o -nostdlib -T build/mod.ld --unresolved-symbols=ignore-all --emit-relocs -e 0 -N -o build/loader.elf
"$RECOMPMODTOOL" loader.toml build
