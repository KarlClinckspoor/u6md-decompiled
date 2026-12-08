#!/usr/bin/env python3
"""Side-by-side videos of the port's fixes (docs/port/FIXES.md), with sound: the fix off (as in
DOS) on the left, on to the right; in the sound, the fix-off run in the left channel, the fix-on
run in the right. Savage Empire's tools/se/fixvideos.py, with Martian Dreams' sessions.

    python tools/md/fixvideos.py [OUT] [--only NAME ...]      (default OUT: build/videos)

Each fix's two runs are its session's DOS recording (tests/replay/NAME.rec, the one the goldens
check) replayed in the port with --video (runtime/wou/video.c: the music rendered in step with
the frames), the fix off, then on, from the saved game the session starts from. The runs go to
OUT/src, the videos to OUT/MD-NNN-name.mp4 (build/ is not committed). Needs ffmpeg and ffprobe on
PATH (the port finds ffmpeg there too, or MD_FFMPEG).

MD-007 (dream-date) has no video: what it changes is the date, which no screen shows (the saved
game and the scripts' #D see it).
"""
import argparse, os, subprocess, sys

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(os.path.dirname(HERE))
sys.path.insert(0, HERE)
import rp  # noqa: E402

START = 2.0             # seconds cut from the start of every run (the game loading its saved game)

# (name, title, session). The fix's own name (FIXES.md) is the name's part after MD-NNN-.
VIDEOS = [
    ('MD-001-dreamstuff', 'dreamstuff imagining an M60 in a full pack', 'dreamstuff'),
    ('MD-002-hazard-1hp', 'an acid trap under Spector at 1 HP', 'hazard-1hp'),
    ('MD-003-container-spill', 'a body holding a filled bag, left behind (watch the save)', 'container-spill'),
    ('MD-004-dismiss-active', 'a companion dismissed on another member\'s turn', 'dismiss-active'),
    ('MD-005-cable-shock', 'the cable shock twice: Spector\'s talk flags', 'cable-shock'),
    ('MD-006-shop-wrap', 'buying 1311 sets of brown berries', 'shop-wrap'),
    ('MD-008-full-object-table', 'the object table full as areas load: leaving and coming back',
     'full-object-table-seen'),
]

FONTS = ['/usr/share/fonts/truetype/dejavu/DejaVuSans-Bold.ttf', 'C:/Windows/Fonts/arialbd.ttf',
         '/System/Library/Fonts/Supplemental/Arial Bold.ttf']


def film(session, fix, out):
    """the session's DOS recording replayed in the port, with fix on (or None), filmed to out"""
    if os.path.exists(out):
        return
    s = rp.session(session)
    rec = rp.session_rec(session)
    if not os.path.exists(rec):
        sys.exit('fixvideos: no recording %s (rp.py golden --only %s)' % (rec, session))
    rp.PORT_FIXES, rp.PORT_VIDEO = fix, out
    try:
        rp.port_replay(rec, out + '.run', s.get('timeout', 1800), rp.stage_for(s.get('setup', '')),
                       s.get('args', ''))
    finally:
        rp.PORT_FIXES = rp.PORT_VIDEO = None
    if not os.path.exists(out):
        sys.exit('fixvideos: the port wrote no video for %s (see %s)' % (session, out + '.run'))


def duration(f):
    return float(subprocess.run(['ffprobe', '-v', 'error', '-show_entries', 'format=duration', '-of',
                                 'csv=p=0', f], capture_output=True, text=True).stdout)


def esc(t):
    return t.replace('\\', '\\\\').replace(':', '\\:').replace("'", '\u2019')


def compose(name, title, sides, out):
    """sides: [(label, file)]: side by side, the sound of the first left, the second right"""
    font = next((f for f in FONTS if os.path.exists(f)), None)
    ff = "fontfile='%s':" % font.replace(':', '\\:') if font else ''
    args, filt, lens = ['ffmpeg', '-v', 'error', '-y'], [], []
    for k, (label, f) in enumerate(sides):
        args += ['-ss', str(START), '-i', f]
        lens.append(duration(f) - START)
    longest = max(lens) + 2
    for k, (label, _) in enumerate(sides):
        filt.append("[%d:v]fps=1193182/65536,tpad=stop_mode=clone:stop_duration=%.2f,drawtext=%stext='%s':"
                    "x=12:y=12:fontsize=24:fontcolor=white:box=1:boxcolor=black@0.65:boxborderw=6[v%d]"
                    % (k, longest - lens[k], ff, esc(label), k))
        filt.append('[%d:a]aresample=44100,pan=mono|c0=c0,apad[a%d]' % (k, k))
    filt.append("[v0][v1]hstack,pad=iw:ih+44:0:44:black,drawtext=%stext='%s':x=12:y=10:fontsize=24:"
                "fontcolor=white[o]" % (ff, esc(title)))
    filt.append('[a0][a1]join=inputs=2:channel_layout=stereo[ao]')
    args += ['-filter_complex', ';'.join(filt), '-map', '[o]', '-map', '[ao]', '-t', '%.2f' % longest,
             '-c:v', 'libx264', '-pix_fmt', 'yuv420p', '-crf', '22', '-c:a', 'aac', '-b:a', '160k', out]
    r = subprocess.run(args, capture_output=True, text=True)
    if r.returncode:
        sys.exit('fixvideos: ffmpeg failed for %s:\n%s' % (name, r.stderr[-1500:]))


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument('out', nargs='?', default=os.path.join(ROOT, 'build', 'videos'))
    ap.add_argument('--only', nargs='+', help='these videos only (MD-NNN or the whole name)')
    a = ap.parse_args()
    for tool in ('ffmpeg', 'ffprobe'):
        if subprocess.run(['which', tool], capture_output=True).returncode:
            sys.exit('fixvideos: no %s on PATH' % tool)
    out = os.path.abspath(a.out)
    src = os.path.join(out, 'src')
    os.makedirs(src, exist_ok=True)
    for name, title, session in VIDEOS:
        if a.only and not any(name == o or name.startswith(o + '-') for o in a.only):
            continue
        fix = name.split('-', 2)[2]
        sides = []
        for label, f in (('Fix off (as in DOS)', None), ('Fix on', fix)):
            path = os.path.join(src, '%s-%s.mp4' % (session, f or 'off'))
            film(session, f, path)
            sides.append((label, path))
        dest = os.path.join(out, name + '.mp4')
        compose(name, '%s  %s: %s' % (name[:6], fix, title), sides, dest)
        print('fixvideos: %s (%.0f s)' % (dest, duration(dest)))
    return 0


if __name__ == '__main__':
    sys.exit(main())
