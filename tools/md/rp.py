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

The port's commands (port, suite, verify, golden, ...) come with the port (docs/PORT_PLAN.md,
Phases D-I).

Environment: MD_DOSBOX_X or EXHUME_DOSBOX_X (a DOSBox-X; else dosbox-x on PATH, tools/Dosbox-X,
../u6-decompiled/tools/Dosbox-X, or the snap's), MD_GAMEDATA. Needs Python 3.11+.
"""
import argparse, datetime, hashlib, os, shutil, struct, subprocess, sys, tempfile, time, tomllib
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
    """exhume/tools/replay.py --config exhume.toml ARGS, from the repository's root"""
    cmd = [sys.executable, os.path.join(EXHUME_TOOLS, 'replay.py'), '--config', CONFIG] + [str(a) for a in args]
    return subprocess.run(cmd, cwd=ROOT, env=dict(os.environ, PYTHONDONTWRITEBYTECODE='1')).returncode


def session(name, private=False):
    s = tomllib.load(open(SESSIONS, 'rb'))
    if name not in s or (name.startswith('_') and not private):
        sys.exit('rp: no session %s in %s (there are: %s)' % (name, SESSIONS, ' '.join(n for n in s if not n.startswith('_'))))
    return s[name]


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
        print('rp: recording %d keys typed by KEYFEED.COM, %d polls apart: %s' % (len(keys), feed, ' '.join(keys)))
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


def replay(rec, out, timeout=600, stage=None):
    """replays REC (a RECORD.OUT) into OUT (STATE.OUT, the saved game)"""
    if build():
        return 1
    stage = stage or stage_for(rec_setup(rec))
    out = os.path.abspath(out)
    clean_out(out)
    tmp, g = stage_run(stage)
    try:
        shutil.copy(rec, os.path.join(g, 'REPLAY.IN'))
        secs = run_dosbox(g, env_lines() + [game_line(rec_args(rec)), 'echo done > DONE.TXT'], timeout)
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


def main():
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
    p = sub.add_parser('compare'); p.add_argument('a'); p.add_argument('b')
    p = sub.add_parser('show'); p.add_argument('state'); p.add_argument('pngdir', nargs='?')
    p = sub.add_parser('log'); p.add_argument('rec')
    a = ap.parse_args()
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
            keys, feed = s['keys'], feed or s.get('feed', 40)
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
    if a.cmd == 'compare':
        return exhume('compare', a.a, a.b, '--same-build')
    if a.cmd == 'show':
        return exhume('show', a.state, *([a.pngdir] if a.pngdir else []))
    if a.cmd == 'log':
        return exhume('log', a.rec)


if __name__ == '__main__':
    sys.exit(main())
