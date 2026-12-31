#!/usr/bin/env python3
"""Exhume's tools/replay.py for dumps larger than memory: the same commands and the same results
(tools/md/rp.py and mdgolden.py run it), with three of its functions replaced:

- read_dump maps STATE.OUT instead of reading it, and cuts a section out of it when it is looked at;
- segment_words and ranges step over the stretches where both sides are equal, 4 KB at a time,
  instead of byte by byte. A stretch is stepped over only where the byte-by-byte loop would have
  found nothing, so the ranges are the same.

The session `quest` needs it: its STATE.OUT is 3.3 GB, and a comparison reads two of them.

    python3 tools/md/mdreplay.py COMMAND ...        (exhume/tools/replay.py's, with exhume.toml)
"""
import collections.abc, mmap, os, struct, sys

ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
_argv = sys.argv[1:]
sys.argv[1:] = ['--config', os.path.join(ROOT, 'exhume.toml')]    # read by replay.py's import
sys.path.insert(0, os.path.join(ROOT, 'exhume', 'tools'))
import replay as R                                                   # noqa: E402
sys.argv[1:] = _argv

STEP = 4096


class Sections(collections.abc.MutableMapping):
    """a checkpoint's sections, {tag: bytes}, each cut out of the mapped file when read"""
    __slots__ = ('data', 'at')

    def __init__(self, data):
        self.data, self.at = data, {}

    def __getitem__(self, tag):
        v = self.at[tag]
        return self.data[v[0]:v[0] + v[1]] if isinstance(v, tuple) else v

    def __setitem__(self, tag, v):
        self.at[tag] = v

    def __delitem__(self, tag):
        del self.at[tag]

    def __iter__(self):
        return iter(self.at)

    def __len__(self):
        return len(self.at)

    def __contains__(self, tag):
        return tag in self.at


def read_dump(path):
    """replay.py's read_dump over a mapped file"""
    if os.path.isdir(path):
        path = os.path.join(path, 'STATE.OUT')
    with open(path, 'rb') as f:
        if not os.fstat(f.fileno()).st_size:
            return []
        d = mmap.mmap(f.fileno(), 0, access=mmap.ACCESS_READ)
    p, out = 0, []
    while p + 20 <= len(d):
        if d[p:p + 4] != b'CKPT':
            raise SystemExit('%s: no checkpoint at byte %d' % (path, p))
        kind, n, ev, t, ns = struct.unpack_from('<HHIIH', d, p + 4)
        p += 18
        secs = Sections(d)
        for _ in range(ns):
            if p + 8 > len(d):
                break
            tag, ln = d[p:p + 4].decode('latin1'), struct.unpack_from('<I', d, p + 4)[0]
            p += 8
            secs[tag] = (p, max(0, min(ln, len(d) - p)))
            p += ln
        out.append(dict(kind=kind, n=n, events=ev, time=t, secs=secs))
    return out


_segment_words, _ranges = R.segment_words, R.ranges


def differing(x, y):
    """[(start, end)]: the stretches of STEP bytes, joined, outside which x and y are equal"""
    out = []
    n = min(len(x), len(y))
    if x[:n] == y[:n]:
        return out
    for i in range(0, n, STEP):
        if x[i:i + STEP] != y[i:i + STEP]:
            if out and out[-1][1] == i:
                out[-1][1] = min(i + STEP, n)
            else:
                out.append([i, min(i + STEP, n)])
    return out


def segment_words(x, y, sa, sb, rules_only=False):
    """replay.py's, run on each differing stretch, with the byte before it (a word may start
    there) and the byte after. Its loop goes byte by byte over equal bytes, so starting it later
    changes nothing"""
    out = []
    n = min(len(x), len(y))
    for lo, hi in differing(x, y):
        lo, hi = max(lo - 1, out[-1][1] if out else 0, 0), min(hi + 1, n)
        out += [(lo + a, lo + b) for a, b in _segment_words(x[lo:hi], y[lo:hi], sa, sb, rules_only)]
    return out


def ranges(a, b, skip=()):
    """replay.py's: the differing bytes outside skip, merged when 8 or fewer bytes apart"""
    out = []
    if a == b:
        return out
    skip = sorted(skip)
    for lo, hi in differing(a, b):
        near = [(s, e) for s, e in skip if s < hi and e > lo]
        for i in range(lo, hi):
            if a[i] != b[i] and not any(s <= i < e for s, e in near):
                if out and i - out[-1][1] <= 8:
                    out[-1][1] = i + 1
                else:
                    out.append([i, i + 1])
    return out


R.read_dump, R.segment_words, R.ranges = read_dump, segment_words, ranges

if __name__ == '__main__':
    sys.exit(R.main(_argv))
