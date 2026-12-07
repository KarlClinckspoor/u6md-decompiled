#!/usr/bin/env python3
"""The replay DOS build of GAME.EXE (Exhume's runtime/replay/replay.c; Savage Empire's
tools/se/rpbuild.py is the model, Ultima VI's tools/rpbuild.py before it).

    python3 tools/md/rpbuild.py [--out DIR] [--force] [--keep-tree]

It stages GAME.EXE's sources as tools/md/mdbuild.py does (SRC/modules.txt in link order, every
source flattened under a short name, the headers beside them with CRLF line ends, Exhume's
portable.h after the project's), then in headless DOSBox:
  1. builds the normal GAME.EXE exactly as the gate does (objects M000.., Turbo C++ 1.00 or 1.01
     by each file's first lines, -Y, the stub order and TASM's fixup order put back, the overlaid
     modules between /o and /o-, TLINK /m /i on the link date), which must have the original's
     bytes, and keeps its map;
  2. compiles every C module again with -DREPLAY (objects R000..), assembles OSILIB/MOUSERP.ASM
     and OSILIB/DELAYRP.ASM in place of MOUSE.ASM and DELAY.ASM (every other assembly module's
     object is the normal one), compiles Exhume's replay.c with -DREPLAY -DRP_FAR_STORAGE (and
     -Y, as every Turbo C++ 1.00 module of the overlaid program) and assembles its rpfar.asm and
     OSILIB/STACKRP.ASM, and links RGAME.EXE / RGAME.MAP with those three after BSS.ASM: outside
     /o, so the harness stays resident (its segments are of class CODE: they join the code, before
     DGROUP).
Then it compares the two maps: _DATA, _BSS, _BSSEND and every DGROUP public must keep its DGROUP
offset (the harness keeps nothing in DGROUP, so the game's near pointers are the real game's). It
fails, and leaves no GAME.EXE in --out, if anything moved or the normal build is not the original.

The overlays: the hooks in the overlaid modules (cutscene.c's HOOK_EXEC, useact2.c's KEY) make
their code a little longer, so the overlay buffer VROOMM takes from DOS memory, and with it the
farcoreleft() HEAP_init records (RV_FARCORE), differ from the original's. Each recording carries
its own value.

Output (--out, default build/dos/replay): GAME.EXE (the replay build, under the name the game
runs as; also RGAME.EXE), RGAME.MAP, GAMEREF.MAP (the normal build's), BUILD.LOG, build.sha1;
with --keep-tree the whole staged tree in tree/. The build is skipped when build.sha1 names the
same inputs (SRC/, the runtime files it stages, this script); --force builds anyway.

Environment: MD_DOSBOX, MD_DOSTOOLS, as the gate (tools/md/dos.py).
"""
import argparse, hashlib, os, re, shutil, sys, tempfile

os.environ['MD_TARGET'] = 'game'           # target.T, mdcheck.modules(): GAME.EXE's
HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(os.path.dirname(HERE))
sys.path.insert(0, HERE)
import dos, target, tcc, tasmorder, stuborder, mdcheck, mdsym  # noqa: E402

RUNTIME = os.path.join(ROOT, 'exhume', 'runtime')
STAGED_RUNTIME = {  # staged name: path under exhume/runtime
    'REPLAY.C': ('replay', 'replay.c'),
    'RPFAR.ASM': ('replay', 'rpfar.asm'),
}
# the replay build's assembly in place of the normal modules (SRC/OSILIB)
SWAP = {'OSILIB/MOUSE.ASM': 'OSILIB/MOUSERP.ASM', 'OSILIB/DELAY.ASM': 'OSILIB/DELAYRP.ASM'}
STACKRP = 'OSILIB/STACKRP.ASM'


def inputs_key(src):
    """sha1 over everything the build reads but the tools"""
    h = hashlib.sha1()
    files = []
    for d in (src, target.EXHUME_INC):
        for dp, _, fs in os.walk(d):
            for f in fs:
                if not f.upper().endswith(('.OBJ', '.EXE', '.LIB', '.MAP', '.LST')):
                    files.append(os.path.join(dp, f))
    files += [os.path.join(RUNTIME, *p) for p in STAGED_RUNTIME.values()] + [os.path.abspath(__file__)]
    for p in sorted(files):
        h.update(os.path.relpath(p, ROOT).replace('\\', '/').encode() + b'\0')
        h.update(open(p, 'rb').read())
    return h.hexdigest()


def parse_map(path):
    segs, pubs = {}, {}
    txt = open(path, encoding='latin-1').read()
    for m in re.finditer(r'^\s*([0-9A-F]{5})H\s+([0-9A-F]{5})H\s+([0-9A-F]{5})H\s+(\S+)\s+(\S+)', txt, re.M):
        segs.setdefault(m.group(4), (int(m.group(1), 16), int(m.group(3), 16), m.group(5)))
    byval = txt.split('Publics by Value')[1] if 'Publics by Value' in txt else ''
    for m in re.finditer(r'^\s*([0-9A-F]{4}):([0-9A-F]{4})\s+(?:Abs\s+|Idle\s+)?(\S+)', byval, re.M):
        pubs[m.group(3)] = (int(m.group(1), 16), int(m.group(2), 16))
    return segs, pubs


def compare_maps(ref, rp):
    """the DGROUP check: the number of things that moved (0 is a pass)"""
    s0, p0 = parse_map(ref)
    s1, p1 = parse_map(rp)
    base0, base1 = s0['_DATA'][0], s1['_DATA'][0]   # DGROUP's base: _DATA is its first segment
    bad = 0
    for name in ('_DATA', '_BSS', '_BSSEND'):
        a = (s0[name][0] - base0, s0[name][1])
        b = (s1[name][0] - base1, s1[name][1])
        print('%-8s normal off %04X len %04X   replay off %04X len %04X  %s' % (
            name, a[0], a[1], b[0], b[1], 'same' if a == b else 'DIFFERENT'))
        bad += a != b
    g0, g1 = base0 >> 4, base1 >> 4
    d0 = {n: o for n, (s, o) in p0.items() if s == g0}
    d1 = {n: o for n, (s, o) in p1.items() if s == g1}
    moved = [n for n in d0 if d1.get(n) != d0[n]]
    extra = sorted(set(d1) - set(d0))
    print('DGROUP publics: normal %d, replay %d; same offset %d, moved or missing %d, only in replay %d %s' % (
        len(d0), len(d1), len(d0) - len(moved), len(moved), len(extra), extra))
    for n in moved[:20]:
        print('  moved: %s %04X -> %s' % (n, d0[n], '%04X' % d1[n] if n in d1 else 'missing'))
    print('DGROUP paragraph: normal %04Xh, replay %04Xh' % (g0, g1))
    return bad + len(moved) + len(extra) + (not d0)


def compile_lines(path, base, extra=''):
    """the batch lines that compile C source `path`, staged as BASE.C, as mdbuild.py does, with
    `extra` switches after the file's own"""
    fl = mdsym.default_flags(path)
    t = target.T
    tc = 'TC101' if tcc.file_compiler(path) == 'tcpp101' else 'TC'
    if tc == 'TC' and t.get('overlay') and '-Y' not in fl.split() and not tcc.has_inline_asm(path):
        fl += ' -Y'  # overlay support: no code change, a COMENT that TLINK /o requires
    fl += extra
    if tcc.has_inline_asm(path):
        return ['\\%s\\TCC -I\\%s\\INCLUDE %s -S %s.C >> \\BUILD.LOG' % (
                    tc, tc, fl.replace('-c', '').replace('  ', ' '), base),
                '\\TC\\MASM /Mx %s.ASM; >> \\BUILD.LOG' % base]
    if tc == 'TC101':
        return ['\\TC101\\TCC -I\\TC101\\INCLUDE %s %s.C >> \\BUILD.LOG' % (fl, base)]
    return ['TCC -I\\TC\\INCLUDE %s %s.C >> \\BUILD.LOG' % (fl, base)]


def link_lines(objs, nfirst, exe, libs):
    rsp, line = [], ' '.join(objs[:nfirst] + ['\\TC\\LIB\\C0M'])
    for o in objs[nfirst:]:
        if len(line) + len(o) > 100:
            rsp.append(line + '+')
            line = ''
        line += ' ' + o
    rsp.append(line)
    rsp.append('%s,%s,%s' % (exe, exe, ' '.join('\\TC\\LIB\\' + lb for lb in libs)))
    return rsp


def with_overlays(bases, files, ovl_files):
    """the link's objects with /o and /o- around the overlaid modules' (mdbuild.py's)"""
    objs, inov = [], False
    for f, b in zip(files, bases):
        if (f in ovl_files) != inov:
            objs.append('/o' if not inov else '/o-')
            inov = not inov
        objs.append(b)
    if inov:
        objs.append('/o-')
    return objs


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument('--out', default=os.path.join(ROOT, 'build', 'dos', 'replay'))
    ap.add_argument('--force', action='store_true', help='build even when build.sha1 says it is up to date')
    ap.add_argument('--keep-tree', action='store_true', help='also keep the staged tree in OUT/tree')
    a = ap.parse_args()
    out = os.path.abspath(a.out)
    t = target.T
    target.require_exe(t)
    src = t['src']
    for p in list(STAGED_RUNTIME.values()):
        if not os.path.exists(os.path.join(RUNTIME, *p)):
            sys.exit('rpbuild: exhume/runtime/%s is missing: git submodule update --init' % '/'.join(p))
    if not os.path.exists(os.path.join(target.EXHUME_INC, 'portable.h')):
        sys.exit('rpbuild: exhume/runtime/include/portable.h is missing: git submodule update --init')
    key = inputs_key(src)
    stamp = os.path.join(out, 'build.sha1')
    if not a.force and os.path.exists(os.path.join(out, 'GAME.EXE')) and os.path.exists(stamp) \
            and open(stamp).read().strip() == key:
        print('rpbuild: %s is up to date (inputs %s)' % (os.path.join(out, 'GAME.EXE'), key[:12]))
        return 0

    mods = mdcheck.modules()
    files = []
    for m in mods:  # a module with several code segments has one line per segment
        if m[3] not in files:
            files.append(m[3])
    first = list(t.get('link_first', []))
    files = first + files
    if os.path.exists(os.path.join(src, 'BSS.ASM')):
        files.append('BSS.ASM')
    for f in list(SWAP) + list(SWAP.values()) + [STACKRP]:
        if not os.path.exists(os.path.join(src, f)):
            sys.exit('rpbuild: SRC/%s is missing' % f)
    for f in SWAP:
        if f not in files:
            sys.exit('rpbuild: SRC/modules.txt has no %s any more; update SWAP' % f)
    stubs = {o['stub'] for o in target.overlays(t['exe_path'])}
    ovl_files = {m[3] for m in mods if m[0] != '-' and int(m[0], 16) in stubs}
    for f in SWAP:
        if f in ovl_files:
            sys.exit('rpbuild: %s is overlaid: the swap expects resident modules' % f)
    link_name = t.get('link_name', t['exe'].split('.')[0])

    with tempfile.TemporaryDirectory() as tmp:
        c = os.path.join(tmp, 'c')
        os.makedirs(c)
        dos.install_tools(c)
        s = os.path.join(c, 'S')
        os.makedirs(s)
        # the normal build's sources (M000..) and the replay build's (R000.. for every C module
        # and the swapped assembly); every other object is shared
        names = []      # (file, normal base, replay base, ext)
        for k, f in enumerate(files):
            ext = os.path.splitext(f)[1].upper()
            mb = 'M%03d' % k
            dos.crlf(os.path.join(src, f), os.path.join(s, mb + ext))
            rb = mb
            if ext == '.C' or f in SWAP:
                rb = 'R%03d' % k
                dos.crlf(os.path.join(src, SWAP.get(f, f)), os.path.join(s, rb + ext))
            names.append((f, mb, rb, ext))
        dos.crlf(os.path.join(src, STACKRP), os.path.join(s, 'STACKRP.ASM'))
        for name, p in STAGED_RUNTIME.items():
            dos.crlf(os.path.join(RUNTIME, *p), os.path.join(s, name))
        dirs = {os.path.normpath(os.path.join(src, os.path.dirname(f))) for f in files}
        for d in [src] + sorted(dirs) + [target.EXHUME_INC]:
            for dp, _, fs in os.walk(d):
                for fn in fs:
                    if fn.lower().endswith(('.h', '.inc')) and not os.path.exists(os.path.join(s, fn.upper())):
                        dos.crlf(os.path.join(dp, fn), os.path.join(s, fn.upper()))
        if any(tcc.file_compiler(os.path.join(src, f)) == 'tcpp101' for f in files):
            if not os.path.isdir(os.path.join(dos.TOOLS, 'tcpp101')):
                sys.exit('tools/tcpp101 missing: run python3 tools/md/setup.py')
            shutil.copytree(os.path.join(dos.TOOLS, 'tcpp101'), os.path.join(c, 'TC101'))

        lines = ['set PATH=\\TC', 'cd \\S', 'echo ==== normal build >> \\BUILD.LOG']
        for f, mb, rb, ext in names:
            if ext == '.ASM':
                lines.append('\\TC\\MASM /Mx %s; >> \\BUILD.LOG' % mb)
            else:
                lines += compile_lines(os.path.join(src, f), mb)
        lines.append('echo ==== replay build >> \\BUILD.LOG')
        for f, mb, rb, ext in names:
            if rb == mb:
                continue
            if ext == '.ASM':
                lines.append('\\TC\\MASM /Mx %s; >> \\BUILD.LOG' % rb)
            else:
                lines += compile_lines(os.path.join(src, f), rb, ' -DREPLAY')
        lines.append('TCC -I\\TC\\INCLUDE %s -Y -DREPLAY -DRP_FAR_STORAGE REPLAY.C >> \\BUILD.LOG' % t['flags'])
        lines.append('\\TC\\MASM /Mx RPFAR; >> \\BUILD.LOG')
        lines.append('\\TC\\MASM /Mx STACKRP; >> \\BUILD.LOG')
        dos.run(c, lines)
        # TASM's fixup order and the stub order (mdbuild.py), for both builds' objects
        for f, mb, rb, ext in names:
            for b in {mb, rb}:
                path = os.path.join(src, SWAP.get(f, f) if b == rb else f)
                obj = os.path.join(s, b + '.OBJ')
                if not os.path.exists(obj):
                    continue
                if ext == '.ASM' or tcc.has_inline_asm(path):
                    tasmorder.fix(path, obj)
                elif ext == '.C':
                    # the replay object by the normal one's names: code under REPLAY (STACK_JUNK
                    # and the hooks) moves its functions off the comment's offsets
                    ref = os.path.join(s, mb + '.OBJ') if b == rb and rb != mb else None
                    stuborder.fix(path, obj, ref if ref and os.path.exists(ref) else None)
        nfirst = len(first)
        normal = with_overlays([mb for f, mb, rb, ext in names], [f for f, mb, rb, ext in names], ovl_files)
        replay = with_overlays([rb for f, mb, rb, ext in names], [f for f, mb, rb, ext in names], ovl_files) + \
            ['REPLAY', 'RPFAR', 'STACKRP']
        open(os.path.join(s, 'LINK.RSP'), 'w', newline='').write(
            '\r\n'.join(link_lines(normal, nfirst, link_name, t['libs'])) + '\r\n')
        open(os.path.join(s, 'RLINK.RSP'), 'w', newline='').write(
            '\r\n'.join(link_lines(replay, nfirst, 'RGAME', t['libs'])) + '\r\n')
        pre = []
        if t.get('link_date'):
            # TLINK /o writes the date of the link into the overlay data: set DOS's date first
            y, mo, dy = t['link_date']
            open(os.path.join(c, 'SETDATE.COM'), 'wb').write(
                bytes([0xB4, 0x2B, 0xB9, y & 0xFF, y >> 8, 0xBA, dy, mo, 0xCD, 0x21, 0xB8, 0x00, 0x4C, 0xCD, 0x21]))
            pre = ['\\SETDATE']
        dos.run(c, pre + ['set PATH=\\TC', 'cd \\S', 'echo ==== normal link >> \\BUILD.LOG',
                          'TLINK /m /i @LINK.RSP >> \\BUILD.LOG', 'echo ==== replay link >> \\BUILD.LOG',
                          'TLINK /m /i @RLINK.RSP >> \\BUILD.LOG'])

        log = open(os.path.join(c, 'BUILD.LOG'), encoding='latin-1').read() if os.path.exists(os.path.join(c, 'BUILD.LOG')) else ''
        bad = 0
        for l in log.splitlines():
            if (l.startswith(('Error', 'Fatal')) and not l.startswith('Errors')) or 'Undefined symbol' in l or ': error' in l.lower():
                print('log: ' + l)
                bad += 1           # TLINK writes the EXE even with an undefined symbol: a failure
        built = os.path.join(s, link_name + '.EXE')
        orig = open(t['exe_path'], 'rb').read()
        new = open(built, 'rb').read() if os.path.exists(built) else None
        same = new == orig
        print('GAME.EXE (normal) %s' % ('identical to the original' if same else
                                       'MISSING' if new is None else 'DIFFERS from the original'))
        bad += not same
        rg, rmap, gmap = (os.path.join(s, n) for n in ('RGAME.EXE', 'RGAME.MAP', link_name + '.MAP'))
        if not (os.path.exists(rg) and os.path.exists(rmap) and os.path.exists(gmap)):
            print('rpbuild: no RGAME.EXE: the replay link failed (BUILD.LOG in %s)' % out)
            bad += 1
        else:
            bad += compare_maps(gmap, rmap)
        if os.path.exists(out):
            shutil.rmtree(out)
        os.makedirs(out)
        open(os.path.join(out, 'BUILD.LOG'), 'w', encoding='latin-1').write(log)
        for p, n in ((rmap, 'RGAME.MAP'), (gmap, 'GAMEREF.MAP'), (rg, 'RGAME.EXE')):
            if os.path.exists(p):
                shutil.copy(p, os.path.join(out, n))
        if a.keep_tree:
            shutil.copytree(s, os.path.join(out, 'tree'))
            open(os.path.join(out, 'tree', 'NAMES.TXT'), 'w').write(
                '\n'.join('%s %s %s' % (mb, rb, f) for f, mb, rb, ext in names) + '\n')
        if bad:
            print('rpbuild: FAIL: the DGROUP check or the normal build failed; no GAME.EXE in %s' % out)
            return 1
        shutil.copy(rg, os.path.join(out, 'GAME.EXE'))
        open(stamp, 'w').write(key + '\n')
        print('rpbuild: PASS: DGROUP unmoved; RGAME.EXE %d bytes sha1 %s -> %s' % (
            os.path.getsize(rg), hashlib.sha1(open(rg, 'rb').read()).hexdigest(), os.path.join(out, 'GAME.EXE')))
        return 0


if __name__ == '__main__':
    sys.exit(main())
