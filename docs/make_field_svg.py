"""Run: python docs/make_field_svg.py docs/field_map.svg  (edit D below, then re-run). Writes docs/field_map.svg: the field to scale with dimensions in inches (same geometry as srcS2/location/field_map.cpp)."""
import sys

D = dict(viveBack=1.75, markBack=3.48, markSide=3.5, length=144, width=60, rampStart=16.5, rampLength=37.5, rampDepth=20.5,
         lowGoalCenter=29.5, lowGoalWidth=5, highGoalOffset=3, highGoalWidth=5, deadWidth=8, deadDepth=5)
ROBOT_LEN = 10

C = dict(bg='#ffffff', ink='#101418', soft='#5b6570', dim='#0b1f4b', floor='#e4e6e8', ramp='#c8a27a',
         plat='#ecd3a6', dead='#b4473f', red='#e53935', blue='#1e6fe5', robot='#d7deef')


def fmt(x):
    return ('%.2f' % x).rstrip('0').rstrip('.')


def geo(d):
    L, W = d['length'], d['width']
    edge = W - d['rampDepth']
    rampEnd = d['rampStart'] + d['rampLength']
    g0 = rampEnd + d['highGoalOffset']
    g1 = g0 + d['highGoalWidth']
    mid = (g0 + g1) / 2
    k0, k1, out = mid - d['deadWidth'] / 2, mid + d['deadWidth'] / 2, edge - d['deadDepth']
    lo, hi = d['lowGoalCenter'] - d['lowGoalWidth'] / 2, d['lowGoalCenter'] + d['lowGoalWidth'] / 2
    mir = lambda pts: [(L - u, v) for u, v in pts]
    rampA = [(d['rampStart'], edge), (rampEnd, edge), (rampEnd, W), (d['rampStart'], W)]
    deadR = [(k0, out), (k1, out), (k1, edge), (k0, edge)]
    return dict(L=L, W=W, edge=edge, rampEnd=rampEnd, g0=g0, g1=g1, k0=k0, k1=k1, out=out, lo=lo, hi=hi,
                floor=[(0, 0), (L, 0), (L, W), (L - d['rampStart'], W), (L - d['rampStart'], edge),
                       (d['rampStart'], edge), (d['rampStart'], W), (0, W)],
                plat=[(rampEnd, edge), (L - rampEnd, edge), (L - rampEnd, W), (rampEnd, W)],
                ramps=[rampA, mir(rampA)], dead=[deadR, mir(deadR)],
                goals=[('red', [(0, lo), (0, hi)]), ('blue', [(L, lo), (L, hi)]),
                       ('red', [(g0, edge), (g1, edge)]), ('blue', [(L - g1, edge), (L - g0, edge)])])


class View:
    """A window of the field (inches) drawn at scale s px/in, top-left of the drawing at (ox, oy)."""
    def __init__(self, u0, v1, s, ox, oy):
        self.u0, self.v1, self.s, self.ox, self.oy = u0, v1, s, ox, oy

    def X(self, u):
        return self.ox + (u - self.u0) * self.s

    def Y(self, v):
        return self.oy + (self.v1 - v) * self.s


out = []


def poly(v, pts, fill, extra=''):
    p = ' '.join('%.1f,%.1f' % (v.X(a), v.Y(b)) for a, b in pts)
    out.append(f'<polygon points="{p}" fill="{fill}" stroke="{C["soft"]}" stroke-width="1" {extra}/>')


def seg(v, pts, col, w):
    (a, b), (c, d) = pts
    out.append(f'<line x1="{v.X(a):.1f}" y1="{v.Y(b):.1f}" x2="{v.X(c):.1f}" y2="{v.Y(d):.1f}" '
               f'stroke="{col}" stroke-width="{w}" stroke-linecap="round"/>')


def text(x, y, t, cls='z', anchor='middle'):
    out.append(f'<text x="{x:.1f}" y="{y:.1f}" class="{cls}" text-anchor="{anchor}">{t}</text>')


def dim(x1, y1, x2, y2, label, side=1):
    """Dimension line with end ticks; label above (horizontal) or to the right (vertical); side=-1 flips."""
    t = 5
    horiz = abs(y2 - y1) < 1
    ticks = (f'M{x1:.1f},{y1 - t:.1f}V{y1 + t:.1f}M{x2:.1f},{y2 - t:.1f}V{y2 + t:.1f}' if horiz else
             f'M{x1 - t:.1f},{y1:.1f}H{x1 + t:.1f}M{x2 - t:.1f},{y2:.1f}H{x2 + t:.1f}')
    out.append(f'<path class="d" d="M{x1:.1f},{y1:.1f}L{x2:.1f},{y2:.1f}{ticks}"/>')
    if horiz:
        text((x1 + x2) / 2, y1 + (-7 if side > 0 else 17), label, 'dl')
    else:
        text(x1 + (8 if side > 0 else -8), (y1 + y2) / 2 + 4, label, 'dl', 'start' if side > 0 else 'end')


def clip_start(name, x, y, w, h):
    out.append(f'<clipPath id="{name}"><rect x="{x:.1f}" y="{y:.1f}" width="{w:.1f}" height="{h:.1f}"/></clipPath>'
               f'<g clip-path="url(#{name})">')


def clip_end(x, y, w, h):
    out.append(f'</g><rect x="{x:.1f}" y="{y:.1f}" width="{w:.1f}" height="{h:.1f}" fill="none" stroke="{C["soft"]}"/>')


def zones(v, g):
    poly(v, g['floor'], C['floor'])
    for r in g['ramps']:
        poly(v, r, C['ramp'])
    poly(v, g['plat'], C['plat'])
    for r in g['dead']:
        poly(v, r, C['dead'])
    for col, line in g['goals']:
        seg(v, line, C[col], 6)


def main(path):
    d, g = D, geo(D)
    Wpx = 1000
    # ---- whole field ----
    s = 6
    v = View(0, g['W'], s, 70, 70)
    text(20, 30, 'SportsBall field (top view, inches). Red end left, ramps along the top wall; blue mirrors red.', 'h', 'start')
    zones(v, g)
    text(v.X(g['L'] / 2), v.Y(g['W'] * 0.3), 'floor')
    for u in ((d['rampStart'] + g['rampEnd']) / 2, g['L'] - (d['rampStart'] + g['rampEnd']) / 2):
        text(v.X(u), v.Y((g['edge'] + g['W']) / 2) + 4, 'ramp')
    text(v.X(g['L'] / 2), v.Y((g['edge'] + g['W']) / 2) + 4, 'platform')
    text(v.X(0) + 8, v.Y(g['hi']) - 10, 'red low', 'z', 'start')
    text(v.X(g['L']) - 8, v.Y(d['lowGoalCenter']) + 4, 'blue low', 'z', 'end')
    dim(v.X(0), v.Y(0) + 20, v.X(g['L']), v.Y(0) + 20, fmt(g['L']), -1)
    dim(v.X(0) - 20, v.Y(0), v.X(0) - 20, v.Y(g['W']), fmt(g['W']), -1)
    yt = v.Y(g['W']) - 14
    dim(v.X(0), yt, v.X(d['rampStart']), yt, fmt(d['rampStart']))
    dim(v.X(d['rampStart']), yt, v.X(g['rampEnd']), yt, fmt(d['rampLength']) + ' ramp')
    dim(v.X(g['rampEnd']), yt, v.X(g['L'] - g['rampEnd']), yt, fmt(g['L'] - 2 * g['rampEnd']) + ' platform')
    dim(v.X(g['L'] - g['rampEnd']), yt, v.X(g['L'] - d['rampStart']), yt, fmt(d['rampLength']))
    dim(v.X(g['L'] - d['rampStart']), yt, v.X(g['L']), yt, fmt(d['rampStart']))
    dim(v.X(g['L']) + 18, v.Y(g['W']), v.X(g['L']) + 18, v.Y(g['edge']), fmt(d['rampDepth']))
    dim(v.X(0) + 70, v.Y(0), v.X(0) + 70, v.Y(d['lowGoalCenter']), fmt(d['lowGoalCenter']) + ' to low goal center')
    dim(v.X(0) + 16, v.Y(g['lo']), v.X(0) + 16, v.Y(g['hi']), fmt(d['lowGoalWidth']) + ' wide')
    bottom = v.Y(0) + 50

    # ---- detail 1: red high goal + dead zone ----
    s1 = 14
    u0, u1, v0, v1 = g['rampEnd'] - 6, max(g['k1'], g['g1']) + 6, g['out'] - 5, g['W']
    oy = bottom + 50
    text(20, oy - 22, 'Detail: red high goal on the platform edge + dead zone', 'h', 'start')
    d1 = View(u0, v1, s1, 40, oy)
    d1w, d1h = (u1 - u0) * s1, (v1 - v0) * s1
    clip_start('c1', 40, oy, d1w, d1h)
    zones(d1, g)
    clip_end(40, oy, d1w, d1h)
    text(d1.X(u0 + 3), d1.Y(g['edge'] + 2) + 4, 'ramp')
    text(d1.X((g['rampEnd'] + u1) / 2 + 2), d1.Y(g['W'] - 2) + 4, 'platform')
    text(d1.X(u0 + 3), d1.Y(v0 + 2), 'floor')
    ya = d1.Y(g['edge']) - 18
    dim(d1.X(g['rampEnd']), ya, d1.X(g['g0']), ya, fmt(d['highGoalOffset']))
    dim(d1.X(g['g0']), ya - 30, d1.X(g['g1']), ya - 30, fmt(d['highGoalWidth']) + ' basket')
    yb = d1.Y(g['out']) + 18
    dim(d1.X(g['k0']), yb, d1.X(g['k1']), yb, fmt(d['deadWidth']) + ' dead zone', -1)
    dim(d1.X(g['k1']) + 16, d1.Y(g['edge']), d1.X(g['k1']) + 16, d1.Y(g['out']), fmt(d['deadDepth']))

    # ---- detail 2: robot backed into a corner (Mark point) ----
    s2 = 22
    w = 2 * d['markSide']
    cu, cv = ROBOT_LEN + 5, w + 4
    ox2 = 40 + d1w + 90
    text(ox2, oy - 22, 'Detail: robot backed into a corner for a Mark', 'h', 'start')
    d2 = View(0, cv, s2, ox2, oy)
    poly(d2, [(0, 0), (cu, 0), (cu, cv), (0, cv)], C['floor'])
    out.append(f'<path d="M{d2.X(0)},{d2.Y(cv)}V{d2.Y(0)}H{d2.X(cu)}" stroke="{C["ink"]}" stroke-width="4" fill="none"/>')
    poly(d2, [(0, 0), (ROBOT_LEN, 0), (ROBOT_LEN, w), (0, w)], C['robot'], 'stroke-dasharray="4 3"')
    text(d2.X(ROBOT_LEN * 0.65), d2.Y(w * 0.25) + 4, 'robot, facing right')
    for vv in (0.7, w - 0.7):
        out.append(f'<circle cx="{d2.X(d["viveBack"]):.1f}" cy="{d2.Y(vv):.1f}" r="4" fill="{C["soft"]}"/>')
    out.append(f'<circle cx="{d2.X(d["markBack"]):.1f}" cy="{d2.Y(d["markSide"]):.1f}" r="6" fill="{C["red"]}"/>')
    text(d2.X(d['viveBack']) + 8, d2.Y(w - 0.7) + 4, 'Vive', 'z', 'start')
    text(d2.X(d['viveBack']) + 8, d2.Y(0.7) + 4, 'Vive', 'z', 'start')
    text(d2.X(d['markBack']) + 10, d2.Y(d['markSide']) - 10, 'Mark point', 'z', 'start')
    dim(d2.X(0), d2.Y(0) + 20, d2.X(d['markBack']), d2.Y(0) + 20, fmt(d['markBack']), -1)
    dim(d2.X(ROBOT_LEN) + 20, d2.Y(0), d2.X(ROBOT_LEN) + 20, d2.Y(d['markSide']), fmt(d['markSide']))
    dim(d2.X(0), d2.Y(w) - 16, d2.X(ROBOT_LEN), d2.Y(w) - 16, fmt(ROBOT_LEN) + ' robot')
    text(d2.X(0), d2.Y(0) + 64, 'end wall on the left, side wall below', 'z', 'start')

    H = oy + max(d1h, cv * s2) + 70
    head = (f'<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 {Wpx} {H:.0f}" width="{Wpx}" height="{H:.0f}" '
            f'font-family="Segoe UI, Helvetica, Arial, sans-serif">'
            f'<style>text{{font-size:13px;fill:{C["ink"]};paint-order:stroke;stroke:{C["bg"]};stroke-width:4px}}'
            f'.z{{fill:{C["soft"]};font-size:12px}}.h{{font-size:15px;font-weight:600}}'
            f'.dl{{fill:{C["dim"]};font-weight:600}}.d{{stroke:{C["dim"]};stroke-width:1.2;fill:none}}</style>'
            f'<rect width="100%" height="100%" fill="{C["bg"]}"/>')
    open(path, 'w', encoding='utf-8').write(head + '\n'.join(out) + '</svg>\n')


main(sys.argv[1])
