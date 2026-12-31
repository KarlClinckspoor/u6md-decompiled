#!/usr/bin/env python3
"""The replay DOS build's commands (docs/PORT_PLAN.md, Phase C; Savage Empire's tools/se/rp.py is
the model, Ultima VI's tools/rp.py before it).

    python3 tools/md/rp.py build [--force]            the replay DOS build (tools/md/rpbuild.py); fails if
                                                      DGROUP moved
    python3 tools/md/rp.py chargen [--force]          the character every session starts from: MARTIAN.EXE's
                                                      character creation run by [_chargen]'s keys (cached)
    python3 tools/md/rp.py stage [--session NAME | --setup "CMD; CMD"]
                                                      the saved game a session starts from: the character
                                                      with its setup (tools/md/mdsave.py commands) applied
    python3 tools/md/rp.py record OUT [--session NAME | --keys "KEYS"] [--setup "CMD; CMD"] [--feed N]
                                      [--timeout S]   record a session in headless DOSBox-X from that
                                                      character; F9, the stop key, is sent after the keys
    python3 tools/md/rp.py replay REC OUT [--timeout S]   replay REC (a RECORD.OUT) in DOSBox-X
    python3 tools/md/rp.py check OUT [--session NAME | --keys "KEYS" | --rec REC]
                                                      record (or take REC), replay it twice, compare the
                                                      recording with the first replay, the two replays,
                                                      and their saved games
    python3 tools/md/rp.py compare A B                two STATE.OUT files (or run directories), exhume.toml's
                                                      masks (Exhume's replay.py compare --same-build)
    python3 tools/md/rp.py show STATE [PNGDIR]        a dump's checkpoints, each one's screen as a PNG
    python3 tools/md/rp.py log REC                    what a recording holds

Every run copies your game folder ([replay] data: $MD_GAMEDATA or gamedata/MARTIAN) to a scratch
C:, puts the replay build there as GAME.EXE and the character's saved game over it, and runs
DOSBox-X headless on tests/replay/dosbox-x.conf with one batch: [replay] dos_env set in order,
then for a recording KEYFEED.COM loaded high (tools/md/keyfeed.py, mode bios: each key offered
after N of the game's own keyboard polls, and a fixed time of day, so a fixed seed) and GAME.EXE,
for a replay REPLAY.IN beside GAME.EXE and GAME.EXE alone. The program loads at the same segment
in both. The replay build records when there is no REPLAY.IN and replays when there is one
(Exhume's replay.c); it writes STATE.OUT either way.

compare, show and log are Exhume's tools/replay.py with --config exhume.toml.

The port's commands (docs/PORT_PLAN.md, Phases E and I):

    python3 tools/md/rp.py port REC OUT               replay REC in the port (--dos-replay) from the saved
                                                      game DOS ran it from, and compare its dumps and saved
                                                      game with the recording's
    python3 tools/md/rp.py port-record OUT NAME [--enhance LIST]
                                                      record session NAME in the port, its keys typed as
                                                      KEYFEED.COM types them in DOS, with enhancements on
    python3 tools/md/rp.py suite [OUT] [--only NAME...] [--dos]
                                                      port for every session of sessions.toml against its
                                                      DOS recording (build/rp/NAME/rec, recorded with check
                                                      when missing, or always with --dos)
    python3 tools/md/rp.py golden [--only NAME...]    the goldens from DOSBox-X: each session's recording
                                                      (tests/replay/NAME.rec) replayed twice in DOS, digests
                                                      to tests/replay/golden/ (tools/md/mdgolden.py)
    python3 tools/md/rp.py verify [OUT] [--only NAME...]
                                                      the port against the goldens, no DOS needed (CI): the
                                                      suite's checks, the screen sessions, port-chargen,
                                                      port-switch and port-orphans
    python3 tools/md/rp.py port-build                 build the port (Release; MSYS2 on Windows; MD_PORT names
                                                      a ready executable instead)
    python3 tools/md/rp.py port-dgroup [--nm NM]      port/game/dgroup_port.c and exhume.toml's generated masks
                                                      again, from a Linux build's symbols (port/tools/gen_dgroup.py)

Environment: MD_DOSBOX_X or EXHUME_DOSBOX_X (a DOSBox-X; else dosbox-x on PATH, tools/Dosbox-X,
../u6-decompiled/tools/Dosbox-X, or the snap's), MD_GAMEDATA. Needs Python 3.11+.
"""
import argparse, datetime, hashlib, json, os, shutil, struct, subprocess, sys, tempfile, time, tomllib
sys.dont_write_bytecode = True

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(os.path.dirname(HERE))
EXHUME_TOOLS = os.path.join(ROOT, 'exhume', 'tools')
CONFIG = os.path.join(ROOT, 'exhume.toml')
SESSIONS = os.path.join(ROOT, 'tests', 'replay', 'sessions.toml')
WORK = os.path.join(ROOT, 'build', 'dos', 'replay')     # the replay build ([replay] work)
STAGE = os.path.join(ROOT, 'build', 'dos', 'stage')     # the character's saved game
sys.path.insert(0, HERE)
import keyfeed  # noqa: E402

# OBJLIST: the objects' arrays (1CF1h bytes), then the game state block (62h bytes: gamestat.c,
# IsOnQuest .. GameStateEnd). MARTIAN.EXE's OBJHDR.ASM: 0BF6h PlayerIsFemale, 0BF7h AvatarPortrait
# in the block, which starts at 0BC0h there
OBJLIST_PORTRAIT = 0x1CF1 + (0x0BF7 - 0x0BC0)
OBJLIST_NAME = 0xF00                                   # Names[0], the Avatar's (12 letters at most)


def cfg():
    return tomllib.load(open(CONFIG, 'rb'))['replay']


def dosbox_x():
    for p in (os.environ.get('MD_DOSBOX_X'), os.environ.get('EXHUME_DOSBOX_X'), shutil.which('dosbox-x'),
              os.path.join(ROOT, 'tools', 'Dosbox-X', 'dosbox-x.exe'),
              os.path.join(os.path.dirname(ROOT), 'u6-decompiled', 'tools', 'Dosbox-X', 'dosbox-x.exe'),
              '/snap/bin/dosbox-x'):
        if p and os.path.exists(p):
            return os.path.abspath(p)
    sys.exit('rp: no DOSBox-X (set MD_DOSBOX_X)')


def gamedata():
    d = os.environ.get('MD_GAMEDATA') or os.path.join(ROOT, 'gamedata', 'MARTIAN')
    if not os.path.exists(os.path.join(d, 'GAME.EXE')):
        sys.exit('rp: no GAME.EXE in the game folder %s (set MD_GAMEDATA)' % d)
    return d


def tmp_base():
    """under the home folder off Windows, where a snap DOSBox-X can see it"""
    if os.name == 'nt':
        return None
    d = os.path.expanduser('~/tmp')
    os.makedirs(d, exist_ok=True)
    return d


def exhume(*args):
    """exhume/tools/replay.py --config exhume.toml ARGS, from the repository's root, by way of
    tools/md/mdreplay.py, which reads dumps larger than memory (the session quest's)"""
    cmd = [sys.executable, os.path.join(HERE, 'mdreplay.py')] + [str(a) for a in args]
    return subprocess.run(cmd, cwd=ROOT, env=dict(os.environ, PYTHONDONTWRITEBYTECODE='1')).returncode


def session(name, private=False):
    s = tomllib.load(open(SESSIONS, 'rb'))
    if name not in s or (name.startswith('_') and not private):
        sys.exit('rp: no session %s in %s (there are: %s)' % (name, SESSIONS, ' '.join(n for n in s if not n.startswith('_'))))
    return s[name]


def session_keys(s):
    """a session's key script: its `keys`, or its `keys_file` (tests/replay/FILE: a line GAP:AX for
    each key, GAP polls and the BIOS's AX in hex, and # notes)"""
    if 'keys_file' not in s:
        return s['keys']
    with open(os.path.join(os.path.dirname(SESSIONS), s['keys_file'])) as f:
        lines = [x.strip().split(':') for x in f if x.strip() and not x.startswith('#')]
    return ' '.join('x:%s/%s' % (ax, gap) for gap, ax in lines)


def sha1(path):
    return hashlib.sha1(open(path, 'rb').read()).hexdigest()


def build(force=False):
    args = [sys.executable, os.path.join(HERE, 'rpbuild.py'), '--out', WORK] + (['--force'] if force else [])
    return subprocess.run(args, cwd=ROOT).returncode


def run_dosbox(g, bat, timeout):
    """runs BAT (lines) in DOSBox-X, headless, on tests/replay/dosbox-x.conf, with g as C:; the
    seconds taken, or None on a timeout"""
    open(os.path.join(g, 'RUN.BAT'), 'w', newline='').write('\r\n'.join(bat + ['']))
    cf = os.path.join(os.path.dirname(g), 'run.conf')
    shutil.copy(os.path.join(ROOT, cfg()['dosbox_conf']), cf)
    args = [dosbox_x(), '-defaultconf', '-conf', cf, '-silent', '-fastlaunch', '-nogui', '-nomenu']
    args += os.environ.get('RP_DOSBOX_ARGS', '').split()
    for c in ('mount c "%s"' % g, 'c:', 'call RUN.BAT', 'exit'):
        args += ['-c', c]
    t0 = time.time()
    try:
        subprocess.run(args, cwd=g, env=dict(os.environ, SDL_VIDEODRIVER='dummy', SDL_AUDIODRIVER='dummy'),
                       stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL, timeout=timeout)
    except subprocess.TimeoutExpired:
        return None
    return time.time() - t0


def names_in(d):
    return {n.upper(): n for n in os.listdir(d)}


def chargen(force=False):
    """the saved game every session starts from: MARTIAN.EXE's character creation, run in DOSBox-X
    from a fresh copy of the game with [_chargen]'s arguments and keys, typed by KEYFEED.COM in mode
    dos (Turbo C's kbhit and getch), with a fixed date and time. Its SAVEGAME/OBJLIST goes to
    build/dos/stage, cached by a sha1 over its inputs; fails if the script's objlist_sha1 is given
    and differs."""
    s = session('_chargen', private=True)
    d = [int(x) for x in s['date'].split('-')]
    dow = (datetime.date(*d).weekday() + 1) % 7                      # DOS: 0 is Sunday
    clock = tuple(int(x) for x in s['time'].split(':'))
    com = keyfeed.code(keyfeed.parse_keys(s['keys'], s.get('gap', 30)), (d[0], d[1], d[2], dow), clock,
                       tick=s.get('tick', 0))[1]
    data = gamedata()
    objlist = os.path.join(STAGE, 'SAVEGAME', 'OBJLIST')
    if not force and os.path.exists(objlist) and s.get('objlist_sha1') and sha1(objlist) == s['objlist_sha1']:
        return STAGE
    h = hashlib.sha1()
    for part in (com, s.get('args', '').encode(), open(os.path.join(data, 'MARTIAN.EXE'), 'rb').read(),
                 open(os.path.join(data, 'SAVEGAME', 'OBJLIST'), 'rb').read(),
                 open(os.path.join(ROOT, cfg()['dosbox_conf']), 'rb').read(), open(dosbox_x(), 'rb').read(64 << 10)):
        h.update(hashlib.sha1(part).digest())
    key = h.hexdigest()
    stamp = STAGE + '.sha1'
    if not force and os.path.exists(objlist) and os.path.exists(stamp) and open(stamp).read().strip() == key:
        return STAGE
    tmp = tempfile.mkdtemp(prefix='mdchr-', dir=tmp_base())
    try:
        g = os.path.join(tmp, 'c')
        shutil.copytree(data, g)
        open(os.path.join(g, 'KEYFEED.COM'), 'wb').write(com)
        print('rp: character creation: MARTIAN.EXE %s, %d keys from [_chargen]' % (s.get('args', ''), len(s['keys'].split())))
        secs = run_dosbox(g, ['KEYFEED.COM', ('MARTIAN.EXE ' + s.get('args', '')).strip(), 'echo done > DONE.TXT'],
                          s.get('timeout', 300))
        n = names_in(g)
        if secs is None or 'DONE.TXT' not in n:
            sys.exit('rp: character creation did not finish (%s): the key script no longer fits MARTIAN.EXE'
                     % ('timeout' if secs is None else 'MARTIAN.EXE did not exit'))
        made = os.path.join(g, 'SAVEGAME', 'OBJLIST')
        got = sha1(made)
        if open(made, 'rb').read()[OBJLIST_PORTRAIT] == 0:
            sys.exit('rp: character creation ran, but OBJLIST has no character (AvatarPortrait 0)')
        shutil.rmtree(STAGE, ignore_errors=True)
        os.makedirs(os.path.dirname(objlist))
        shutil.copy(made, objlist)
    finally:
        shutil.rmtree(tmp, ignore_errors=True)
    name = open(objlist, 'rb').read()[OBJLIST_NAME:OBJLIST_NAME + 13].split(b'\0')[0].decode('latin-1')
    print('rp: character creation took %.0f s: %s, OBJLIST sha1 %s' % (secs, name, got))
    if s.get('objlist_sha1') and got != s['objlist_sha1']:
        os.remove(objlist)
        sys.exit('rp: FAIL: OBJLIST sha1 %s, expected %s ([_chargen] objlist_sha1)' % (got, s['objlist_sha1']))
    open(stamp, 'w').write(key + '\n')
    return STAGE


def stage_run(stage):
    """a scratch game folder with the replay build and the stage: (tmp, g)"""
    tmp = tempfile.mkdtemp(prefix='mdrp-', dir=tmp_base())
    g = os.path.join(tmp, 'c')
    shutil.copytree(gamedata(), g)
    shutil.copy(os.path.join(WORK, 'GAME.EXE'), os.path.join(g, 'GAME.EXE'))
    shutil.copytree(stage, g, dirs_exist_ok=True)
    return tmp, g


def env_lines():
    c = cfg()
    return ['set %s' % e for e in c['dos_env']] + ['set %s=%s' % (k, os.environ[k]) for k in c['env'] if os.environ.get(k)]


def collect(g, out):
    """the run's output files and its saved game into out"""
    c = cfg()
    n = names_in(g)
    for f in c['out_files']:
        if f in n:
            shutil.copy(os.path.join(g, n[f]), os.path.join(out, f))
    for d in c['saves']:
        if d.upper() in n and os.path.isdir(os.path.join(g, n[d.upper()])):
            shutil.rmtree(os.path.join(out, d), ignore_errors=True)
            os.makedirs(os.path.join(out, d))
            for f in os.listdir(os.path.join(g, n[d.upper()])):
                shutil.copy(os.path.join(g, n[d.upper()], f), os.path.join(out, d, f.upper()))


def clean_out(out):
    os.makedirs(out, exist_ok=True)
    for f in cfg()['out_files'] + ['keys.txt']:
        if os.path.exists(os.path.join(out, f)):
            os.remove(os.path.join(out, f))
    shutil.rmtree(os.path.join(out, 'SAVEGAME'), ignore_errors=True)


def game_line(args):
    return 'GAME.EXE' + (' ' + args if args else '')


def rec_args(rec):
    """the GAME.EXE arguments a recording was made with (args.txt beside it), '' if none"""
    p = os.path.join(os.path.dirname(os.path.abspath(rec)), 'args.txt')
    return open(p).read().strip() if os.path.exists(p) else ''


def rec_setup(rec):
    """the saved game's setup a recording was made from (setup.txt beside it), '' if none"""
    p = os.path.join(os.path.dirname(os.path.abspath(rec)), 'setup.txt')
    return open(p).read().strip() if os.path.exists(p) else ''


# a session's `setup`: changes to the character's saved game (rp.py chargen's) before it runs, as
# Ultima VI's sessions make them: tools/md/mdsave.py commands separated by ';' (or a TOML list of
# them), e.g. "teleport 408 620 0; give avatar 0x39 50; set Time_H 20". A word that names one of
# SETUPS stands for its commands. The stage is build/dos/stage-HASH, cached by a sha1 of the
# commands, the character's OBJLIST and mdsave.py; DOS's runs and the port's start from it.
SETUPS = {}


def setup_commands(setup):
    """a setup's mdsave commands: SETUPS names expanded"""
    if isinstance(setup, (list, tuple)):
        setup = '; '.join(setup)
    out = []
    for c in (x.strip() for x in setup.split(';')):
        if not c:
            continue
        if c in SETUPS:
            out += SETUPS[c]
        else:
            out.append(c)
    return out


def setup_text(setup):
    """a setup as one line (setup.txt beside a recording)"""
    return '; '.join(setup) if isinstance(setup, (list, tuple)) else setup


def stage_for(setup):
    """the stage directory for a setup ('' or mdsave commands): rp.py chargen's, changed"""
    sys.path.insert(0, HERE)
    import mdsave
    base = chargen()
    cmds = setup_commands(setup)
    if not cmds:
        return base
    h = hashlib.sha1('\n'.join(cmds).encode())
    h.update(open(os.path.join(base, 'SAVEGAME', 'OBJLIST'), 'rb').read())
    h.update(open(os.path.join(HERE, 'mdsave.py'), 'rb').read())
    key = h.hexdigest()
    d = base + '-' + key[:10]
    stamp = d + '.sha1'
    if os.path.isdir(d) and os.path.exists(stamp) and open(stamp).read().strip() == key:
        return d
    shutil.rmtree(d, ignore_errors=True)
    shutil.copytree(base, d)
    files = mdsave.edit(d, cmds, base=gamedata())
    print('rp: setup: %d commands, wrote %s in %s' % (len(cmds), ' '.join(files), d))
    open(stamp, 'w').write(key + '\n')
    return d


def record(out, keys, feed=40, timeout=600, stage=None, args='', setup=''):
    """records KEYS, then the stop key, into OUT (RECORD.OUT, STATE.OUT, the saved game), typed by
    KEYFEED.COM in mode bios at the game's own key polls, `feed` polls apart unless a key says
    KEY/GAP. args: GAME.EXE's command line, kept in OUT/args.txt for the replays"""
    if build():
        return 1
    stop = cfg().get('stop_key', 'F9').lower()
    keys = keys.split()
    if stop in [k.lower() for k in keys]:
        sys.exit('rp: the keys contain the stop key %s; it is sent after them' % stop)
    keys.append(stop)
    stage = stage or stage_for(setup)
    out = os.path.abspath(out)
    clean_out(out)
    tmp, g = stage_run(stage)
    try:
        com = keyfeed.code(keyfeed.parse_keys(' '.join(keys), feed, 'bios'), mode='bios')[1]
        open(os.path.join(g, 'KEYFEED.COM'), 'wb').write(com)
        print('rp: recording %d keys typed by KEYFEED.COM, %d polls apart: %s' % (
            len(keys), feed, ' '.join(keys if len(keys) <= 400 else keys[:20] + ['...'])))
        # LH: in an upper memory block, so that conventional memory is as in a replay
        secs = run_dosbox(g, env_lines() + ['lh KEYFEED.COM', game_line(args), 'echo done > DONE.TXT'], timeout)
        print('rp: DOSBox-X ran %s; the game %s' % ('until the timeout' if secs is None else '%.0f s' % secs,
                                                    'exited' if 'DONE.TXT' in names_in(g) else 'did NOT exit'))
        collect(g, out)
        open(os.path.join(out, 'keys.txt'), 'w').write('feed %d\n%s\n' % (feed, ' '.join(keys)))
        open(os.path.join(out, 'args.txt'), 'w').write(args + '\n')
        open(os.path.join(out, 'setup.txt'), 'w').write(setup_text(setup) + '\n')
    finally:
        shutil.rmtree(tmp, ignore_errors=True)
    if not os.path.exists(os.path.join(out, 'RECORD.OUT')) or not os.path.getsize(os.path.join(out, 'RECORD.OUT')):
        print('rp: no RECORD.OUT: the recording did not reach the stop key')
        return 1
    exhume('log', os.path.join(out, 'RECORD.OUT'))
    return 0


def replay(rec, out, timeout=600, stage=None, args=None):
    """replays REC (a RECORD.OUT) into OUT (STATE.OUT, the saved game). ARGS: GAME.EXE's command
    line (default: args.txt beside REC)"""
    if build():
        return 1
    stage = stage or stage_for(rec_setup(rec))
    out = os.path.abspath(out)
    clean_out(out)
    tmp, g = stage_run(stage)
    try:
        shutil.copy(rec, os.path.join(g, 'REPLAY.IN'))
        secs = run_dosbox(g, env_lines() + [game_line(rec_args(rec) if args is None else args), 'echo done > DONE.TXT'],
                          timeout)
        print('rp: replay of %s: DOSBox-X ran %s; the game %s' % (
            rec, 'until the timeout' if secs is None else '%.0f s' % secs,
            'exited' if 'DONE.TXT' in names_in(g) else 'did NOT exit'))
        collect(g, out)
    finally:
        shutil.rmtree(tmp, ignore_errors=True)
    if not os.path.exists(os.path.join(out, 'STATE.OUT')):
        print('rp: the replay wrote no STATE.OUT')
        return 1
    return 0


def check(out, keys=None, feed=40, rec=None, timeout=600, args='', setup=''):
    out = os.path.abspath(out)
    if rec is None:
        if record(os.path.join(out, 'rec'), keys, feed, timeout, args=args, setup=setup):
            return 1
        rec = os.path.join(out, 'rec', 'RECORD.OUT')
    bad = 0
    for k in ('rep1', 'rep2'):
        bad += replay(rec, os.path.join(out, k), timeout) != 0
    if bad:
        return 1
    pairs = ([('rec', 'rep1')] if os.path.exists(os.path.join(out, 'rec', 'STATE.OUT')) else []) + [('rep1', 'rep2')]
    for a, b in pairs:
        print('== compare %s %s' % (a, b))
        bad += exhume('compare', os.path.join(out, a), os.path.join(out, b), '--same-build') != 0
        print('== saves %s %s' % (a, b))
        bad += exhume('saves', os.path.join(out, a), os.path.join(out, b)) != 0
    print('rp: check %s' % ('FAILED' if bad else 'passed: identical'))
    return 1 if bad else 0


# ---- the port (Savage Empire's tools/se/rp.py) ----
# The port (port/, CMake, Release) in one of PORT_VARIANTS, built in build/port-VARIANT:
#   linux-gcc, linux-clang  on Linux
#   linux-asan              gcc with AddressSanitizer (-O1 -g)
#   linux-ubsan             gcc with UBSan's null pointer and table bounds checks (-O1 -g): the
#                           first fault ends the run, which fails (its place: the run's port.log)
#   linux-cov               gcc with coverage counters (-O1), for tools/md/coverage.py
#   win-gcc, win-clang      on Windows with MSYS2 (MD_MSYS2, default C:\msys64): MINGW64's gcc or
#                           CLANG64's clang, MINGW64's SDL2
#   mac-clang               on macOS (Apple's clang, Homebrew's SDL2)
# --variant picks one (default linux-gcc; mac-clang on macOS, win-gcc on Windows). MD_PORT names
# a ready executable instead.
PORT_VARIANTS = ('linux-gcc', 'linux-clang', 'linux-asan', 'linux-ubsan', 'linux-cov', 'win-gcc', 'win-clang', 'mac-clang')
PORT_VARIANT = 'mac-clang' if sys.platform == 'darwin' else 'win-gcc' if os.name == 'nt' else 'linux-gcc'
# the gcc builds with instruments: the compiler's flags, the linker's
INSTRUMENTED = {
    'linux-asan': ('-fsanitize=address -fno-omit-frame-pointer -O1 -g', '-fsanitize=address'),
    'linux-ubsan': ('-fsanitize=null,bounds -fno-omit-frame-pointer -O1 -g', '-fsanitize=null,bounds'),
    # (with --coverage gcc turns a call of its builtin execl into libgcov's, and the game's
    # execl is the port's own, which switches programs: not a builtin, then)
    'linux-cov': ('--coverage -fprofile-update=atomic -fno-builtin-execl', '--coverage'),
}


def msys2(*p):
    return os.path.join(os.environ.get('MD_MSYS2', r'C:\msys64'), *p)


def port_env():
    """the environment of a port run: SDL's dummy drivers; MSYS2's DLLs on PATH for a Windows
    build; ASan's options for the sanitizer build (no leak report: the game frees at exit)"""
    e = dict(os.environ, SDL_VIDEODRIVER='dummy', SDL_AUDIODRIVER='dummy')
    if PORT_VARIANT.startswith('win'):
        dirs = [msys2('mingw64', 'bin')] + ([msys2('clang64', 'bin')] if PORT_VARIANT == 'win-clang' else [])
        e['PATH'] = os.pathsep.join(dirs + [e.get('PATH', '')])
    if PORT_VARIANT == 'linux-asan':
        e['ASAN_OPTIONS'] = 'detect_leaks=0:abort_on_error=1'
    if PORT_VARIANT == 'linux-ubsan':
        e['UBSAN_OPTIONS'] = 'print_stacktrace=1:halt_on_error=1'
    return e


def port_build():
    """builds the port as PORT_VARIANT; returns its executable (MD_PORT's, when set)"""
    if os.environ.get('MD_PORT'):
        return os.environ['MD_PORT']
    variant = PORT_VARIANT
    cc = 'gcc' if variant in INSTRUMENTED else variant.split('-')[1]
    src = os.path.join(ROOT, 'port')
    b = os.path.join(ROOT, 'build', 'port-' + variant)
    e = None
    if variant.startswith('win'):
        if os.name != 'nt':
            sys.exit('rp: %s is built on Windows, with MSYS2' % variant)
        env_dir = 'clang64' if cc == 'clang' else 'ucrt64'      # where cmake and ninja are
        cmake = msys2(env_dir, 'bin', 'cmake.exe')
        cfg_ = [cmake, '-S', src, '-B', b, '-G', 'Ninja', '-DCMAKE_BUILD_TYPE=Release',
                '-DCMAKE_MAKE_PROGRAM=' + msys2(env_dir, 'bin', 'ninja.exe'),
                '-DCMAKE_C_COMPILER=' + (msys2('clang64', 'bin', 'clang.exe') if cc == 'clang' else msys2('mingw64', 'bin', 'gcc.exe')),
                '-DSDL2_DIR=' + msys2('mingw64', 'lib', 'cmake', 'SDL2').replace('\\', '/')]
        bld = [cmake, '--build', b, '-j8']
        # the compiler's own DLLs: MINGW64's for gcc, CLANG64's for clang
        e = dict(os.environ, PATH=os.pathsep.join([msys2('clang64' if cc == 'clang' else 'mingw64', 'bin'),
                                                   msys2(env_dir, 'bin'), os.environ.get('PATH', '')]))
    else:
        if os.name == 'nt':
            sys.exit('rp: %s is not built on Windows (MD_PORT names a build made elsewhere)' % variant)
        cfg_ = ['cmake', '-S', src, '-B', b, '-DCMAKE_C_COMPILER=' + cc, '-DCMAKE_BUILD_TYPE=Release']
        if variant in INSTRUMENTED:
            cflags, ldflags = INSTRUMENTED[variant]
            cfg_ += ['-DCMAKE_C_FLAGS=' + cflags, '-DCMAKE_EXE_LINKER_FLAGS=' + ldflags]
            if variant == 'linux-cov':      # Release's -O3 would merge and drop lines
                cfg_.append('-DCMAKE_C_FLAGS_RELEASE=-O1 -fno-inline')
        bld = ['cmake', '--build', b, '-j8']
    for cmd in (cfg_, bld):
        r = subprocess.run(cmd, env=e, capture_output=True, text=True, errors='replace')
        if r.returncode:
            sys.exit('rp: the port did not build (%s):\n%s' % (b, (r.stdout + r.stderr)[-3000:]))
    return os.path.join(b, 'md.exe' if variant.startswith('win') else 'md')


def port_dgroup(nmf=None):
    """regenerates the port's DGROUP table and exhume.toml's generated masks (port/tools/
    gen_dgroup.py --masks) from a Linux port build's symbols (nm -S: an ELF build's give every
    object's size, a PE build's do not), then builds the port again with it. NMF: that nm's
    output, made elsewhere (on Windows, in WSL: nm -S --defined-only build/port-linux-gcc/md)"""
    if not nmf:
        if os.name == 'nt':
            sys.exit('rp: port-dgroup needs a Linux build\'s symbols (MinGW\'s nm gives no sizes): in WSL, '
                     'nm -S --defined-only build/port-linux-gcc/md > build/port.nm, then rp.py port-dgroup --nm build/port.nm')
        exe = port_build()
        nmf = os.path.join(ROOT, 'build', 'port.nm')
        r = subprocess.run(['nm', '-S', '--defined-only', exe], capture_output=True, text=True)
        if r.returncode:
            sys.exit('rp: nm failed: %s' % r.stderr[-300:])
        open(nmf, 'w').write(r.stdout)
    if subprocess.run([sys.executable, os.path.join(ROOT, 'port', 'tools', 'gen_dgroup.py'), '--nm', nmf, '--masks']).returncode:
        return 1
    port_build()
    return 0


PORT_FIXES = None      # rp.py port --fixes LIST, and suite: the port's fixes on in the replay
PORT_ENHANCE = None    # likewise --enhance LIST, the port's enhancements
PORT_VIDEO = None      # a file the replay is filmed to (--video; tools/md/fixvideos.py)

# A session with an `enhance` has two recordings of its one key script: NAME.rec, DOS's, and
# NAME-on.rec, the port's own with that enhancement on (port_record), each with its golden
ON = '-on'


def on_flags():
    """the port's options for the fixes and enhancements a replay adds to its recording's"""
    return (['--fixes', PORT_FIXES] if PORT_FIXES else []) + (['--enhance', PORT_ENHANCE] if PORT_ENHANCE else [])


def port_record(out, name, enhance=None, timeout=300):
    """records session NAME in the port into OUT (RECORD.OUT, STATE.OUT, the saved game) with
    enhancement ENHANCE (None: none, and then the saved game is the DOS recording's): its keys at
    the game's own polls (--feed, as KEYFEED.COM types them in DOS) with DOS's clock and CpuSpeed
    (4F7h, what DOSBox-X measures), but no mouse, so the polls are not DOS's one for one. DOS
    cannot replay a recording that names an enhancement (format 5); the port reads the names from
    it"""
    s = session(name)
    exe = port_build()
    out = os.path.abspath(out)
    home = fresh_home(out, stage_for(s.get('setup', '')))
    clean_out(out)
    keys = keyfeed.parse_keys(session_keys(s) + ' ' + cfg().get('stop_key', 'F9').lower(), s.get('feed') or 40, 'bios')
    a = ['--data', gamedata(), '--home', home, '--hidden', '--no-audio', '--no-recording', '--game', '--record', out,
         '--date', '1990-01-01 12:00:00', '--cpuspeed', '0x4F7', '--feed', ' '.join('%d:%X' % k for k in keys),
         '--run-ms', str(timeout * 1000)]
    if s.get('args'):
        a += ['--game-args', s['args']]
    if enhance:
        a += ['--enhance', enhance]
    r = run_port(exe, a, timeout + 30)
    open(os.path.join(out, 'port.log'), 'w').write(r.stdout + r.stderr)
    names = names_in(home)
    if 'SAVEGAME' in names:
        shutil.copytree(os.path.join(home, names['SAVEGAME']), os.path.join(out, 'SAVEGAME'))
    ok = r.returncode == 0 and os.path.exists(os.path.join(out, 'RECORD.OUT'))
    print('rp: %s recorded in the port (enhance %s): exit %d' % (name, enhance or 'none', r.returncode))
    return 0 if ok else 1


def on_golden(name, s, work, timeout=1800):
    """the golden of NAME-on, the port's own recording with the session's enhancement: recorded
    when missing, replayed twice, all three runs required identical, and required to differ from
    the DOS run's golden. Returns what golden() prints"""
    rec, stage = session_rec(name + ON), stage_for(s.get('setup', ''))
    if not os.path.exists(rec):
        o = os.path.join(work, name + ON, 'rec')
        if port_record(o, name, s['enhance']):
            return 'the port did not record it (%s)' % os.path.join(o, 'port.log')
        shutil.copy(os.path.join(o, 'RECORD.OUT'), rec)
    d1, d2 = (os.path.join(work, name + ON, k) for k in ('port1', 'port2'))
    if port_replay(rec, d1, timeout, stage, s.get('args', '')) or port_replay(rec, d2, timeout, stage, s.get('args', '')):
        return 'a port run failed'
    if exhume('compare', d1, d2, '--same-build') or exhume('saves', d1, d2):
        return 'the two port runs differ'
    if mdgolden('write', name + ON, d1, stage, 'port'):
        return 'not written'
    return 'ok'


def port_replay(rec, out, timeout=1800, stage=None, args=None):
    """replays REC (a RECORD.OUT of the replay DOS build) in the port (--dos-replay), from the
    saved game DOS ran it from: a fresh home folder with the game folder's SAVEGAME and the stage
    over it, the game folder as --data; STATE.OUT and the home's SAVEGAME go to OUT, the port's
    output to OUT/port.log. ARGS: GAME.EXE's command line (default: args.txt beside REC)"""
    if not os.path.isfile(rec):
        sys.exit('rp: no recording %s' % rec)
    exe = port_build()
    stage = stage or stage_for(rec_setup(rec))
    args = rec_args(rec) if args is None else args
    out = os.path.abspath(out)
    home = os.path.join(out, 'home')
    shutil.rmtree(home, ignore_errors=True)
    os.makedirs(home)
    sg = [n for n in os.listdir(gamedata()) if n.upper() == 'SAVEGAME']
    if sg:
        shutil.copytree(os.path.join(gamedata(), sg[0]), os.path.join(home, 'SAVEGAME'))
    shutil.copytree(stage, home, dirs_exist_ok=True)
    clean_out(out)
    a = ['--data', gamedata(), '--home', home, '--hidden', '--dos-replay', os.path.abspath(rec)]
    if args:
        a += ['--game-args', args]
    a += on_flags()                               # where no fix is reached the run stays DOS's
    if PORT_VIDEO:
        a += ['--video', PORT_VIDEO]              # tools/md/fixvideos.py: the run filmed, with its music
    print('rp: replaying %s in the port (%s)' % (rec, ' '.join([exe] + on_flags())))
    t0 = time.time()
    try:
        r = subprocess.run([exe] + a, capture_output=True, text=True, errors='replace', timeout=timeout, env=port_env())
    except subprocess.TimeoutExpired:
        sys.exit('rp: the port did not finish within %d s' % timeout)
    open(os.path.join(out, 'port.log'), 'w').write(r.stdout + r.stderr)
    names = names_in(home)
    if 'STATE.OUT' in names:
        shutil.move(os.path.join(home, names['STATE.OUT']), os.path.join(out, 'STATE.OUT'))
    if 'SAVEGAME' in names:
        shutil.copytree(os.path.join(home, names['SAVEGAME']), os.path.join(out, 'SAVEGAME'))
    print('rp: the port exited with %d after %.0f s' % (r.returncode, time.time() - t0))
    if not os.path.exists(os.path.join(out, 'STATE.OUT')):
        print('rp: the port wrote no STATE.OUT (%s)' % os.path.join(out, 'port.log'))
        return r.returncode or 1
    return r.returncode


def dgroup_para():
    """DGROUP's paragraph in the replay build's map (its _DATA segment's start)"""
    import re
    t = open(os.path.join(WORK, 'RGAME.MAP'), encoding='latin-1').read()
    m = re.search(r'^\s*([0-9A-F]{5})H\s+[0-9A-F]{5}H\s+[0-9A-F]{5}H\s+_DATA\s+DATA', t, re.M)
    return int(m.group(1), 16) >> 4 if m else None


def port_check(rec, out, timeout=1800):
    """replays REC in the port and compares its dumps and saved game with the DOS recording's:
    0 identical, 1 different, 2 the port failed (crashed, or wrote no STATE.OUT)"""
    seg = cfg().get('segments', {}).get('first_block_para')
    if dgroup_para() != seg:
        sys.exit('rp: RGAME.MAP\'s DGROUP is at %04Xh, exhume.toml\'s [replay.segments] first_block_para %s: '
                 'update it (and rp.py port-dgroup)' % (dgroup_para() or 0, '%04Xh' % seg if seg else 'unset'))
    if port_replay(rec, out, timeout):
        return 2
    d = os.path.dirname(os.path.abspath(rec))
    print('== compare DOS %s, port %s' % (d, out))
    bad = exhume('compare', d, out) != 0
    print('== saves')
    bad += exhume('saves', d, out) != 0
    print('rp: port %s' % ('DIFFERS from DOS' if bad else 'matches DOS: identical'))
    return 1 if bad else 0


def run_port(exe, a, timeout):
    """the port headless (SDL's dummy drivers) with arguments a; the CompletedProcess"""
    try:
        return subprocess.run([exe] + a, capture_output=True, text=True, errors='replace', timeout=timeout,
                              env=port_env())
    except subprocess.TimeoutExpired:
        sys.exit('rp: the port did not finish within %d s' % timeout)


def fresh_home(out, stage=None):
    """OUT/home, empty, with the game folder's SAVEGAME (and STAGE's over it), as a DOS run's C:"""
    home = os.path.join(out, 'home')
    shutil.rmtree(home, ignore_errors=True)
    os.makedirs(home)
    sg = [n for n in os.listdir(gamedata()) if n.upper() == 'SAVEGAME']
    if sg:
        shutil.copytree(os.path.join(gamedata(), sg[0]), os.path.join(home, 'SAVEGAME'))
    if stage:
        shutil.copytree(stage, home, dirs_exist_ok=True)
    return home


def martian_args(s, keys=None):
    """the port's options for a MARTIAN.EXE session as KEYFEED.COM runs it in DOS: the date and time
    (--date), the clock's tick (--clock-tick), the keys at its own kbhit polls (--feed-dos)"""
    keys = keyfeed.parse_keys(keys if keys is not None else s['keys'], s.get('gap', 30))
    a = ['--date', '%s %s' % (s['date'], s['time']), '--feed-dos', ' '.join('%d:%x' % (g, v) for g, v in keys)]
    if s.get('tick'):
        a += ['--clock-tick', str(s['tick'])]
    return a


def port_log(out, r, home):
    """the port's output and its mdport.log, kept in OUT/port.log; the text"""
    log = r.stdout + r.stderr
    plog = os.path.join(home, 'mdport.log')
    if os.path.exists(plog):
        log += open(plog, errors='replace').read()
    open(os.path.join(out, 'port.log'), 'w').write(log)
    return log


def objlist_diff(made, dos):
    """'' if the two OBJLISTs are the same, else what differs"""
    a_, b_ = open(made, 'rb').read(), open(dos, 'rb').read()
    if a_ == b_:
        return ''
    diff = [i for i in range(min(len(a_), len(b_))) if a_[i] != b_[i]]
    return '%d bytes differ, sizes %d/%d; first at %s' % (len(diff), len(a_), len(b_),
                                                         ', '.join('%04Xh' % i for i in diff[:8]))


def port_chargen(out, timeout=300):
    """MARTIAN.EXE's character creation in the port, as chargen() runs it in DOS: MARTIAN.EXE with
    [_chargen]'s args from the game folder's saved game, its date, time, clock tick and keys, to its
    exit (the keys end with the menu's quit). Its OBJLIST must be the DOS run's (build/dos/stage),
    byte for byte."""
    s = session('_chargen', private=True)
    exe = port_build()
    dos = os.path.join(chargen(), 'SAVEGAME', 'OBJLIST')
    out = os.path.abspath(out)
    home = fresh_home(out)
    a = ['--data', gamedata(), '--home', home, '--hidden', '--game-args', s.get('args', '')] + martian_args(s)
    print('rp: character creation in the port: MARTIAN.EXE %s, %d keys from [_chargen] (%s)'
          % (s.get('args', ''), len(s['keys'].split()), exe))
    t0 = time.time()
    r = run_port(exe, a, timeout)
    log = port_log(out, r, home)
    made = os.path.join(home, 'SAVEGAME', 'OBJLIST')
    if r.returncode or 'crash:' in log:
        print(log[-2000:])
        print('rp: FAIL: the port exited with %d after %.0f s' % (r.returncode, time.time() - t0))
        return 1
    print('rp: the port made OBJLIST sha1 %s in %.0f s' % (sha1(made), time.time() - t0))
    d = objlist_diff(made, dos)
    if d:
        print('rp: FAIL: OBJLIST differs from DOS\'s: %s' % d)
        return 1
    print('rp: port chargen matches DOS: identical')
    return 0


SWITCH_INTRO = 'esc esc'    # port-switch: the keys that end MARTIAN.EXE's title and its introduction


def port_switch(out, timeout=300):
    """two program switches in one run of the port, as DOS makes them: GAME.EXE from the game
    folder's saved game (no character) says so and, at a key (--feed, its BIOS reads), runs
    MARTIAN.EXE, without arguments: CONFIG.MD's cards, the title, the introduction (SWITCH_INTRO's
    keys end them). There [_chargen]'s keys make a character (--feed-dos), and then, in place of its
    quit, the menu's third entry runs GAME.EXE again; the run ends at that second exec (--exec-limit
    2), which must reach the port's handler. The character must be in OBJLIST (its portrait); it is
    not DOS's, as MARTIAN.EXE's random numbers here follow the title's frames, timed by its music"""
    s = session('_chargen', private=True)
    exe = port_build()
    out = os.path.abspath(out)
    shutil.rmtree(out, ignore_errors=True)
    os.makedirs(out)
    home = fresh_home(out)
    keys = s['keys'].split()
    assert keys[-1] == 'ctrl+q'
    keys = ' '.join([SWITCH_INTRO] + keys[:-1] + ['down', 'enter'])
    a = ['--data', gamedata(), '--home', home, '--hidden', '--game', '--feed', '30:3920',
         '--exec-limit', '2', '--dump-screens', os.path.join(out, 'port.bin')] + martian_args(s, keys)
    print('rp: GAME.EXE without a character, then MARTIAN.EXE\'s character creation (%s)' % exe)
    t0 = time.time()
    r = run_port(exe, a, timeout)
    log = port_log(out, r, home)
    ok = 'running MARTIAN.EXE' in log and 'exec 2: GAME.EXE' in log and 'crash:' not in log
    ol = open(os.path.join(home, 'SAVEGAME', 'OBJLIST'), 'rb').read()
    char = len(ol) > OBJLIST_PORTRAIT and ol[OBJLIST_PORTRAIT] != 0
    name = ol[OBJLIST_NAME:OBJLIST_NAME + 13].split(b'\0')[0].decode('latin-1') if char else ''
    print('rp: %.0f s; GAME.EXE ran MARTIAN.EXE: %s; MARTIAN.EXE ran GAME.EXE: %s; the character: %s' % (
        time.time() - t0, 'yes' if 'running MARTIAN.EXE' in log else 'NO',
        'yes' if 'exec 2: GAME.EXE' in log else 'NO', name or 'NONE'))
    if not (ok and char):
        print(log[-1500:])
    print('rp: port switch %s' % ('ok' if ok and char else 'FAILED'))
    return 0 if ok and char else 1


# port-orphans: a local bag (50h) one square east of the party holds a filled bag, 42h and 43h. The
# party goes 63 squares away (the debug key), so OBJ_PurgeFarLocals deletes it, and saves
ORPHANS = ('npc 1 talkflags |0x40; teleport 230 489 0; place 0x50 231 489 0 local; put 0x50 open; put 0x41; '
           'close; put 0x42; put 0x43')
ORPHANS_KEYS = 'space space altnum+214 t:125 enter t:1e9 enter t:0 enter space ctrl+s y'


def port_orphans(out, timeout=60):
    """a save with things whose container is a freed slot (DeleteObj's fault, MD-003, the fix off):
    __ObjSerialize's search for it has no end, and the original's save hangs, so there is no DOS
    recording. The port must finish the save, both things kept (object.c, HoldOrphan)"""
    exe = port_build()
    out = os.path.abspath(out)
    shutil.rmtree(out, ignore_errors=True)
    os.makedirs(out)
    stage = stage_for(ORPHANS)
    home = fresh_home(out, stage)
    keys = keyfeed.parse_keys(ORPHANS_KEYS, 40, 'bios')
    a = ['--data', gamedata(), '--home', home, '--hidden', '--no-audio', '--no-recording', '--game', '--game-args', 'N',
         '--date', '1990-01-01 12:00:00', '--fixes', 'none', '--feed', ' '.join('%d:%X' % k for k in keys),
         '--run-ms', '12000']
    try:
        r = run_port(exe, a, timeout)
    except SystemExit as e:
        print('%s: the save hangs\nrp: port orphans FAILED' % e)
        return 1
    held = len({x for x in port_log(out, r, home).splitlines() if 'is gone; saved in' in x})
    name = os.path.join('SAVEGAME', 'OBJLIST')
    saved = open(os.path.join(home, name), 'rb').read() != open(os.path.join(stage, name), 'rb').read()
    ok = r.returncode == 0 and saved and held == 2
    print('rp: exit code %d; saved: %s; things without their container: %d (2 wanted)\nrp: port orphans %s' % (
        r.returncode, 'yes' if saved else 'NO', held, 'ok' if ok else 'FAILED'))
    return 0 if ok else 1


FRAME = 64000 + 768     # a SCREENS.BIN frame: A000:0000, then the DAC (6 bits each)


def frame_png(frame, path):
    """a SCREENS.BIN frame as a 320x200 PNG"""
    import zlib
    pal = frame[64000:]
    rows = b''.join(b'\0' + bytes(c for i in frame[y * 320:(y + 1) * 320]
                                  for c in (pal[i * 3] * 255 // 63, pal[i * 3 + 1] * 255 // 63,
                                            pal[i * 3 + 2] * 255 // 63)) for y in range(200))

    def chunk(t, d):
        return struct.pack('>I', len(d)) + t + d + struct.pack('>I', zlib.crc32(t + d) & 0xffffffff)
    open(path, 'wb').write(b'\x89PNG\r\n\x1a\n' + chunk(b'IHDR', struct.pack('>IIBBBBB', 320, 200, 8, 2, 0, 0, 0))
                           + chunk(b'IDAT', zlib.compress(rows, 6)) + chunk(b'IEND', b''))


def martian_stage(s):
    """the stage a MARTIAN.EXE session starts from, None for the game folder's own saved game"""
    return stage_for(s.get('setup', '')) if s.get('saved') == 'stage' else None


def martian_woman(d, s):
    """woman = true: the avatar in D's OBJLIST a woman (the shape MARTIAN.EXE's CreateCharacter gives
    her, 158h; a man's is 157h), whose pictures are others in the endgame"""
    if s.get('woman'):
        p = os.path.join(d, 'SAVEGAME', 'OBJLIST')
        b = bytearray(open(p, 'rb').read())
        v, = struct.unpack_from('<H', b, 0x402)
        assert v & 0x3ff == 0x157, hex(v)
        struct.pack_into('<H', b, 0x402, v & 0xfc00 | 0x158)
        open(p, 'wb').write(b)


def martian_dos(s, out, timeout=600):
    """the MARTIAN.EXE session s in DOSBox-X from a fresh copy of the game (with saved = "stage", the
    saved game of [_chargen]'s character, changed by its `setup`, over it): its frames (KEYFEED.COM's
    dump) to OUT/dos.bin"""
    d = [int(x) for x in s['date'].split('-')]
    dow = (datetime.date(*d).weekday() + 1) % 7
    clock = tuple(int(x) for x in s['time'].split(':'))
    keys = keyfeed.parse_keys(s['keys'], s.get('gap', 30))
    com = keyfeed.code(keys, (d[0], d[1], d[2], dow), clock, dump=True, tick=s.get('tick', 0))[1]
    tmp = tempfile.mkdtemp(prefix='mdscr-', dir=tmp_base())
    try:
        g = os.path.join(tmp, 'c')
        shutil.copytree(gamedata(), g)
        stage = martian_stage(s)
        if stage:
            shutil.copytree(stage, g, dirs_exist_ok=True)
            martian_woman(g, s)
        open(os.path.join(g, 'KEYFEED.COM'), 'wb').write(com)
        print('rp: in DOS: MARTIAN.EXE %s, %d keys, the screen at each' % (s.get('args', ''), len(keys)))
        secs = run_dosbox(g, ['KEYFEED.COM', ('MARTIAN.EXE ' + s.get('args', '')).strip(), 'echo done > DONE.TXT'],
                          timeout)
        n = names_in(g)
        if secs is None or 'SCREENS.BIN' not in n:
            sys.exit('rp: the DOS run did not finish (%s)' % ('timeout' if secs is None else 'no SCREENS.BIN'))
        shutil.copy(os.path.join(g, n['SCREENS.BIN']), os.path.join(out, 'dos.bin'))
    finally:
        shutil.rmtree(tmp, ignore_errors=True)


def martian_port(s, out, timeout=600):
    """the MARTIAN.EXE session s in the port: its frames (--dump-screens) to OUT/port.bin"""
    exe = port_build()
    home = fresh_home(out, martian_stage(s))
    martian_woman(home, s)
    pbin = os.path.join(out, 'port.bin')
    a = ['--data', gamedata(), '--home', home, '--hidden', '--game-args', s.get('args', ''),
         '--dump-screens', pbin] + martian_args(s)
    print('rp: in the port (%s)' % exe)
    r = run_port(exe, a, timeout)
    port_log(out, r, home)
    if r.returncode:
        print('rp: the port exited with %d (%s)' % (r.returncode, os.path.join(out, 'port.log')))


def martian_screens(out, name='_chargen', timeout=600):
    """a MARTIAN.EXE session (tests/replay/sessions.toml: its keys, gap, date, time, tick and args;
    [_chargen] by default) in DOS and in the port, the screen and DAC at each key it reads
    (KEYFEED.COM's dump, the port's --dump-screens), compared frame by frame. Frames that differ go
    to OUT as PNGs (the first four)."""
    s = session(name, private=True)
    out = os.path.abspath(out)
    shutil.rmtree(out, ignore_errors=True)
    os.makedirs(out)
    martian_dos(s, out, timeout)
    martian_port(s, out, timeout)
    A, B = open(os.path.join(out, 'dos.bin'), 'rb').read(), open(os.path.join(out, 'port.bin'), 'rb').read()
    na, nb = len(A) // FRAME, len(B) // FRAME
    bad = []
    for i in range(min(na, nb)):
        fa, fb = A[i * FRAME:(i + 1) * FRAME], B[i * FRAME:(i + 1) * FRAME]
        if fa != fb:
            px = sum(1 for k in range(64000) if fa[k] != fb[k])
            pal = sum(1 for k in range(64000, FRAME) if fa[k] != fb[k])
            bad.append(i)
            print('rp: frame %d differs: %d pixels, %d DAC bytes' % (i, px, pal))
            if len(bad) <= 4:
                frame_png(fa, os.path.join(out, 'frame%03d_dos.png' % i))
                frame_png(fb, os.path.join(out, 'frame%03d_port.png' % i))
    if na != nb:
        print('rp: DOS has %d frames, the port %d' % (na, nb))
    ok = not bad and na == nb and na > 0
    print('rp: %s: %d frames, %s' % (name, na, 'identical to DOS' if ok else 'DIFFERENT from DOS'))
    return 0 if ok else 1


def session_runs(s):
    """the port's replays of session S's DOS recording: (label, --fixes, --enhance, whether the
    run must differ from DOS). A fix or enhancement must differ in the session that shows it"""
    fix, enh = s.get('fix'), s.get('enhance')
    runs = [('fixes off', None, None, False)]
    if fix:
        runs.append(('--fixes ' + fix, fix, None, True))
    if enh:
        runs.append(('--enhance ' + enh, None, enh, True))
    runs.append(('--fixes all', 'all', None, bool(fix)))
    return runs


def suite(out, only=None, dos=False, timeout=1800):
    """every session of sessions.toml (not the _private ones) checked in the port against its DOS
    recording (build/rp/NAME/rec; made with check when missing, or always with dos), dumps and
    saved games (docs/port/FIXES.md):
      - fixes off: identical to DOS;
      - the session's own fix (its `fix`), then --fixes all: the run differs from DOS, which is
        how the session shows the fault; a session with no `fix`: identical with --fixes all too;
      - the session's own enhancement (its `enhance`): the run differs from DOS. (The enhancement's
        own recording, NAME-on.rec, is verify's: DOS cannot replay it.)
    Prints a table; returns 1 if anything is not as expected"""
    global PORT_FIXES, PORT_ENHANCE
    out = os.path.abspath(out)
    sessions = {n: s for n, s in tomllib.load(open(SESSIONS, 'rb')).items() if not n.startswith('_')}
    results = []
    for name, s in sessions.items():
        if only and name not in only:
            continue
        ck = os.path.join(ROOT, 'build', 'rp', name)
        rec = os.path.join(ck, 'rec', 'RECORD.OUT')
        if dos or not os.path.exists(rec):
            ok = check(ck, session_keys(s), s.get('feed') or 40, None, s.get('timeout', 600), args=s.get('args', ''),
                       setup=s.get('setup', '')) == 0
            results.append((name, 'DOS: recording and two replays identical', ok))
            if not ok:
                continue
        for label, PORT_FIXES, PORT_ENHANCE, expect_differ in session_runs(s):
            o = os.path.join(out, name, PORT_FIXES or PORT_ENHANCE or 'off')
            bad = port_check(rec, o, timeout)
            ok = bad != 2 and (bad == 1 if expect_differ else bad == 0)   # a crash is never "differs"
            results.append((name, '%s: %s' % (label, 'differs from DOS' if expect_differ else 'identical to DOS'), ok))
    PORT_FIXES = PORT_ENHANCE = None
    print('\n== suite')
    for name, what, ok in results:
        print('%-24s %-46s %s' % (name, what, 'ok' if ok else 'FAILED'))
    failed = sum(1 for r in results if not r[2])
    print('rp: %d checks, %d failed' % (len(results), failed))
    return 1 if failed else 0


# ---- the goldens: the checks without DOS (Savage Empire's tools/se/rp.py) ----
# Each session's DOS recording is committed (tests/replay/NAME.rec: only the game's inputs and
# the values it reads from outside), and so is what DOS made of it, as digests
# (tests/replay/golden/NAME/golden.json, tools/md/mdgolden.py; MARTIAN.EXE's screen sessions:
# golden/screens/NAME.json). `golden` makes them in DOSBox-X; `verify` checks the port against
# them with no DOS, as CI does.
GOLDEN = os.path.join(ROOT, 'tests', 'replay', 'golden')
MARTIAN_SESSIONS = ('_chargen', '_menu', '_story', '_intro', '_ending', '_ending_woman')


def session_rec(name):
    return os.path.join(ROOT, 'tests', 'replay', name + '.rec')


def public_sessions(only=None):
    s = tomllib.load(open(SESSIONS, 'rb'))
    return {n: v for n, v in s.items() if not n.startswith('_') and (not only or n in only)}


def mdgolden(*args):
    """tools/md/mdgolden.py ARGS (a process of its own: Exhume's golden.py reads exhume.toml on import)"""
    return subprocess.run([sys.executable, os.path.join(HERE, 'mdgolden.py')] + [str(a) for a in args],
                          cwd=ROOT, env=dict(os.environ, PYTHONDONTWRITEBYTECODE='1')).returncode


def frame_digests(path):
    b = open(path, 'rb').read()
    return [hashlib.blake2b(b[i:i + FRAME], digest_size=8).hexdigest() for i in range(0, len(b) - FRAME + 1, FRAME)]


def screens_meta(name):
    """what a screen session's golden depends on: its settings in sessions.toml and MARTIAN.EXE"""
    s = session(name, private=True)
    exe = os.path.join(gamedata(), names_in(gamedata())['MARTIAN.EXE'])
    return {'session': name,
            'settings_sha256': hashlib.sha256(json.dumps(s, sort_keys=True).encode()).hexdigest(),
            'martian_exe_sha256': hashlib.sha256(open(exe, 'rb').read()).hexdigest()}


def golden(only=None, timeout=1800):
    """the goldens, from DOSBox-X. For each session of sessions.toml: its recording
    (tests/replay/NAME.rec; when missing, build/rp/NAME's, or a new one from check) replayed twice
    in DOS from its stage, the two runs required identical, and once in the port. Then the far
    segments' slots from every DOS and port pair (golden/segslots.json, made afresh with every
    session), and each golden.json from the first DOS run. Then MARTIAN.EXE's screen sessions in
    DOS, each frame's digest. Only: these sessions (the slots are then added to, not remade).
    A session with an `enhance` also gets the golden of its NAME-on.rec, from the port (on_golden)"""
    global PORT_FIXES, PORT_ENHANCE
    PORT_FIXES = PORT_ENHANCE = None
    work = os.path.join(ROOT, 'build', 'golden-work')
    res, runs = {}, {}
    for name, s in public_sessions(only).items():
        print('\n== %s' % name)
        rec, stage = session_rec(name), stage_for(s.get('setup', ''))
        if not os.path.exists(rec):
            ckrec = os.path.join(ROOT, 'build', 'rp', name, 'rec', 'RECORD.OUT')
            if not os.path.exists(ckrec) and check(os.path.dirname(os.path.dirname(ckrec)), session_keys(s), s.get('feed') or 40,
                                                   None, s.get('timeout', 600), args=s.get('args', ''),
                                                   setup=s.get('setup', '')):
                res[name] = 'recording failed'
                continue
            shutil.copy(ckrec, rec)
        d1, d2, pt = (os.path.join(work, name, k) for k in ('dos1', 'dos2', 'port'))
        if replay(rec, d1, timeout, stage, s.get('args', '')) or replay(rec, d2, timeout, stage, s.get('args', '')):
            res[name] = 'a DOS run failed'
            continue
        if exhume('compare', d1, d2, '--same-build') or exhume('saves', d1, d2):
            res[name] = 'the two DOS runs differ'
            continue
        shutil.rmtree(d2, ignore_errors=True)
        if port_replay(rec, pt, timeout, stage, s.get('args', '')):
            res[name] = 'the port run failed'
            continue
        sizes = [os.path.getsize(os.path.join(d, 'STATE.OUT')) for d in (d1, pt)]
        if sizes[0] != sizes[1]:      # as when both DOS runs stop at once: identical, and no session
            res[name] = 'DOS wrote %d bytes of dumps, the port %d' % tuple(sizes)
            continue
        runs[name] = (d1, pt, stage)
    if runs:
        slots = os.path.join(GOLDEN, 'segslots.json')
        if not only and os.path.exists(slots):
            os.remove(slots)
        mdgolden('slots', *['%s+%s' % (d1, pt) for d1, pt, _ in runs.values()])
        # every golden, since its digests depend on the slots
        for name, s in public_sessions().items():
            d1 = os.path.join(work, name, 'dos1')
            if name in runs or os.path.exists(os.path.join(d1, 'STATE.OUT')):
                r = mdgolden('write', name, d1, stage_for(s.get('setup', '')))
                if name in runs:
                    res[name] = 'ok' if r == 0 else 'not written'
            on = os.path.join(work, name + ON, 'port1')
            if name in runs and s.get('enhance'):
                res[name + ON] = on_golden(name, s, work, timeout)
            elif os.path.exists(os.path.join(on, 'STATE.OUT')):
                mdgolden('write', name + ON, on, stage_for(s.get('setup', '')), 'port')
    os.makedirs(os.path.join(GOLDEN, 'screens'), exist_ok=True)
    for name in MARTIAN_SESSIONS:
        if only and name not in only:
            continue
        o = os.path.join(work, 'screens', name)
        shutil.rmtree(o, ignore_errors=True)
        os.makedirs(o)
        martian_dos(session(name, private=True), o, timeout)
        meta = dict(screens_meta(name), frames=frame_digests(os.path.join(o, 'dos.bin')))
        open(os.path.join(GOLDEN, 'screens', name + '.json'), 'w').write(json.dumps(meta, indent=1) + '\n')
        res[name] = 'ok (%d frames)' % len(meta['frames'])
    print('\n== golden')
    for n, v in res.items():
        print('  %-24s %s' % (n, v))
    return 0 if all(v.startswith('ok') for v in res.values()) else 1


def verify(out, only=None, timeout=1800):
    """the port against the goldens, no DOS needed (the checks of `suite`, with each session's
    golden in place of its DOS recording's dumps):
      - each session with fixes off: identical to its golden;
      - with its own fix, then --fixes all: different from it (the fault shown), or identical
        for a session without a fix;
      - a session with an `enhance`: DOS's recording with that enhancement on differs from the
        golden, and the port's own recording with it (NAME-on.rec) replays identical to its own;
      - MARTIAN.EXE's screen sessions: every frame's digest the golden's;
      - port-chargen and port-switch: the character DOS makes;
      - port-orphans: a save that hangs in DOS.
    Prints a table; returns 1 if anything is not as expected"""
    global PORT_FIXES, PORT_ENHANCE
    out = os.path.abspath(out)
    results = []
    for name, s in public_sessions(only).items():
        stage = stage_for(s.get('setup', ''))
        runs = [(name,) + r for r in session_runs(s)]
        if s.get('enhance'):
            runs.append((name + ON, 'recorded with it', None, None, False))
        for which, label, PORT_FIXES, PORT_ENHANCE, expect_differ in runs:
            rec = session_rec(which)
            if not os.path.exists(rec):
                results.append((which, 'no recording (rp.py golden)', False))
                continue
            o = os.path.join(out, which, PORT_FIXES or PORT_ENHANCE or 'off')
            ran = port_replay(rec, o, timeout, stage, s.get('args', '')) == 0
            r = mdgolden('verify', which, o, stage) if ran else 3
            ok = ran and (r == 1 if expect_differ else r == 0)     # a crash or a stale golden is never "differs"
            want = 'differs from the golden' if expect_differ else 'identical to the golden'
            results.append((which, '%s: %s' % (label, want), ok))
            if ok:      # the dumps are large; a failed run's stay
                f = os.path.join(o, 'STATE.OUT')
                if os.path.exists(f):
                    os.remove(f)
    PORT_FIXES = PORT_ENHANCE = None
    for name in MARTIAN_SESSIONS:
        if only and name not in only:
            continue
        gp = os.path.join(GOLDEN, 'screens', name + '.json')
        if not os.path.exists(gp):
            results.append((name, 'no golden (rp.py golden)', False))
            continue
        g = json.load(open(gp))
        stale = [k for k, v in screens_meta(name).items() if g.get(k) != v]
        o = os.path.join(out, 'screens', name)
        shutil.rmtree(o, ignore_errors=True)
        os.makedirs(o)
        martian_port(session(name, private=True), o, timeout)
        got = frame_digests(os.path.join(o, 'port.bin'))
        bad = [i for i, (a, b) in enumerate(zip(g['frames'], got)) if a != b]
        b = open(os.path.join(o, 'port.bin'), 'rb').read()
        for i in bad[:4]:
            frame_png(b[i * FRAME:(i + 1) * FRAME], os.path.join(o, 'frame%03d_port.png' % i))
        ok = not stale and not bad and len(got) == len(g['frames'])
        what = 'stale golden (%s changed)' % ', '.join(stale) if stale else \
            '%d frames identical to the golden' % len(g['frames']) if ok else \
            'frames %s differ, %d against %d' % (bad[:8], len(got), len(g['frames']))
        results.append((name, 'screens: ' + what, ok))
    if not only:
        results.append(('port-chargen', 'the character DOS makes', port_chargen(os.path.join(out, 'chargen')) == 0))
        results.append(('port-switch', 'two program switches, a character made',
                        port_switch(os.path.join(out, 'switch')) == 0))
        results.append(('port-orphans', 'a save with things whose container is gone',
                        port_orphans(os.path.join(out, 'orphans')) == 0))
    print('\n== verify (%s)' % ('MD_PORT ' + os.environ['MD_PORT'] if os.environ.get('MD_PORT') else PORT_VARIANT))
    for name, what, ok in results:
        print('%-24s %-62s %s' % (name, what, 'ok' if ok else 'FAILED'))
    failed = sum(1 for r in results if not r[2])
    print('rp: %d checks, %d failed' % (len(results), failed))
    return 1 if failed else 0


def main():
    global PORT_VARIANT
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    sub = ap.add_subparsers(dest='cmd', required=True)
    p = sub.add_parser('build'); p.add_argument('--force', action='store_true')
    p = sub.add_parser('chargen'); p.add_argument('--force', action='store_true')
    for name in ('record', 'check'):
        p = sub.add_parser(name)
        p.add_argument('out')
        p.add_argument('--session')
        p.add_argument('--keys')
        p.add_argument('--feed', type=int)
        p.add_argument('--args')
        p.add_argument('--setup')
        p.add_argument('--timeout', type=int, default=600)
        if name == 'check':
            p.add_argument('--rec')
    p = sub.add_parser('stage'); p.add_argument('--session'); p.add_argument('--setup')
    p = sub.add_parser('replay'); p.add_argument('rec'); p.add_argument('out'); p.add_argument('--timeout', type=int, default=600)
    p = sub.add_parser('port'); p.add_argument('rec'); p.add_argument('out'); p.add_argument('--timeout', type=int, default=1800)
    p.add_argument('--fixes', help='the port\'s fixes on (all, or names: docs/port/FIXES.md)')
    p.add_argument('--enhance', help='the port\'s enhancements on (all, or names)')
    p = sub.add_parser('port-record'); p.add_argument('out'); p.add_argument('session')
    p.add_argument('--enhance', help='the port\'s enhancements on (all, or names)')
    p = sub.add_parser('suite'); p.add_argument('out', nargs='?', default=os.path.join(ROOT, 'build', 'suite'))
    p.add_argument('--only', nargs='+'); p.add_argument('--dos', action='store_true'); p.add_argument('--timeout', type=int, default=1800)
    p = sub.add_parser('golden'); p.add_argument('--only', nargs='+'); p.add_argument('--timeout', type=int, default=1800)
    p = sub.add_parser('verify'); p.add_argument('out', nargs='?', default=os.path.join(ROOT, 'build', 'verify'))
    p.add_argument('--only', nargs='+'); p.add_argument('--timeout', type=int, default=1800)
    p = sub.add_parser('port-dgroup'); p.add_argument('--nm')
    sub.add_parser('port-build')
    p = sub.add_parser('port-chargen'); p.add_argument('out', nargs='?', default=os.path.join(ROOT, 'build', 'port-chargen'))
    p.add_argument('--timeout', type=int, default=300)
    p = sub.add_parser('port-switch'); p.add_argument('out', nargs='?', default=os.path.join(ROOT, 'build', 'port-switch'))
    p.add_argument('--timeout', type=int, default=300)
    p = sub.add_parser('port-orphans'); p.add_argument('out', nargs='?', default=os.path.join(ROOT, 'build', 'port-orphans'))
    p.add_argument('--timeout', type=int, default=60)
    p = sub.add_parser('martian-screens'); p.add_argument('out', nargs='?', default=os.path.join(ROOT, 'build', 'martian-screens'))
    p.add_argument('--session', default='_chargen'); p.add_argument('--timeout', type=int, default=600)
    p = sub.add_parser('compare'); p.add_argument('a'); p.add_argument('b')
    p = sub.add_parser('show'); p.add_argument('state'); p.add_argument('pngdir', nargs='?')
    p = sub.add_parser('log'); p.add_argument('rec')
    for name in ('port', 'port-record', 'suite', 'verify', 'golden', 'port-build', 'port-chargen', 'port-switch',
                 'port-orphans', 'martian-screens'):
        sub.choices[name].add_argument('--variant', choices=PORT_VARIANTS,
                                       help='the port build (default %s)' % PORT_VARIANT)
    a = ap.parse_args()
    if getattr(a, 'variant', None):
        PORT_VARIANT = a.variant
    if a.cmd == 'build':
        return build(a.force)
    if a.cmd == 'chargen':
        print(chargen(a.force))
        return 0
    if a.cmd == 'stage':
        setup = a.setup if a.setup is not None else session(a.session).get('setup', '') if a.session else ''
        st = stage_for(setup)
        print('rp: %s' % st)
        import mdsave
        mdsave.Save(st, gamedata()).cmd_show()
        return 0
    if a.cmd in ('record', 'check'):
        rec = getattr(a, 'rec', None)
        keys, feed, args, setup = a.keys, a.feed, a.args, a.setup
        if not rec and not keys:
            s = session(a.session or 'smoke')
            keys, feed = session_keys(s), feed or s.get('feed', 40)
            args = args if args is not None else s.get('args', '')
            setup = setup if setup is not None else s.get('setup', '')
        feed = feed or 40
        args = args or ''
        setup = setup or ''
        if a.cmd == 'record':
            return record(a.out, keys, feed, a.timeout, args=args, setup=setup)
        return check(a.out, keys, feed, rec, a.timeout, args=args, setup=setup)
    if a.cmd == 'replay':
        return replay(a.rec, a.out, a.timeout)
    if a.cmd == 'port':
        global PORT_FIXES, PORT_ENHANCE
        PORT_FIXES, PORT_ENHANCE = a.fixes, a.enhance
        return port_check(a.rec, a.out, a.timeout)
    if a.cmd == 'port-record':
        return port_record(a.out, a.session, a.enhance)
    if a.cmd == 'suite':
        return suite(a.out, a.only, a.dos, a.timeout)
    if a.cmd == 'golden':
        return golden(a.only, a.timeout)
    if a.cmd == 'verify':
        return verify(os.path.join(a.out, PORT_VARIANT), a.only, a.timeout)
    if a.cmd == 'port-dgroup':
        return port_dgroup(a.nm)
    if a.cmd == 'port-build':
        print(port_build())
        return 0
    if a.cmd == 'port-chargen':
        return port_chargen(a.out, a.timeout)
    if a.cmd == 'port-switch':
        return port_switch(a.out, a.timeout)
    if a.cmd == 'port-orphans':
        return port_orphans(a.out, a.timeout)
    if a.cmd == 'martian-screens':
        return martian_screens(a.out, a.session, a.timeout)
    if a.cmd == 'compare':
        return exhume('compare', a.a, a.b, '--same-build')
    if a.cmd == 'show':
        return exhume('show', a.state, *([a.pngdir] if a.pngdir else []))
    if a.cmd == 'log':
        return exhume('log', a.rec)


if __name__ == '__main__':
    sys.exit(main())
