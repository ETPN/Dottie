#!/usr/bin/env python3
"""Generate and strictly verify watertight 2-manifold binary STLs for Dottie enclosures."""

from __future__ import annotations

import math
import os
import struct
from typing import Callable, List, Sequence, Tuple

Vec2 = Tuple[float, float]
Vec3 = Tuple[float, float, float]
Tri = Tuple[Vec3, Vec3, Vec3]


def sub3(a: Vec3, b: Vec3) -> Vec3:
    return (a[0] - b[0], a[1] - b[1], a[2] - b[2])


def cross3(a: Vec3, b: Vec3) -> Vec3:
    return (
        a[1] * b[2] - a[2] * b[1],
        a[2] * b[0] - a[0] * b[2],
        a[0] * b[1] - a[1] * b[0],
    )


def dot3(a: Vec3, b: Vec3) -> float:
    return a[0] * b[0] + a[1] * b[1] + a[2] * b[2]


def norm3(v: Vec3) -> Vec3:
    ln = math.sqrt(dot3(v, v))
    if ln < 1e-12:
        return (0.0, 0.0, 1.0)
    return (v[0] / ln, v[1] / ln, v[2] / ln)


def poly_area_2d(pts: Sequence[Vec2]) -> float:
    area = 0.0
    n = len(pts)
    for i in range(n):
        x1, y1 = pts[i]
        x2, y2 = pts[(i + 1) % n]
        area += x1 * y2 - x2 * y1
    return 0.5 * area


def ensure_ccw(pts: Sequence[Vec2]) -> List[Vec2]:
    res = list(pts)
    if poly_area_2d(res) < 0.0:
        res.reverse()
    return res


def ensure_cw(pts: Sequence[Vec2]) -> List[Vec2]:
    res = list(pts)
    if poly_area_2d(res) > 0.0:
        res.reverse()
    return res


def circle_pts(cx: float, cy: float, r: float, segs: int = 36, ccw: bool = True) -> List[Vec2]:
    pts: List[Vec2] = []
    for i in range(segs):
        a = (2.0 * math.pi * i) / segs
        if not ccw:
            a = -a
        pts.append((cx + r * math.cos(a), cy + r * math.sin(a)))
    return pts


def rect_pts(cx: float, cy: float, w: float, h: float, ccw: bool = True) -> List[Vec2]:
    hw, hh = w * 0.5, h * 0.5
    pts = [(cx - hw, cy - hh), (cx + hw, cy - hh), (cx + hw, cy + hh), (cx - hw, cy + hh)]
    return ensure_ccw(pts) if ccw else ensure_cw(pts)


def point_in_tri_2d(p: Vec2, a: Vec2, b: Vec2, c: Vec2) -> bool:
    def sgn(p1: Vec2, p2: Vec2, p3: Vec2) -> float:
        return (p1[0] - p3[0]) * (p2[1] - p3[1]) - (p2[0] - p3[0]) * (p1[1] - p3[1])

    d1 = sgn(p, a, b)
    d2 = sgn(p, b, c)
    d3 = sgn(p, c, a)
    has_neg = (d1 < -1e-9) or (d2 < -1e-9) or (d3 < -1e-9)
    has_pos = (d1 > 1e-9) or (d2 > 1e-9) or (d3 > 1e-9)
    return not (has_neg and has_pos)


def seg_intersect_proper(a: Vec2, b: Vec2, c: Vec2, d: Vec2) -> bool:
    def ccw_val(p1: Vec2, p2: Vec2, p3: Vec2) -> float:
        return (p2[0] - p1[0]) * (p3[1] - p1[1]) - (p2[1] - p1[1]) * (p3[0] - p1[0])

    d1 = ccw_val(c, d, a)
    d2 = ccw_val(c, d, b)
    d3 = ccw_val(a, b, c)
    d4 = ccw_val(a, b, d)
    return ((d1 > 1e-9 and d2 < -1e-9) or (d1 < -1e-9 and d2 > 1e-9)) and (
        (d3 > 1e-9 and d4 < -1e-9) or (d3 < -1e-9 and d4 > 1e-9)
    )


def merge_holes_into_outer(outer_ccw: List[Vec2], holes_cw: List[List[Vec2]]) -> List[Vec2]:
    """Merge CW holes into a CCW outer polygon using visibility bridges."""
    poly = list(outer_ccw)
    sorted_holes = sorted(
        [ensure_cw(h) for h in holes_cw],
        key=lambda h: max(p[0] for p in h),
        reverse=True,
    )

    def dist2(p: Vec2, q: Vec2) -> float:
        return (p[0] - q[0]) ** 2 + (p[1] - q[1]) ** 2

    def point_on_seg(p: Vec2, a: Vec2, b: Vec2) -> bool:
        cross = (b[0] - a[0]) * (p[1] - a[1]) - (b[1] - a[1]) * (p[0] - a[0])
        if abs(cross) > 1e-7:
            return False
        dot = (p[0] - a[0]) * (b[0] - a[0]) + (p[1] - a[1]) * (b[1] - a[1])
        return -1e-7 <= dot <= dist2(a, b) + 1e-7

    for h_pos, hole in enumerate(sorted_holes):
        # Try rightmost vertices of hole in descending X order
        h_order = sorted(range(len(hole)), key=lambda i: (hole[i][0], hole[i][1]), reverse=True)
        chosen_h = h_order[0]
        chosen_o = 0
        found = False

        for h_idx in h_order:
            hp = hole[h_idx]
            candidates = sorted(range(len(poly)), key=lambda i: dist2(poly[i], hp))
            for o_idx in candidates:
                op = poly[o_idx]
                if dist2(hp, op) < 1e-10:
                    continue
                blocked = False
                for k in range(len(poly)):
                    p1, p2 = poly[k], poly[(k + 1) % len(poly)]
                    if k == o_idx or (k + 1) % len(poly) == o_idx:
                        continue
                    if seg_intersect_proper(hp, op, p1, p2) or point_on_seg(p1, hp, op):
                        blocked = True
                        break
                if blocked:
                    continue
                for rem_idx in range(h_pos, len(sorted_holes)):
                    rh = sorted_holes[rem_idx]
                    for k in range(len(rh)):
                        p1, p2 = rh[k], rh[(k + 1) % len(rh)]
                        if rem_idx == h_pos and (k == h_idx or (k + 1) % len(rh) == h_idx):
                            continue
                        if seg_intersect_proper(hp, op, p1, p2) or point_on_seg(p1, hp, op):
                            blocked = True
                            break
                    if blocked:
                        break
                if not blocked:
                    chosen_h = h_idx
                    chosen_o = o_idx
                    found = True
                    break
            if found:
                break

        if not found:
            raise RuntimeError("Could not find unblocked bridge for hole")

        reordered_hole = hole[chosen_h:] + hole[:chosen_h]
        poly = (
            poly[: chosen_o + 1]
            + reordered_hole
            + [reordered_hole[0], poly[chosen_o]]
            + poly[chosen_o + 1 :]
        )

    return poly


def ear_clip_triangulate(poly_in: Sequence[Vec2]) -> List[Tuple[int, int, int]]:
    """Ear-clipping triangulation returning index triples into poly_in."""
    n = len(poly_in)
    if n < 3:
        return []
    indices = list(range(n))
    tris: List[Tuple[int, int, int]] = []
    guard = 0
    max_guard = n * n * 2

    while len(indices) > 3 and guard < max_guard:
        guard += 1
        clipped = False
        m = len(indices)
        for i in range(m):
            i_prev = indices[(i - 1) % m]
            i_curr = indices[i]
            i_next = indices[(i + 1) % m]
            a, b, c = poly_in[i_prev], poly_in[i_curr], poly_in[i_next]
            cross = (b[0] - a[0]) * (c[1] - a[1]) - (b[1] - a[1]) * (c[0] - a[0])
            if cross <= 1e-10:
                continue

            contains = False
            for j in range(m):
                idx = indices[j]
                if idx in (i_prev, i_curr, i_next):
                    continue
                p = poly_in[idx]
                if (abs(p[0] - a[0]) < 1e-9 and abs(p[1] - a[1]) < 1e-9) or \
                   (abs(p[0] - b[0]) < 1e-9 and abs(p[1] - b[1]) < 1e-9) or \
                   (abs(p[0] - c[0]) < 1e-9 and abs(p[1] - c[1]) < 1e-9):
                    continue
                if point_in_tri_2d(p, a, b, c):
                    contains = True
                    break

            if not contains:
                tris.append((i_prev, i_curr, i_next))
                del indices[i]
                clipped = True
                break

        if not clipped:
            # Fallback: relax collinearity slightly
            for i in range(m):
                i_prev = indices[(i - 1) % m]
                i_curr = indices[i]
                i_next = indices[(i + 1) % m]
                a, b, c = poly_in[i_prev], poly_in[i_curr], poly_in[i_next]
                cross = (b[0] - a[0]) * (c[1] - a[1]) - (b[1] - a[1]) * (c[0] - a[0])
                if cross >= -1e-7:
                    tris.append((i_prev, i_curr, i_next))
                    del indices[i]
                    clipped = True
                    break
            if not clipped:
                raise RuntimeError("Ear clipping stalled")

    if len(indices) == 3:
        a, b, c = poly_in[indices[0]], poly_in[indices[1]], poly_in[indices[2]]
        cross = (b[0] - a[0]) * (c[1] - a[1]) - (b[1] - a[1]) * (c[0] - a[0])
        if abs(cross) > 1e-10:
            tris.append((indices[0], indices[1], indices[2]))
    return tris


def extrude_2d(
    outer_ccw: List[Vec2],
    holes_cw: List[List[Vec2]],
    z0: float,
    z1: float,
    axis: str = "z",
) -> List[Tri]:
    """Extrude a 2D CCW outer polygon + CW holes from z0 to z1 along 'z' or 'x'."""
    outer = ensure_ccw(outer_ccw)
    holes = [ensure_cw(h) for h in holes_cw]
    merged = merge_holes_into_outer(outer, holes)
    cap_tris = ear_clip_triangulate(merged)

    def to3(p: Vec2, d: float) -> Vec3:
        if axis == "x":
            return (d, p[0], p[1])
        return (p[0], p[1], d)

    tris: List[Tri] = []
    # Top (z1) and Bottom (z0) caps
    for i0, i1, i2 in cap_tris:
        p0, p1, p2 = merged[i0], merged[i1], merged[i2]
        # Check non-zero 2D area to skip degenerate bridge triangles
        a2 = (p1[0] - p0[0]) * (p2[1] - p0[1]) - (p1[1] - p0[1]) * (p2[0] - p0[0])
        if abs(a2) <= 1e-10:
            continue
        if axis == "x":
            # (x, u, v): +x normal needs (p0, p1, p2) in (y, z)
            tris.append((to3(p0, z1), to3(p1, z1), to3(p2, z1)))
            tris.append((to3(p0, z0), to3(p2, z0), to3(p1, z0)))
        else:
            tris.append((to3(p0, z1), to3(p1, z1), to3(p2, z1)))
            tris.append((to3(p0, z0), to3(p2, z0), to3(p1, z0)))

    # Side walls from original unmerged loops (zero bridge artifacts!)
    for loop in [outer] + holes:
        n = len(loop)
        for i in range(n):
            a = loop[i]
            b = loop[(i + 1) % n]
            a0, b0 = to3(a, z0), to3(b, z0)
            a1, b1 = to3(a, z1), to3(b, z1)
            tris.append((a0, b0, b1))
            tris.append((a0, b1, a1))

    return tris


def build_profile_shell(
    rings: Sequence[Tuple[float, Callable[[float], float], Callable[[float], float]]],
    n_seg: int = 128,
) -> List[Tri]:
    """
    Build a watertight closed annular shell from Z-rings:
    rings = [(z, r_out_fn(theta), r_in_fn(theta)), ...] ordered front-to-back (increasing z).
    """
    thetas = [(2.0 * math.pi * i) / n_seg for i in range(n_seg)]
    m = len(rings)

    outer_loops: List[List[Vec3]] = []
    inner_loops: List[List[Vec3]] = []
    for z, r_out_fn, r_in_fn in rings:
        o_ring: List[Vec3] = []
        i_ring: List[Vec3] = []
        for th in thetas:
            ro = r_out_fn(th)
            ri = r_in_fn(th)
            if ro <= ri + 0.2:
                raise ValueError(f"Wall too thin at z={z}, theta={th}: ro={ro}, ri={ri}")
            c, s = math.cos(th), math.sin(th)
            o_ring.append((ro * c, ro * s, z))
            i_ring.append((ri * c, ri * s, z))
        outer_loops.append(o_ring)
        inner_loops.append(i_ring)

    tris: List[Tri] = []

    # Outer wall (increasing z)
    for j in range(m - 1):
        r0, r1 = outer_loops[j], outer_loops[j + 1]
        for i in range(n_seg):
            ni = (i + 1) % n_seg
            tris.append((r0[i], r0[ni], r1[ni]))
            tris.append((r0[i], r1[ni], r1[i]))

    # Inner wall (facing inward)
    for j in range(m - 1):
        r0, r1 = inner_loops[j], inner_loops[j + 1]
        for i in range(n_seg):
            ni = (i + 1) % n_seg
            tris.append((r0[i], r1[ni], r0[ni]))
            tris.append((r0[i], r1[i], r1[ni]))

    # Front cap (z = rings[0].z, normal -Z)
    fo, fi = outer_loops[0], inner_loops[0]
    for i in range(n_seg):
        ni = (i + 1) % n_seg
        tris.append((fi[i], fi[ni], fo[ni]))
        tris.append((fi[i], fo[ni], fo[i]))

    # Rear cap (z = rings[-1].z, normal +Z)
    bo, bi = outer_loops[-1], inner_loops[-1]
    for i in range(n_seg):
        ni = (i + 1) % n_seg
        tris.append((bo[i], bo[ni], bi[ni]))
        tris.append((bo[i], bi[ni], bi[i]))

    return tris


def validate_mesh(name: str, tris: Sequence[Tri]) -> None:
    if not tris:
        raise AssertionError(f"{name}: empty mesh")

    def qv(v: Vec3) -> Tuple[int, int, int]:
        return (round(v[0] * 10000), round(v[1] * 10000), round(v[2] * 10000))

    edge_counts = {}
    signed_vol = 0.0
    xs: List[float] = []
    ys: List[float] = []
    zs: List[float] = []

    for a, b, c in tris:
        n = cross3(sub3(b, a), sub3(c, a))
        area2 = math.sqrt(dot3(n, n))
        if area2 <= 1e-8:
            raise AssertionError(f"{name}: degenerate triangle {a}, {b}, {c}")
        signed_vol += dot3(a, cross3(b, c)) / 6.0

        qa, qb, qc = qv(a), qv(b), qv(c)
        for u, v in ((qa, qb), (qb, qc), (qc, qa)):
            edge_counts[(u, v)] = edge_counts.get((u, v), 0) + 1

        for p in (a, b, c):
            xs.append(p[0])
            ys.append(p[1])
            zs.append(p[2])

    open_edges = 0
    non_manifold = 0
    for (u, v), cnt in edge_counts.items():
        if cnt != 1:
            non_manifold += 1
        if edge_counts.get((v, u), 0) != 1:
            open_edges += 1

    if open_edges != 0 or non_manifold != 0:
        raise AssertionError(
            f"{name}: not watertight 2-manifold (open_edges={open_edges}, non_manifold={non_manifold})"
        )
    if signed_vol <= 0.0:
        raise AssertionError(f"{name}: inverted/zero volume ({signed_vol})")

    dx, dy, dz = max(xs) - min(xs), max(ys) - min(ys), max(zs) - min(zs)
    print(
        f"[OK] {name:22s} | tris={len(tris):6d} | size=({dx:5.1f} x {dy:5.1f} x {dz:5.1f}) mm | vol={signed_vol/1000.0:6.2f} cm3"
    )


def write_binary_stl(path: str, tris: Sequence[Tri], header_text: str) -> None:
    os.makedirs(os.path.dirname(path), exist_ok=True)
    header = header_text.encode("ascii", errors="ignore")[:80].ljust(80, b" ")
    with open(path, "wb") as f:
        f.write(header)
        f.write(struct.pack("<I", len(tris)))
        for a, b, c in tris:
            nx, ny, nz = norm3(cross3(sub3(b, a), sub3(c, a)))
            f.write(
                struct.pack(
                    "<12fH",
                    nx, ny, nz,
                    a[0], a[1], a[2],
                    b[0], b[1], b[2],
                    c[0], c[1], c[2],
                    0,
                )
            )


def r_rect(th: float, hw: float, hh: float) -> float:
    c = abs(math.cos(th))
    s = abs(math.sin(th))
    rc = hw / c if c > 1e-6 else 1e6
    rs = hh / s if s > 1e-6 else 1e6
    return min(rc, rs)


def r_with_bosses(base_r: float, th: float, boss_depth: float = 2.6, half_ang: float = 0.16) -> float:
    for ba in (math.pi * 0.25, math.pi * 0.75, math.pi * 1.25, math.pi * 1.75):
        d = abs((th - ba + math.pi) % (2.0 * math.pi) - math.pi)
        if d < half_ang:
            t = 0.5 * (1.0 + math.cos(math.pi * d / half_ang))
            return base_r - boss_depth * t
    return base_r


def build_128_body() -> List[Tri]:
    # 52mm pod barrel (51.7 OD, 46.8 ID), front bezel 64.0 OD to clear 38.8x46.4 GC9A01 PCB
    r_view = 32.8 * 0.5
    r_bezel = 64.0 * 0.5
    r_barrel_out = 51.7 * 0.5
    r_barrel_in = 46.8 * 0.5

    def r_pcb_pocket(th: float) -> float:
        return r_rect(th, 38.8 * 0.5, 46.4 * 0.5)

    def r_bore_with_rails(th: float) -> float:
        # Axial slide rails on left (pi) & right (0) walls to locate dottie_128_pcb_sled
        r = r_barrel_in
        for ra in (0.0, math.pi):
            d = abs((th - ra + math.pi) % (2.0 * math.pi) - math.pi)
            if 0.12 < d < 0.25:
                r = min(r, r_barrel_in - 2.2)
        return r

    def r_bore_rear_boss(th: float) -> float:
        return r_with_bosses(r_barrel_in, th, boss_depth=2.8, half_ang=0.17)

    rings = [
        (0.0,  lambda _: r_bezel - 1.2, lambda _: r_view + 1.1),
        (2.0,  lambda _: r_bezel,       lambda _: r_view),
        (2.4,  lambda _: r_bezel,       lambda _: r_view),
        (2.45, lambda _: r_bezel,       r_pcb_pocket),
        (6.6,  lambda _: r_bezel,       r_pcb_pocket),
        (6.65, lambda _: r_bezel,       lambda _: r_barrel_in),
        (8.5,  lambda _: r_bezel,       lambda _: r_barrel_in),
        (8.55, lambda _: r_barrel_out,  lambda _: r_barrel_in),
        (10.0, lambda _: r_barrel_out,  r_bore_with_rails),
        (63.8, lambda _: r_barrel_out,  r_bore_with_rails),
        (64.0, lambda _: r_barrel_out,  r_bore_rear_boss),
        (74.0, lambda _: r_barrel_out,  r_bore_rear_boss),
    ]
    return build_profile_shell(rings, n_seg=128)


def build_128_pcb_sled() -> List[Tri]:
    # Dual-deck axial PCB sled extruded along Z (0..58.0mm)
    # Cross section fits inside 46.8mm ID bore (rail span 45.8mm, R=22.9mm)
    # Lower deck supports ESP-WROOM-32 (29.0mm wide), upper mezzanine supports GY-521 + WWZMDiB SD + Mic + Buzzer
    outer = ensure_ccw([
        (-16.5, -10.5), (16.5, -10.5),  # Lower bridge bottom
        (16.5, -4.0),   (14.5, -4.0),   # Right ESP retention lip
        (14.5, -8.2),   (-14.5, -8.2),  # Lower floor top (ESP rests here)
        (-14.5, -4.0),  (-16.5, -4.0),  # Left ESP retention lip
        (-16.5, -8.2),  (-19.5, -2.5),  # Left strut to rail
        (-22.9, -2.5),  (-22.9, 2.5),   # Left barrel slide rail
        (-19.5, 2.5),   (-19.5, 6.5),   # Left mezzanine riser
        (-18.5, 6.5),   (-18.5, 9.0),   # Upper mezzanine top-left
        (18.5, 9.0),    (18.5, 6.5),    # Upper mezzanine top-right
        (19.5, 6.5),    (19.5, 2.5),    # Right mezzanine riser
        (22.9, 2.5),    (22.9, -2.5),   # Right barrel slide rail
        (19.5, -2.5),   (16.5, -8.2),   # Right strut back to lower deck
    ])
    # Wait: the outer polygon above self-touches at (-16.5, -8.2) & (16.5, -8.2) if we're not careful!
    # Keep struts cleanly separated by 2mm from the lower floor!
    outer = ensure_ccw([
        (-16.8, -10.5), (16.8, -10.5),
        (16.8, -2.5),   (22.9, -2.5),
        (22.9, 2.5),    (18.5, 2.5),
        (18.5, 8.8),    (-18.5, 8.8),
        (-18.5, 2.5),   (-22.9, 2.5),
        (-22.9, -2.5),  (-16.8, -2.5),
    ])
    # Single central hollow window for ESP-WROOM-32 + header pins + upper mezzanine air gap
    esp_bay = ensure_cw([
        (-14.6, -8.2), (-14.6, 6.4),
        (14.6, 6.4),   (14.6, -8.2),
    ])
    return extrude_2d(outer, [esp_bay], 0.0, 58.0, axis="z")


def build_128_rear_cap() -> List[Tri]:
    outer = circle_pts(0.0, 0.0, 51.7 * 0.5, segs=96, ccw=True)
    holes: List[List[Vec2]] = []
    # 4x M2.5 mounting holes on 42.0mm BCD
    for deg in (45.0, 135.0, 225.0, 315.0):
        a = math.radians(deg)
        holes.append(circle_pts(21.0 * math.cos(a), 21.0 * math.sin(a), 1.4, segs=24, ccw=False))
    # 2x M4 rear U-bracket mounting holes
    holes.append(circle_pts(-17.0, 0.0, 2.15, segs=24, ccw=False))
    holes.append(circle_pts(17.0, 0.0, 2.15, segs=24, ccw=False))
    # USB cable slot (bottom)
    holes.append(rect_pts(0.0, -11.0, 13.0, 9.0, ccw=False))
    # MicroSD slot access (upper-left)
    holes.append(rect_pts(-7.5, 9.5, 15.0, 3.6, ccw=False))
    # MODE button (upper-right)
    holes.append(circle_pts(10.5, 9.5, 3.6, segs=24, ccw=False))
    # GPS pass-through (top)
    holes.append(circle_pts(0.0, 16.5, 2.25, segs=20, ccw=False))
    # Acoustic vent slots
    for sy in (-3.0, 0.0, 3.0):
        holes.append(rect_pts(0.0, sy, 16.0, 1.6, ccw=False))

    return extrude_2d(outer, holes, 0.0, 4.5, axis="z")


def build_185_body() -> List[Tri]:
    # Waveshare 1.85" stepped 52mm automotive housing (58.6 bezel -> 51.7 barrel, 36.5mm deep)
    r_view = 45.8 * 0.5
    r_bezel = 58.6 * 0.5
    r_pcb = 50.6 * 0.5
    r_barrel_out = 51.7 * 0.5
    r_barrel_in = 46.8 * 0.5

    def r_bore_rear_boss(th: float) -> float:
        return r_with_bosses(r_barrel_in, th, boss_depth=2.8, half_ang=0.17)

    rings = [
        (0.0,  lambda _: r_bezel - 1.2, lambda _: r_view + 1.1),
        (2.0,  lambda _: r_bezel,       lambda _: r_view),
        (2.2,  lambda _: r_bezel,       lambda _: r_view),
        (2.25, lambda _: r_bezel,       lambda _: r_pcb),
        (10.95, lambda _: r_bezel,      lambda _: r_pcb),
        (11.0, lambda _: r_bezel,       lambda _: r_barrel_in),
        (11.05, lambda _: r_barrel_out, lambda _: r_barrel_in),
        (26.4, lambda _: r_barrel_out,  lambda _: r_barrel_in),
        (26.5, lambda _: r_barrel_out,  r_bore_rear_boss),
        (36.5, lambda _: r_barrel_out,  r_bore_rear_boss),
    ]
    return build_profile_shell(rings, n_seg=128)


def build_185_rear_cap() -> List[Tri]:
    outer = circle_pts(0.0, 0.0, 51.7 * 0.5, segs=96, ccw=True)
    holes: List[List[Vec2]] = []
    for deg in (45.0, 135.0, 225.0, 315.0):
        a = math.radians(deg)
        holes.append(circle_pts(21.0 * math.cos(a), 21.0 * math.sin(a), 1.4, segs=24, ccw=False))
    holes.append(circle_pts(-17.0, 0.0, 2.15, segs=24, ccw=False))
    holes.append(circle_pts(17.0, 0.0, 2.15, segs=24, ccw=False))
    # USB-C right-angle slot (bottom)
    holes.append(rect_pts(0.0, -12.0, 12.0, 8.0, ccw=False))
    # GPS pass-through (top)
    holes.append(circle_pts(0.0, 15.0, 2.25, segs=20, ccw=False))
    # 2030 Speaker acoustic grille slots
    for sy in (-4.5, -1.5, 1.5, 4.5):
        holes.append(rect_pts(0.0, sy, 22.0, 1.6, ccw=False))

    return extrude_2d(outer, holes, 0.0, 4.5, axis="z")


def build_dash_stand() -> List[Tri]:
    # Side profile in (Y, Z) extruded along X (-13.0 .. +13.0 = 26mm collar depth)
    # Wait: if extruded along X, the bore axis is X, so base is wider along X (26mm) and Z/Y form the ring + pedestal!
    # Wait: a 52mm barrel slips into the collar along the barrel axis; if we make the extrusion depth 26mm (collar_depth),
    # then the base sits at the bottom (-Z or -Y), and the split-clamp ring tilts by 12 deg?
    # Extruding along the collar bore axis gives an exact circular 52.1mm bore + 2.5mm top split + pedestal!
    # And a 12-degree driver tilt comes from angling the flat base 12 deg relative to the collar axis:
    # Let's extrude in (X, Y) along Z = 0..26mm? No, if Z is the collar axis, tilting the base tilts in X-Z or Y-Z.
    # Instead: keep the collar bore at 12 deg in Y-Z, and extrude the Y-Z side profile along X (-24..+24mm? No, bore is round!).
    # Wait: if bore is round in X-Y, then rotating by 12 deg in Y-Z simply rotates the vertices of a vertical extrusion!
    # Let's build the straight split-clamp collar + pedestal extruded along Z (0..28mm), then apply a clean 12-deg shear/pedestal angle at the bottom base so the base sits flat at Z=0? Even simpler:
    # Build straight split-clamp ring + tall neck extruded along the barrel axis (0..26mm), and slice/clamp base flat at Y=0? No, let's check:
    # A 12 deg upward tilt means the barrel axis is pitched 12 deg up from the flat dashboard!
    # If the collar is 26mm deep along the barrel axis, its outer/inner profile in (X, Y) is constant along its 26mm length,
    # and the flat dash base at the bottom is just the bottom of the pedestal pitched 12 deg!
    # Let's build the collar + neck along barrel-local Z in [-13, +13], transform to world:
    # world_y = local_y * cos(12) - local_z * sin(12)
    # world_z = local_y * sin(12) + local_z * cos(12)
    # Wait: if we transform only the collar, the bottom base wouldn't be horizontal unless we keep it simple:
    # Let's make the pedestal flare downward and sit flat on a 12-degree angled wedge, OR extrude the 2D (X, Y) cross-section along Z (26mm deep) with an integrated 12-deg angled base? Wait: in 2D (X, Y) extrusion along Z, a flat bottom in Y is parallel to the barrel axis (0 deg tilt).
    # To get a true 12-degree upward tilt on the dash, we can tilt the Z-layers linearly:
    # At each local Z slice, shift Y? No, shearing a circle makes an ellipse!
    # Better: build the collar + pedestal with Z = local barrel axis, and give the bottom foot a 12-deg ramp! Wait: if the foot is a 12-deg ramp along Z (`y_bottom(z)`), a 26mm deep stand with 12 deg tilt only drops `26 * tan(12 deg) = 5.5 mm` from front to back!
    # YES! A custom Z-modulated profile (exact same `extrude` topology as `build_profile_shell` or layered rings) where the circular bore stays 100% circular in world `(X, Y)`? Wait: if the barrel axis is tilted 12 deg relative to the dashboard, then in the barrel's own coordinate frame (`Z` = barrel axis), the dashboard plane is simply tilted by `12 deg` (`y_dash(z) = y0 - z * tan(12 deg)`), which means the circular collar stays an **EXACT 100% round circle** in `(X, Y)` while the pedestal foot meets the dashboard flat at `12 deg`!
    # Let's verify that!
    # Take the 2D cross-section of the split-clamp collar + flared pedestal in `(X, Y)`, and extrude it from `z = 0` to `z = 26.0`, where the bottom two vertices (`base_left`, `base_right`) have `y_base(z) = -38.0 - (26.0 - z) * math.tan(math.radians(12.0))`!
    # Wait: when you rotate the finished mesh by `-12 deg` around `X`, the bottom foot becomes **dead flat on Z=0** (the print bed / dashboard!) and the circular 52.1mm bore tilts **upward by +12 degrees** toward the driver, remaining an **exact circle** perpendicular to the barrel axis!
    # That is mathematically clean, zero-boolean, 100% watertight 2-manifold, and prints flat on the bed!

    r_in = 52.1 * 0.5
    r_out = 59.5 * 0.5
    tilt_rad = math.radians(12.0)
    depth = 26.0
    tan_t = math.tan(tilt_rad)

    # Build 2D cross-section in (X, Y) at a given z (only bottom foot Y changes with z!)
    def make_section(z_val: float) -> List[Vec2]:
        y_foot = -37.0 - (depth - z_val) * tan_t
        pts: List[Vec2] = []
        gap_half = 1.25
        ear_half_w = 7.5
        a_ear_l = math.pi * 0.5 + math.asin(ear_half_w / r_out)
        a_ear_r = math.pi * 0.5 - math.asin(ear_half_w / r_out)
        ai_r = math.pi * 0.5 - math.asin(gap_half / r_in)
        ai_l = math.pi * 0.5 + math.asin(gap_half / r_in)

        # Trace outer perimeter CCW starting from top-left split inner lip
        pts.append((-gap_half, r_in * math.sin(ai_l)))
        pts.append((-gap_half, r_out + 8.5))
        pts.append((-ear_half_w, r_out + 8.5))

        # Left arc down from left ear edge (a_ear_l -> 220 deg)
        n_arc = 36
        a_neck_l = math.radians(220.0)
        for i in range(n_arc + 1):
            a = a_ear_l + (a_neck_l - a_ear_l) * (i / n_arc)
            pts.append((r_out * math.cos(a), r_out * math.sin(a)))

        # Flared pedestal foot (flat along y_foot)
        pts.append((-29.0, y_foot + 4.5))
        pts.append((-29.0, y_foot))
        pts.append((29.0, y_foot))
        pts.append((29.0, y_foot + 4.5))

        # Right arc up from pedestal neck (320 deg -> a_ear_r + 2pi)
        a_neck_r = math.radians(320.0)
        a_end_r = a_ear_r + 2.0 * math.pi
        for i in range(n_arc + 1):
            a = a_neck_r + (a_end_r - a_neck_r) * (i / n_arc)
            pts.append((r_out * math.cos(a), r_out * math.sin(a)))

        # Right ear
        pts.append((ear_half_w, r_out + 8.5))
        pts.append((gap_half, r_out + 8.5))

        # Inner bore CW from top-right split back to top-left split (exclude final point == pts[0])
        ai_l_cw = ai_l - 2.0 * math.pi
        n_in = 64
        for i in range(n_in):
            a = ai_r + (ai_l_cw - ai_r) * (i / n_in)
            pts.append((r_in * math.cos(a), r_in * math.sin(a)))

        return ensure_ccw(pts)

    sec0 = make_section(0.0)
    sec1 = make_section(depth)
    tris0 = ear_clip_triangulate(sec0)
    tris1 = tris0

    def xform(x: float, y: float, z: float) -> Vec3:
        # Rotate by -12 deg around X so the foot lies flat on horizontal plane, then shift Z/Y
        c = math.cos(-tilt_rad)
        s = math.sin(-tilt_rad)
        ny = y * c - z * s
        nz = y * s + z * c
        # Map pedestal bottom to Z_world=0 (printing upright on dash base):
        # Currently Y is up, Z is bore axis. Swap so Z_world = Y_rotated (up), Y_world = Z_rotated (depth).
        return (x, nz, ny)

    tris: List[Tri] = []
    # Front (z=0) and Rear (z=depth) faces
    for i0, i1, i2 in tris0:
        a, b, c = sec0[i0], sec0[i1], sec0[i2]
        a2 = (b[0] - a[0]) * (c[1] - a[1]) - (b[1] - a[1]) * (c[0] - a[0])
        if abs(a2) > 1e-10:
            tris.append((xform(a[0], a[1], 0.0), xform(c[0], c[1], 0.0), xform(b[0], b[1], 0.0)))
    for i0, i1, i2 in tris1:
        a, b, c = sec1[i0], sec1[i1], sec1[i2]
        a2 = (b[0] - a[0]) * (c[1] - a[1]) - (b[1] - a[1]) * (c[0] - a[0])
        if abs(a2) > 1e-10:
            tris.append((xform(a[0], a[1], depth), xform(b[0], b[1], depth), xform(c[0], c[1], depth)))

    # Side walls connecting sec0 -> sec1
    n = len(sec0)
    assert n == len(sec1)
    for i in range(n):
        ni = (i + 1) % n
        a0 = xform(sec0[i][0], sec0[i][1], 0.0)
        b0 = xform(sec0[ni][0], sec0[ni][1], 0.0)
        a1 = xform(sec1[i][0], sec1[i][1], depth)
        b1 = xform(sec1[ni][0], sec1[ni][1], depth)
        tris.append((a0, b0, b1))
        tris.append((a0, b1, a1))

    # Shift Z so min Z == 0.0
    min_z = min(p[2] for tri in tris for p in tri)
    tris = [((a[0], a[1], a[2] - min_z), (b[0], b[1], b[2] - min_z), (c[0], c[1], c[2] - min_z)) for a, b, c in tris]

    # Check signed volume; if negative due to axis swap, flip winding
    sv = sum(dot3(a, cross3(b, c)) / 6.0 for a, b, c in tris)
    if sv < 0.0:
        tris = [(a, c, b) for a, b, c in tris]
    return tris


def main() -> None:
    out_dir = os.path.join(os.path.dirname(os.path.abspath(__file__)), "stl")
    parts = [
        ("dottie_128_body", build_128_body()),
        ("dottie_128_pcb_sled", build_128_pcb_sled()),
        ("dottie_128_rear_cap", build_128_rear_cap()),
        ("dottie_185_body", build_185_body()),
        ("dottie_185_rear_cap", build_185_rear_cap()),
        ("dottie_dash_stand", build_dash_stand()),
    ]
    for name, tris in parts:
        validate_mesh(name, tris)
        write_binary_stl(os.path.join(out_dir, f"{name}.stl"), tris, f"Dottie {name}")


if __name__ == "__main__":
    main()
