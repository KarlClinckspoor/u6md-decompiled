#!/usr/bin/env python3
"""Build the target from its sources with the original tools in a headless DOSBox, and
compare the result with the original executable byte for byte.

    python3 tools/md/mdbuild.py [--target martian|game] [--keep DIR] [--log]

<SRC>/modules.txt gives the modules in link order (their sources: .c compiled with the
flags of their first line or the target's, by Turbo C++ 1.00 or the 1.01 their first lines
name (tools/md/tcc.py file_compiler), .asm assembled with MASM 3.0 /Mx and their
fixups put in TASM's order, tools/md/tasmorder.py). The link is
    TLINK /m /i [<link_first>] C0M <modules> BSS, <EXE>, <MAP>, <libraries>
with C0M.OBJ and the libraries of Turbo C++ 1.00 (tools/md/setup.py): EMU MATHM CM for
MARTIAN.EXE, OVERLAY CM for GAME.EXE, whose overlaid modules (those whose frame in
modules.txt is an overlay stub) are linked between /o and /o-, compiled with -Y; an
overlaid module's `/* stub order: */` comment puts its publics in the order that gives the
original's stub entries (tools/md/stuborder.py). BSS.ASM, when there is one, lays out the
uninitialised data of all the modules; the target's link_first modules (GAME.EXE:
SEGORDER.ASM) come before C0M. /i ("initialise all segments")
is Origin's: the .EXE holds the uninitialised data and the stack as zeros. An overlaid
program also keeps, in its overlay data, the name the link wrote (the target's link_name:
GAME.EXE was linked as ULTIMA.EXE) and the date of the link (link_date: DOS's date is set
to it first).
"""
import argparse, hashlib, os, shutil, struct, sys, tempfile

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import dos, target, tcc, tasmorder, stuborder, mdcheck, mdsym  # noqa: E402


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('--keep')
    ap.add_argument('--log', action='store_true')
    a = ap.parse_args()
    t = target.T
    target.require_exe(t)
    src = t['src']
    mods = mdcheck.modules()
    missing = [m for m in mods if m[3] == '-']
    if missing:
        sys.exit('%d modules have no source yet (first: frame %s)' % (len(missing), missing[0][0]))
    files = []
    for m in mods:  # a module with several code segments has one line per segment
        if m[3] not in files:
            files.append(m[3])
    first = list(t.get('link_first', []))  # modules linked before C0M
    files = first + files
    if os.path.exists(os.path.join(src, 'BSS.ASM')):
        files.append('BSS.ASM')

    exe = t['exe']
    # the name the link writes (an overlaid program keeps it in its overlay data: GAME.EXE
    # was linked as ULTIMA.EXE)
    out = t.get('link_name', exe.split('.')[0])
    with tempfile.TemporaryDirectory() as tmp:
        c = os.path.join(tmp, 'c')
        os.makedirs(c)
        dos.install_tools(c)
        s = os.path.join(c, 'S')
        os.makedirs(s)
        # every source and header, flattened into one directory under short names
        names = []
        for k, f in enumerate(files):
            base = 'M%03d' % k
            ext = os.path.splitext(f)[1].upper()
            dos.crlf(os.path.join(src, f), os.path.join(s, base + ext))
            names.append((f, base, ext))
        dirs = {os.path.normpath(os.path.join(src, os.path.dirname(f))) for f in files}
        if not os.path.exists(os.path.join(target.EXHUME_INC, 'portable.h')):
            sys.exit('exhume/runtime/include/portable.h is missing: git submodule update --init')
        for d in [src] + sorted(dirs) + [target.EXHUME_INC]:
            for dp, _, fs in os.walk(d):
                for fn in fs:
                    if fn.lower().endswith(('.h', '.inc')) and not os.path.exists(os.path.join(s, fn.upper())):
                        dos.crlf(os.path.join(dp, fn), os.path.join(s, fn.upper()))
        if any(tcc.file_compiler(os.path.join(src, f)) == 'tcpp101' for f in files):
            if not os.path.isdir(os.path.join(dos.TOOLS, 'tcpp101')):
                sys.exit('tools/tcpp101 missing: run python3 tools/md/setup.py')
            shutil.copytree(os.path.join(dos.TOOLS, 'tcpp101'), os.path.join(c, 'TC101'))
        lines = ['set PATH=\\TC', 'cd \\S']
        for f, base, ext in names:
            if ext == '.ASM':
                lines.append('\\TC\\MASM /Mx %s; >> \\BUILD.LOG' % base)
            elif tcc.has_inline_asm(os.path.join(src, f)):
                fl = mdsym.default_flags(os.path.join(src, f))
                tc = 'TC101' if tcc.file_compiler(os.path.join(src, f)) == 'tcpp101' else 'TC'
                lines.append('\\%s\\TCC -I\\%s\\INCLUDE %s -S %s.C >> \\BUILD.LOG' % (
                    tc, tc, fl.replace('-c', '').replace('  ', ' '), base))
                lines.append('\\TC\\MASM /Mx %s.ASM; >> \\BUILD.LOG' % base)
            elif tcc.file_compiler(os.path.join(src, f)) == 'tcpp101':
                # Origin's library C files: Turbo C++ 1.01 (/* compiler: Turbo C++ 1.01 */)
                fl = mdsym.default_flags(os.path.join(src, f))
                lines.append('\\TC101\\TCC -I\\TC101\\INCLUDE %s %s.C >> \\BUILD.LOG' % (fl, base))
            else:
                fl = mdsym.default_flags(os.path.join(src, f))
                if t.get('overlay') and '-Y' not in fl.split():
                    fl += ' -Y'  # overlay support: no code change, a COMENT that TLINK /o requires
                lines.append('TCC -I\\TC\\INCLUDE %s %s.C >> \\BUILD.LOG' % (fl, base))
        dos.run(c, lines)
        for f, base, ext in names:
            if (ext == '.ASM' or tcc.has_inline_asm(os.path.join(src, f))) and os.path.exists(os.path.join(s, base + '.OBJ')):
                tasmorder.fix(os.path.join(src, f), os.path.join(s, base + '.OBJ'))
            elif ext == '.C' and os.path.exists(os.path.join(s, base + '.OBJ')):
                stuborder.fix(os.path.join(src, f), os.path.join(s, base + '.OBJ'))
        stubs = {o['stub'] for o in target.overlays(t['exe_path'])}
        ovl_files = {m[3] for m in mods if m[0] != '-' and int(m[0], 16) in stubs}
        objs, inov = [], False
        for f, base, ext in names:
            if (f in ovl_files) != inov:
                objs.append('/o' if not inov else '/o-')
                inov = not inov
            objs.append(base)
        if inov:
            objs.append('/o-')
        nfirst = len(first)
        rsp, line = [], ' '.join(objs[:nfirst] + ['\\TC\\LIB\\C0M'])
        objs = objs[nfirst:]
        for o in objs:
            if len(line) + len(o) > 100:
                rsp.append(line + '+')
                line = ''
            line += ' ' + o
        rsp.append(line)
        rsp.append('%s,%s,%s' % (out, out,
                                 ' '.join('\\TC\\LIB\\' + lb for lb in t['libs'])))
        open(os.path.join(s, 'LINK.RSP'), 'w', newline='').write('\r\n'.join(rsp) + '\r\n')
        pre = []
        if t.get('link_date'):
            # TLINK /o writes the date of the link into the overlay data: set DOS's date first
            # (a 15-byte program: int 21h function 2Bh, then exit)
            y, mo, dy = t['link_date']
            open(os.path.join(c, 'SETDATE.COM'), 'wb').write(
                bytes([0xB4, 0x2B, 0xB9, y & 0xFF, y >> 8, 0xBA, dy, mo, 0xCD, 0x21, 0xB8, 0x00, 0x4C, 0xCD, 0x21]))
            pre = ['\\SETDATE']
        dos.run(c, pre + ['set PATH=\\TC', 'cd \\S', 'TLINK /m /i @LINK.RSP >> \\BUILD.LOG'])
        log = open(os.path.join(c, 'BUILD.LOG'), encoding='latin-1').read() if os.path.exists(os.path.join(c, 'BUILD.LOG')) else ''
        if a.log:
            print(log)
        for l in log.splitlines():
            if (l.startswith(('Error', 'Fatal')) and not l.startswith('Errors')) or 'Undefined symbol' in l or ': error' in l.lower():
                print(l)
        if a.keep:
            shutil.copytree(s, a.keep, dirs_exist_ok=True)
            open(os.path.join(a.keep, 'NAMES.TXT'), 'w').write('\n'.join('%s %s' % (b, f) for f, b, e in names) + '\n')
        built = os.path.join(s, out + '.EXE')
        if not os.path.exists(built):
            sys.exit('no %s was built' % exe)
        new = open(built, 'rb').read()
    old = open(t['exe_path'], 'rb').read()
    print('%s %d bytes sha1 %s; original %d bytes sha1 %s' % (
        exe, len(new), hashlib.sha1(new).hexdigest(), len(old), hashlib.sha1(old).hexdigest()))
    if new == old:
        print('identical to the original')
        return
    hn, ho = struct.unpack_from('<H', new, 8)[0] * 16, struct.unpack_from('<H', old, 8)[0] * 16
    if new[:hn] != old[:ho]:
        nrel = struct.unpack_from('<H', new, 6)[0], struct.unpack_from('<H', old, 6)[0]
        print('headers/relocations differ (header %x vs %x bytes, %d vs %d relocations)' % (hn, ho, nrel[0], nrel[1]))
    ni, oi = new[hn:], old[ho:]
    diffs = [i for i in range(min(len(ni), len(oi))) if ni[i] != oi[i]]
    print('image: %d vs %d bytes, %d bytes differ' % (len(ni), len(oi), len(diffs)))
    starts = sorted((int(m[0], 16) * 16 + int(m[1], 16), m[3]) for m in mods if m[0] != '-')
    shown, last = 0, -100
    for i in diffs:
        if i - last > 16 and shown < 12:
            mod = '?'
            for st, f in starts:
                if st <= i:
                    mod = f
            print('  at image %05X (%s): %s | original %s' % (i, mod, ni[i:i + 8].hex(), oi[i:i + 8].hex()))
            shown += 1
        last = i
    sys.exit(1)


if __name__ == '__main__':
    main()
