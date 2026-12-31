# Each hook keeps a section of its own name, placed with the rest: listed in the linker script (build/mod.ld) from the source.
import re, sys
src = ''.join(open(f).read() for f in sys.argv[1:])
names = ['.recomp_hook%s.%s' % ('_return' if r else '', f) for r, f in re.findall(r'^RECOMP_HOOK(_RETURN)?\("([^"]+)"\)', src, re.M)]
if 'RECOMP_IMPORT(' in src: names += ['.recomp_import.' + m for m in sorted(set(re.findall(r'^RECOMP_IMPORT\("([^"]+)"', src, re.M)))]
s = open('mod.ld').read().replace('    .rodata :', ''.join('    %s : { *(%s) } >extram AT >rom\n' % (n, n) for n in names) + '    .rodata :', 1)
open('build/mod.ld', 'w').write(s)
