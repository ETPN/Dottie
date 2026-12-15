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


def r_keyhole(th: float, r_circ: float, tab_hw: float, tab_reach: float) -> float:
    """Circular pocket centered at (0,0) merged with an asymmetric -Y rectangular pin-tab recess."""
    s = math.sin(th)
    if s >= -1e-6:
        return r_circ
    c = abs(math.cos(th))
    r_x = tab_hw / c if c > 1e-6 else 1e6
    r_y = tab_reach / (-s)
    return max(r_circ, min(r_x, r_y))


def r_bayonet_ledges(base_r: float, th: float, depth: float) -> float:
    """4 internal bayonet retention ledges centered at 45, 135, 225, 315 deg (28 deg span)."""
    if depth <= 0.0:
        return base_r
    half_rad = math.radians(14.0)
    trans = math.radians(2.0)
    for deg in (45.0, 135.0, 225.0, 315.0):
        ba = math.radians(deg)
        d = abs((th - ba + math.pi) % (2.0 * math.pi) - math.pi)
        if d <= half_rad:
            return base_r - depth
        if d < half_rad + trans:
            t = 0.5 * (1.0 + math.cos(math.pi * (d - half_rad) / trans))
            return base_r - depth * t
    return base_r


def build_128_body() -> List[Tri]:
    # 52mm pod barrel (51.7 OD, 46.8 ID), front bezel 67.0 OD to clear 39.4mm round + 29.0x27.8mm 7-pin tab
    r_view = 32.8 * 0.5
    r_bezel = 67.0 * 0.5
    r_barrel_out = 51.7 * 0.5
    r_barrel_in = 46.8 * 0.5
    r_pcb_circ = 39.4 * 0.5
    tab_hw = 29.0 * 0.5
    tab_reach = 27.8

    def r_disp_pocket(th: float) -> float:
        return r_keyhole(th, r_pcb_circ, tab_hw, tab_reach)

    def r_pin_bay(th: float) -> float:
        return r_keyhole(th, r_barrel_in, tab_hw, tab_reach)

    def r_bore_with_rails(th: float) -> float:
        r = r_barrel_in
        for ra in (0.0, math.pi):
            d = abs((th - ra + math.pi) % (2.0 * math.pi) - math.pi)
            if 0.15 < d < 0.27:
                r = min(r, r_barrel_in - 2.2)
        return r

    rings = [
        (0.0,   lambda _: r_bezel - 1.2, lambda _: r_view + 1.1),
        (2.0,   lambda _: r_bezel,       lambda _: r_view),
        (2.4,   lambda _: r_bezel,       lambda _: r_view),
        (2.45,  lambda _: r_bezel,       r_disp_pocket),
        (6.8,   lambda _: r_bezel,       r_disp_pocket),
        (6.85,  lambda _: r_bezel,       r_pin_bay),
        (14.0,  lambda _: r_bezel,       r_pin_bay),
        (22.0,  lambda _: r_bezel,       lambda _: r_barrel_in),
        (22.05, lambda _: r_barrel_out,  lambda _: r_barrel_in),
        (22.5,  lambda _: r_barrel_out,  lambda _: r_barrel_in),
        (24.7,  lambda _: r_barrel_out,  r_bore_with_rails),
        (63.0,  lambda _: r_barrel_out,  r_bore_with_rails),
        (63.2,  lambda _: r_barrel_out,  lambda _: r_barrel_in),
        (69.2,  lambda _: r_barrel_out,  lambda _: r_barrel_in),
        (71.6,  lambda _: r_barrel_out,  lambda th: r_bayonet_ledges(r_barrel_in, th, 2.4)),
        (74.0,  lambda _: r_barrel_out,  lambda th: r_bayonet_ledges(r_barrel_in, th, 2.4)),
    ]
    return build_profile_shell(rings, n_seg=128)


def build_128_pcb_sled() -> List[Tri]:
    outer = ensure_ccw([
        (-16.8, -10.5), (16.8, -10.5),
        (16.8, -2.2),   (22.5, -2.2),
        (22.5, 2.2),    (17.5, 2.2),
        (17.5, 8.8),    (-17.5, 8.8),
        (-17.5, 2.2),   (-22.5, 2.2),
        (-22.5, -2.2),  (-16.8, -2.2),
    ])
    esp_bay = ensure_cw([
        (-14.6, -8.2), (-14.6, 6.4),
        (14.6, 6.4),   (14.6, -8.2),
    ])
    return extrude_2d(outer, [esp_bay], 0.0, 57.6, axis="z")


def build_bayonet_rear_cap(holes: List[List[Vec2]]) -> List[Tri]:
    """
    Build a single watertight 2-manifold bayonet twist-lock rear cap (z = 0..11.0mm).
    Inner port plate (r <= 18.1, z = 0..3.6) stitches cleanly to outer fluted grip +
    4-lug 45-deg ramped bayonet sleeve (r >= 18.1, z = 0..11.0).
    """
    n_seg = 128
    r_seam = 18.1
    r_outer_base = 51.7 * 0.5
    r_neck = 20.3
    r_lug = 22.8
    cap_t = 3.6
    spigot_len = 7.4

    outer_plate = circle_pts(0.0, 0.0, r_seam, segs=n_seg, ccw=True)
    holes_cw = [ensure_cw(h) for h in holes]
    merged = merge_holes_into_outer(outer_plate, holes_cw)
    cap_tris = ear_clip_triangulate(merged)

    tris: List[Tri] = []
    # Port plate bottom (z=0, normal -Z) and top (z=cap_t, normal +Z)
    for i0, i1, i2 in cap_tris:
        p0, p1, p2 = merged[i0], merged[i1], merged[i2]
        a2 = (p1[0] - p0[0]) * (p2[1] - p0[1]) - (p1[1] - p0[1]) * (p2[0] - p0[0])
        if abs(a2) <= 1e-10:
            continue
        tris.append(((p0[0], p0[1], cap_t), (p1[0], p1[1], cap_t), (p2[0], p2[1], cap_t)))
        tris.append(((p0[0], p0[1], 0.0), (p2[0], p2[1], 0.0), (p1[0], p1[1], 0.0)))

    # Side walls ONLY for the internal port holes (z = 0..cap_t)
    for hloop in holes_cw:
        m = len(hloop)
        for i in range(m):
            a = hloop[i]
            b = hloop[(i + 1) % m]
            a0, b0 = (a[0], a[1], 0.0), (b[0], b[1], 0.0)
            a1, b1 = (a[0], a[1], cap_t), (b[0], b[1], cap_t)
            tris.append((a0, b0, b1))
            tris.append((a0, b1, a1))

    # Outer fluted grip (flutes carved inward so max OD <= 51.7mm) + 4-lug bayonet sleeve
    def r_grip(th: float) -> float:
        return r_outer_base - 0.225 + 0.225 * math.cos(12.0 * th)

    def r_lug_profile(th: float, radial_extra: float) -> float:
        half_rad = math.radians(13.0)
        trans = math.radians(1.5)
        for deg in (45.0, 135.0, 225.0, 315.0):
            ba = math.radians(deg)
            d = abs((th - ba + math.pi) % (2.0 * math.pi) - math.pi)
            if d <= half_rad:
                return r_neck + radial_extra
            if d < half_rad + trans:
                t = 0.5 * (1.0 + math.cos(math.pi * (d - half_rad) / trans))
                return r_neck + radial_extra * t
        return r_neck

    sleeve_rings = [
        (0.0, r_grip),
        (cap_t, r_grip),
        (cap_t + 0.05, lambda _: r_neck),
        (cap_t + 2.5,  lambda _: r_neck),
        (cap_t + 5.0,  lambda th: r_lug_profile(th, r_lug - r_neck)),
        (cap_t + spigot_len, lambda th: r_lug_profile(th, r_lug - r_neck)),
    ]

    thetas = [(2.0 * math.pi * i) / n_seg for i in range(n_seg)]
    s_loops: List[List[Vec3]] = []
    for z, r_fn in sleeve_rings:
        ring: List[Vec3] = []
        for th in thetas:
            ro = r_fn(th)
            ring.append((ro * math.cos(th), ro * math.sin(th), z))
        s_loops.append(ring)

    # Seam circle at r_seam for z=0.0, z=cap_t, and top of spigot z=cap_t+spigot_len
    seam_bot = [(r_seam * math.cos(th), r_seam * math.sin(th), 0.0) for th in thetas]
    seam_mid = [(r_seam * math.cos(th), r_seam * math.sin(th), cap_t) for th in thetas]
    seam_top = [(r_seam * math.cos(th), r_seam * math.sin(th), cap_t + spigot_len) for th in thetas]

    # Sleeve outer wall
    for j in range(len(s_loops) - 1):
        r0, r1 = s_loops[j], s_loops[j + 1]
        for i in range(n_seg):
            ni = (i + 1) % n_seg
            tris.append((r0[i], r0[ni], r1[ni]))
            tris.append((r0[i], r1[ni], r1[i]))

    # Inner spigot bore wall (z = cap_t .. cap_t + 6.0, facing inward)
    for i in range(n_seg):
        ni = (i + 1) % n_seg
        tris.append((seam_mid[i], seam_top[ni], seam_mid[ni]))
        tris.append((seam_mid[i], seam_top[i], seam_top[ni]))

    # Bottom ring annulus (z = 0.0, r_seam -> r_grip, normal -Z)
    for i in range(n_seg):
        ni = (i + 1) % n_seg
        tris.append((seam_bot[i], seam_bot[ni], s_loops[0][ni]))
        tris.append((seam_bot[i], s_loops[0][ni], s_loops[0][i]))

    # Top spigot annulus (z = cap_t + 6.0, r_seam -> r_lug, normal +Z)
    top_outer = s_loops[-1]
    for i in range(n_seg):
        ni = (i + 1) % n_seg
        tris.append((top_outer[i], top_outer[ni], seam_top[ni]))
        tris.append((top_outer[i], seam_top[ni], seam_top[i]))

    return tris


def build_128_rear_cap() -> List[Tri]:
    holes: List[List[Vec2]] = []
    # USB cable slot (bottom)
    holes.append(rect_pts(0.0, -10.0, 12.0, 8.0, ccw=False))
    # MicroSD slot access (upper-left)
    holes.append(rect_pts(-5.5, 8.5, 14.0, 3.4, ccw=False))
    # MODE button: 3x6x5mm 2-pin DIP tact switch press-fit socket (6.3x3.8mm)
    holes.append(rect_pts(8.5, 8.5, 6.3, 3.8, ccw=False))
    # GPS pass-through (top)
    holes.append(circle_pts(0.0, 14.2, 2.25, segs=20, ccw=False))
    # Acoustic vent slots
    for sy in (-2.5, 0.5, 3.5):
        holes.append(rect_pts(0.0, sy, 15.0, 1.6, ccw=False))
    return build_bayonet_rear_cap(holes)


def build_185_body() -> List[Tri]:
    r_view = 45.8 * 0.5
    r_bezel = 58.6 * 0.5
    r_pcb = 50.6 * 0.5
    r_barrel_out = 51.7 * 0.5
    r_barrel_in = 46.8 * 0.5

    rings = [
        (0.0,   lambda _: r_bezel - 1.2, lambda _: r_view + 1.1),
        (2.0,   lambda _: r_bezel,       lambda _: r_view),
        (2.2,   lambda _: r_bezel,       lambda _: r_view),
        (2.25,  lambda _: r_bezel,       lambda _: r_pcb),
        (10.95, lambda _: r_bezel,       lambda _: r_pcb),
        (11.0,  lambda _: r_bezel,       lambda _: r_pcb),
        (12.9,  lambda _: r_bezel,       lambda _: r_barrel_in),
        (12.95, lambda _: r_barrel_out,  lambda _: r_barrel_in),
        (28.4,  lambda _: r_barrel_out,  lambda _: r_barrel_in),
        (33.6,  lambda _: r_barrel_out,  lambda _: r_barrel_in),
        (36.0,  lambda _: r_barrel_out,  lambda th: r_bayonet_ledges(r_barrel_in, th, 2.4)),
        (38.4,  lambda _: r_barrel_out,  lambda th: r_bayonet_ledges(r_barrel_in, th, 2.4)),
    ]
    return build_profile_shell(rings, n_seg=128)


def build_185_rear_cap() -> List[Tri]:
    holes: List[List[Vec2]] = []
    # USB-C right-angle slot (bottom)
    holes.append(rect_pts(0.0, -11.0, 12.0, 7.5, ccw=False))
    # GPS pass-through (top)
    holes.append(circle_pts(0.0, 14.0, 2.25, segs=20, ccw=False))
    # 2030 Speaker acoustic grille slots
    for sy in (-4.5, -1.5, 1.5, 4.5):
        holes.append(rect_pts(0.0, sy, 20.0, 1.6, ccw=False))
    return build_bayonet_rear_cap(holes)


def build_dash_stand() -> List[Tri]:
    """Tool-free snap-in 282-deg C-clip cradle (51.2mm ID, 78-deg top opening, 12-deg tilt)."""
    r_in = 51.2 * 0.5
    r_out = 59.2 * 0.5
    tilt_rad = math.radians(12.0)
    depth = 23.5
    tan_t = math.tan(tilt_rad)
    flange_h = 4.5 / math.cos(tilt_rad)
    half_open = math.radians(39.0)  # 78-deg top snap opening

    def make_section(z_val: float) -> List[Vec2]:
        y_foot = -37.0 - z_val * tan_t
        pts: List[Vec2] = []
        a_top_l = math.pi * 0.5 + half_open
        a_top_r = math.pi * 0.5 - half_open
        r_mid = 0.5 * (r_in + r_out)

        # Rounded/chamfered left snap tip
        pts.append((r_in * math.cos(a_top_l), r_in * math.sin(a_top_l)))
        pts.append((r_mid * math.cos(a_top_l - 0.04), r_mid * math.sin(a_top_l - 0.04)))
        pts.append((r_out * math.cos(a_top_l), r_out * math.sin(a_top_l)))

        # Left outer arc down to pedestal neck
        n_arc = 36
        a_neck_l = math.radians(220.0)
        for i in range(1, n_arc + 1):
            a = a_top_l + (a_neck_l - a_top_l) * (i / n_arc)
            pts.append((r_out * math.cos(a), r_out * math.sin(a)))

        # Flared pedestal foot (flat along y_foot -> constant Z_world=0 after tilt rotation)
        pts.append((-29.0, y_foot + flange_h))
        pts.append((-29.0, y_foot))
        pts.append((29.0, y_foot))
        pts.append((29.0, y_foot + flange_h))

        # Right outer arc up from pedestal neck
        a_neck_r = math.radians(320.0)
        a_end_r = a_top_r + 2.0 * math.pi
        for i in range(n_arc + 1):
            a = a_neck_r + (a_end_r - a_neck_r) * (i / n_arc)
            pts.append((r_out * math.cos(a), r_out * math.sin(a)))

        # Rounded/chamfered right snap tip
        pts.append((r_mid * math.cos(a_top_r + 0.04), r_mid * math.sin(a_top_r + 0.04)))
        pts.append((r_in * math.cos(a_top_r), r_in * math.sin(a_top_r)))

        # Inner 282-deg C-clip bore CW back to left tip
        a_in_l_cw = a_top_l - 2.0 * math.pi
        n_in = 64
        for i in range(1, n_in):
            a = a_top_r + (a_in_l_cw - a_top_r) * (i / n_in)
            pts.append((r_in * math.cos(a), r_in * math.sin(a)))

        return ensure_ccw(pts)

    sec0 = make_section(0.0)
    sec1 = make_section(depth)
    tris0 = ear_clip_triangulate(sec0)
    tris1 = ear_clip_triangulate(sec1)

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
        assert a2 > 1e-10, f"Inverted/degenerate stand sec0 tri: {a2}"
        tris.append((xform(a[0], a[1], 0.0), xform(c[0], c[1], 0.0), xform(b[0], b[1], 0.0)))
    for i0, i1, i2 in tris1:
        a, b, c = sec1[i0], sec1[i1], sec1[i2]
        a2 = (b[0] - a[0]) * (c[1] - a[1]) - (b[1] - a[1]) * (c[0] - a[0])
        assert a2 > 1e-10, f"Inverted/degenerate stand sec1 tri: {a2}"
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


def verify_fit_clearances() -> None:
    """Mathematically verify PCB sled & bayonet cap insertion/lock clearances."""
    r_barrel_in = 46.8 * 0.5
    r_neck = 20.3
    r_lug = 22.8
    spigot_len = 7.4

    def r_bore_with_rails(th: float) -> float:
        r = r_barrel_in
        for ra in (0.0, math.pi):
            d = abs((th - ra + math.pi) % (2.0 * math.pi) - math.pi)
            if 0.15 < d < 0.27:
                r = min(r, r_barrel_in - 2.2)
        return r

    def body_bayonet_r(th: float, depth: float) -> float:
        # depth d = 0.0 at rear rim -> d = 4.8mm inside barrel
        if depth <= 2.4:
            return r_bayonet_ledges(r_barrel_in, th, 2.4)
        if depth < 4.8:
            t = (depth - 2.4) / 2.4
            return r_bayonet_ledges(r_barrel_in, th, 2.4 * (1.0 - t))
        return r_barrel_in

    def cap_r(th: float, depth: float) -> float:
        # depth d measured inward from rear rim (cap seated flush: z_cap = 3.6 + d)
        if depth <= 2.5:
            return r_neck
        half_rad = math.radians(13.0)
        trans = math.radians(1.5)
        extra = r_lug - r_neck
        if depth < 5.0:
            extra *= (depth - 2.5) / 2.5
        for deg in (45.0, 135.0, 225.0, 315.0):
            ba = math.radians(deg)
            d = abs((th - ba + math.pi) % (2.0 * math.pi) - math.pi)
            if d <= half_rad:
                return r_neck + extra
            if d < half_rad + trans:
                t = 0.5 * (1.0 + math.cos(math.pi * (d - half_rad) / trans))
                return r_neck + extra * t
        return r_neck

    # 1. Sled perimeter vs body rails & bayonet ledges
    sled_pts = [
        (-16.8, -10.5), (16.8, -10.5),
        (16.8, -2.2),   (22.5, -2.2),
        (22.5, 2.2),    (17.5, 2.2),
        (17.5, 8.8),    (-17.5, 8.8),
        (-17.5, 2.2),   (-22.5, 2.2),
        (-22.5, -2.2),  (-16.8, -2.2),
    ]
    min_sled_rail_clr = 1e9
    min_sled_ledge_clr = 1e9
    for i in range(len(sled_pts)):
        x0, y0 = sled_pts[i]
        x1, y1 = sled_pts[(i + 1) % len(sled_pts)]
        for k in range(32):
            u = k / 32.0
            x = x0 + (x1 - x0) * u
            y = y0 + (y1 - y0) * u
            rp = math.hypot(x, y)
            th = math.atan2(y, x)
            min_sled_rail_clr = min(min_sled_rail_clr, r_bore_with_rails(th) - rp)
            min_sled_ledge_clr = min(min_sled_ledge_clr, r_bayonet_ledges(r_barrel_in, th, 2.4) - rp)
    assert min_sled_rail_clr >= 0.50, f"Sled/rail clearance too tight: {min_sled_rail_clr:.3f}"
    assert min_sled_ledge_clr >= 0.50, f"Sled/ledge clearance too tight: {min_sled_ledge_clr:.3f}"

    # 2 & 3. Cap inserted at 45 deg offset & locked at 0 deg offset
    min_ins_clr = 1e9
    min_lock_clr = 1e9
    for i in range(720):
        th = (2.0 * math.pi * i) / 720.0
        for s in range(38):
            d = s * (spigot_len / 37.0)
            br = body_bayonet_r(th, d)
            min_ins_clr = min(min_ins_clr, br - cap_r(th + math.radians(45.0), d))
            min_lock_clr = min(min_lock_clr, br - cap_r(th, d))
    assert min_ins_clr >= 0.50, f"Cap insertion clearance too tight: {min_ins_clr:.3f}"
    assert min_lock_clr >= 0.50, f"Cap locked clearance too tight: {min_lock_clr:.3f}"

    # 4. Mechanical engagement & 5. Axial clearance
    lock_overlap = r_lug - (r_barrel_in - 2.4)
    axial_clr = (74.0 - spigot_len) - (6.8 + 57.6)
    assert lock_overlap >= 1.50, f"Lock overlap too small: {lock_overlap:.3f}"
    assert axial_clr >= 1.00, f"Axial sled/cap clearance too small: {axial_clr:.3f}"

    # 6. 1.28" GC9A01 keyhole display pocket, outer wall & rear 7-pin Dupont clearance
    r_bezel = 67.0 * 0.5
    r_pcb_circ = 39.4 * 0.5
    tab_hw = 29.0 * 0.5
    tab_reach = 27.8
    min_disp_clr = 1e9
    for i in range(360):
        th = (2.0 * math.pi * i) / 360.0
        pkt_r = r_keyhole(th, r_pcb_circ, tab_hw, tab_reach)
        pcb_r = r_keyhole(th, 19.0, 13.5, 26.5)
        min_disp_clr = min(min_disp_clr, pkt_r - pcb_r)
        assert r_bezel - pkt_r >= 2.0, f"Bezel wall too thin at th={th:.2f}"
    assert min_disp_clr >= 0.69, f"Display pocket clearance too tight: {min_disp_clr:.3f}"

    pin_r = math.hypot(7.62, -24.5)
    t_clear = (r_keyhole(math.atan2(-24.5, 7.62), r_barrel_in, tab_hw, tab_reach) - pin_r) / (
        r_keyhole(math.atan2(-24.5, 7.62), r_barrel_in, tab_hw, tab_reach) - r_barrel_in
    )
    z_pin_clear = 14.0 + 8.0 * t_clear
    assert z_pin_clear >= 18.5, f"Header pin hits taper too early at z={z_pin_clear:.2f}"

    # 7. Dupont housing outer corner (8.89, -25.77) inside pin bay
    dup_th = math.atan2(-25.77, 8.89)
    dup_clr = r_keyhole(dup_th, r_barrel_in, tab_hw, tab_reach) - math.hypot(8.89, -25.77)
    assert dup_clr >= 1.5, f"Dupont housing corner too tight: {dup_clr:.3f}"

    # 8. 185 body & stand axial fit (23.5mm stand fits 25.5mm 185 rear barrel)
    rear_185_len = 38.4 - 12.9
    stand_depth = 23.5
    assert rear_185_len >= stand_depth + 1.5, f"185 rear barrel ({rear_185_len:.1f}) too short for stand ({stand_depth:.1f})"
    assert (38.4 - spigot_len - 12.9) >= 18.0, "185 rear speaker/wiring bay too short"

    print(
        f"[FIT OK] sled_rail>={min_sled_rail_clr:.2f}mm | sled_ledge>={min_sled_ledge_clr:.2f}mm | "
        f"cap_insert>={min_ins_clr:.2f}mm | cap_lock>={min_lock_clr:.2f}mm | "
        f"disp_pkt>={min_disp_clr:.2f}mm | pin_clr_z={z_pin_clear:.1f}mm | dup_clr={dup_clr:.2f}mm"
    )


def verify_generated_meshes(parts: Sequence[Tuple[str, Sequence[Tri]]]) -> None:
    part_map = {name: tris for name, tris in parts}

    # Dash stand must have a flat Z=0 VHB footprint >= 20mm deep
    stand_tris = part_map["dottie_dash_stand"]
    base_ys = [p[1] for tri in stand_tris for p in tri if p[2] <= 0.01]
    assert base_ys and (max(base_ys) - min(base_ys)) >= 20.0, "Dash stand Z=0 footprint not flat"

    # Rear caps must stay <= 51.7mm OD to fit 52mm pods
    for cap_name in ("dottie_128_rear_cap", "dottie_185_rear_cap"):
        max_r = max(math.hypot(p[0], p[1]) for tri in part_map[cap_name] for p in tri)
        assert max_r <= 51.701 * 0.5, f"{cap_name} OD {max_r * 2.0:.3f}mm exceeds 51.7mm"

    # 128 and 185 rear-cap port holes must leave >= 1.0mm margin inside r_seam=18.1mm
    r_seam = 18.1
    cap128_pts = [(0.0, -10.0, 12.0, 8.0), (-5.5, 8.5, 14.0, 3.4), (8.5, 8.5, 6.3, 3.8)]
    for cx, cy, w, h in cap128_pts:
        mr = math.hypot(abs(cx) + w * 0.5, abs(cy) + h * 0.5)
        assert r_seam - mr >= 1.0, f"128 rear cap port margin too small: {r_seam - mr:.2f}"
    assert r_seam - (14.2 + 2.25) >= 1.0, "128 GPS port margin too small"

    mr185_usb = math.hypot(6.0, 11.0 + 3.75)
    assert r_seam - mr185_usb >= 1.0, f"185 USB port margin too small: {r_seam - mr185_usb:.2f}"
    assert r_seam - (14.0 + 2.25) >= 1.0, "185 GPS port margin too small"


def main() -> None:
    verify_fit_clearances()
    out_dir = os.path.join(os.path.dirname(os.path.abspath(__file__)), "stl")
    parts = [
        ("dottie_128_body", build_128_body()),
        ("dottie_128_pcb_sled", build_128_pcb_sled()),
        ("dottie_128_rear_cap", build_128_rear_cap()),
        ("dottie_185_body", build_185_body()),
        ("dottie_185_rear_cap", build_185_rear_cap()),
        ("dottie_dash_stand", build_dash_stand()),
    ]
    verify_generated_meshes(parts)
    for name, tris in parts:
        validate_mesh(name, tris)
        write_binary_stl(os.path.join(out_dir, f"{name}.stl"), tris, f"Dottie {name}")


if __name__ == "__main__":
    main()
