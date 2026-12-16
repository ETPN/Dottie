#!/usr/bin/env python3
"""
Generate 14 animated 120x120 GIF89a face packs (10 procedural 10-slot + 4 illustrated anime 12-slot) for Dottie
with true LZW compression and an independent LZW round-trip verifier.
"""

from __future__ import annotations

import hashlib
import json
import math
import os
import struct
from typing import Dict, List, Sequence, Tuple

W = 120
H = 120
SLOTS = ["idle", "happy", "brake", "accel", "corner", "dance", "scared", "surprised", "chime", "sleepy"]
ANIME_SLOTS = ["idle", "happy", "brake", "accel", "corner", "dance", "dance2", "dance3", "scared", "surprised", "chime", "sleepy"]

# 16-color shared global palette (4-bit indices 0..15)
PALETTE: List[Tuple[int, int, int]] = [
    (0, 0, 0),        # 0: Black (background)
    (255, 255, 255),  # 1: White
    (0, 229, 255),    # 2: Cyber Cyan
    (0, 110, 140),    # 3: Deep Cyan / Halo
    (255, 59, 92),    # 4: JDM Red / Alert
    (255, 195, 45),   # 5: Amber / Gold
    (44, 230, 155),   # 6: Terminal Green
    (12, 70, 42),     # 7: Dim Terminal Green
    (255, 120, 185),  # 8: Sakura Pink / Blush
    (175, 55, 255),   # 9: Synth Purple
    (55, 130, 255),   # 10: Electric Blue
    (255, 110, 30),   # 11: Warm Orange
    (160, 175, 195),  # 12: Cool Gray
    (40, 48, 62),     # 13: Dark Slate
    (115, 55, 0),     # 14: Dim Amber
    (255, 240, 160),  # 15: Soft Cream / Sparkle
]

# 5x7 pixel font for Pwnagotchi-style kaomoji
FONT_5X7: Dict[str, List[str]] = {
    "(": ["..#..", ".#...", "#....", "#....", "#....", ".#...", "..#.."],
    ")": ["..#..", "...#.", "....#", "....#", "....#", "...#.", "..#.."],
    "^": ["..#..", ".#.#.", "#...#", ".....", ".....", ".....", "....."],
    "_": [".....", ".....", ".....", ".....", ".....", ".....", "#####"],
    "-": [".....", ".....", ".....", "#####", ".....", ".....", "....."],
    ">": ["#....", ".#...", "..#..", "...#.", "..#..", ".#...", "#...."],
    "<": ["....#", "...#.", "..#..", ".#...", "..#..", "...#.", "....#"],
    "O": [".###.", "#...#", "#...#", "#...#", "#...#", "#...#", ".###."],
    "o": [".....", ".....", ".###.", "#...#", "#...#", "#...#", ".###."],
    "!": ["..#..", "..#..", "..#..", "..#..", "..#..", ".....", "..#.."],
    "?": [".###.", "#...#", "....#", "..##.", "..#..", ".....", "..#.."],
    "*": ["..#..", "#.#.#", ".###.", "#.#.#", ".....", ".....", "....."],
    "@": [".###.", "#...#", "#.###", "#.#.#", "#.###", "#....", ".###."],
    "X": ["#...#", "#...#", ".#.#.", "..#..", ".#.#.", "#...#", "#...#"],
    "w": [".....", ".....", "#...#", "#...#", "#.#.#", "#.#.#", ".#.#."],
    "~": [".....", ".....", ".#..#", "#.##.", ".....", ".....", "....."],
    ";": [".....", "..#..", "..#..", ".....", "..#..", "..#..", ".#..."],
    ":": [".....", "..#..", "..#..", ".....", "..#..", "..#..", "....."],
    "3": [".###.", "#...#", "....#", "..##.", "....#", "#...#", ".###."],
    "=": [".....", ".....", "#####", ".....", "#####", ".....", "....."],
    "#": [".#.#.", "#####", ".#.#.", ".#.#.", "#####", ".#.#.", "....."],
    "Z": ["#####", "....#", "...#.", "..#..", ".#...", "#....", "#####"],
    "z": [".....", ".....", "#####", "...#.", "..#..", ".#...", "#####"],
    " ": [".....", ".....", ".....", ".....", ".....", ".....", "....."],
}


def lzw_encode(pixels: Sequence[int], min_code_size: int = 4) -> bytes:
    """True GIF LZW compressor with clear/EOI codes and variable code widths up to 12 bits."""
    clear_code = 1 << min_code_size
    eoi_code = clear_code + 1

    out_bits: List[int] = []

    def emit(code: int, width: int) -> None:
        for b in range(width):
            out_bits.append((code >> b) & 1)

    table: Dict[Tuple[int, ...], int] = {(i,): i for i in range(clear_code)}
    next_code = eoi_code + 1
    code_size = min_code_size + 1

    emit(clear_code, code_size)
    buf: Tuple[int, ...] = (pixels[0],)

    for px in pixels[1:]:
        cand = buf + (px,)
        if cand in table:
            buf = cand
        else:
            emit(table[buf], code_size)
            if next_code < 4096:
                table[cand] = next_code
                next_code += 1
                if next_code > (1 << code_size) and code_size < 12:
                    code_size += 1
            else:
                emit(clear_code, code_size)
                table = {(i,): i for i in range(clear_code)}
                next_code = eoi_code + 1
                code_size = min_code_size + 1
            buf = (px,)

    emit(table[buf], code_size)
    if next_code >= (1 << code_size) and code_size < 12:
        code_size += 1
    emit(eoi_code, code_size)

    # Pack LSB-first into bytes
    out_bytes = bytearray()
    cur = 0
    bit_pos = 0
    for bit in out_bits:
        cur |= (bit << bit_pos)
        bit_pos += 1
        if bit_pos == 8:
            out_bytes.append(cur)
            cur = 0
            bit_pos = 0
    if bit_pos > 0:
        out_bytes.append(cur)
    return bytes(out_bytes)


def lzw_decode(data: bytes, min_code_size: int = 4) -> List[int]:
    """Independent GIF LZW decoder used to verify every generated GIF."""
    clear_code = 1 << min_code_size
    eoi_code = clear_code + 1

    bit_idx = 0
    total_bits = len(data) * 8

    def read_code(width: int) -> int:
        nonlocal bit_idx
        val = 0
        for b in range(width):
            byte_i = bit_idx >> 3
            if byte_i >= len(data):
                return eoi_code
            bit = (data[byte_i] >> (bit_idx & 7)) & 1
            val |= (bit << b)
            bit_idx += 1
        return val

    table: Dict[int, List[int]] = {i: [i] for i in range(clear_code)}
    next_code = eoi_code + 1
    code_size = min_code_size + 1

    out: List[int] = []
    prev: List[int] = []

    while bit_idx < total_bits:
        code = read_code(code_size)
        if code == clear_code:
            table = {i: [i] for i in range(clear_code)}
            next_code = eoi_code + 1
            code_size = min_code_size + 1
            prev = []
            continue
        if code == eoi_code:
            break

        if code in table:
            entry = table[code]
        elif code == next_code and prev:
            entry = prev + [prev[0]]
        else:
            raise AssertionError(f"Invalid LZW code {code} (next={next_code})")

        out.extend(entry)
        if prev and next_code < 4096:
            table[next_code] = prev + [entry[0]]
            next_code += 1
            if next_code >= (1 << code_size) and code_size < 12:
                code_size += 1
        prev = entry

    return out


def encode_gif89a(frames: Sequence[Tuple[bytearray, int]]) -> bytes:
    """Encode a list of (120x120 indexed pixel buffers, delay_ms) into GIF89a."""
    out = bytearray()
    out.extend(b"GIF89a")
    # Logical Screen Descriptor: 120x120, GCT flag=1, color res=7 (8-bit), sort=0, size=3 (16 colors)
    out.extend(struct.pack("<HHBBB", W, H, 0xF3, 0, 0))
    # Global Color Table (16 * 3 bytes)
    for r, g, b in PALETTE:
        out.extend(bytes((r, g, b)))

    # NETSCAPE2.0 Application Extension (infinite loop)
    out.extend(b"\x21\xFF\x0BNETSCAPE2.0\x03\x01\x00\x00\x00")

    for pixels, delay_ms in frames:
        assert len(pixels) == W * H
        delay_cs = max(2, min(500, round(delay_ms / 10)))
        # Graphic Control Extension: disposal=2 (restore bg), no transparency
        out.extend(struct.pack("<BBBBHBB", 0x21, 0xF9, 0x04, 0x08, delay_cs, 0x00, 0x00))
        # Image Descriptor: full 120x120 frame
        out.extend(struct.pack("<BHHHHB", 0x2C, 0, 0, W, H, 0x00))
        # LZW Minimum Code Size = 4
        out.append(4)
        compressed = lzw_encode(pixels, 4)
        for i in range(0, len(compressed), 255):
            chunk = compressed[i : i + 255]
            out.append(len(chunk))
            out.extend(chunk)
        out.append(0x00)  # Block Terminator

    out.append(0x3B)  # GIF Trailer
    return bytes(out)


def verify_gif(raw: bytes, expected_frames: Sequence[Tuple[bytearray, int]], label: str) -> None:
    if not raw.startswith(b"GIF89a"):
        raise AssertionError(f"{label}: missing GIF89a header")
    if raw[-1] != 0x3B:
        raise AssertionError(f"{label}: missing GIF trailer 0x3B")
    if len(raw) >= 60 * 1024:
        raise AssertionError(f"{label}: too large ({len(raw)} bytes)")
    w, h = struct.unpack("<HH", raw[6:10])
    if (w, h) != (W, H):
        raise AssertionError(f"{label}: bad dims {w}x{h}")

    # Parse image blocks and verify every frame decodes pixel-exact + GCE delay >= 2 cs
    pos = 13 + 16 * 3
    decoded_frames: List[List[int]] = []
    gce_delays: List[int] = []
    while pos < len(raw):
        b = raw[pos]
        if b == 0x3B:
            break
        if b == 0x21:
            ext_label = raw[pos + 1]
            if ext_label == 0xF9 and pos + 6 < len(raw):
                delay_cs = struct.unpack("<H", raw[pos + 4 : pos + 6])[0]
                gce_delays.append(delay_cs)
            pos += 2
            while True:
                sub = raw[pos]
                pos += 1
                if sub == 0:
                    break
                pos += sub
        elif b == 0x2C:
            pos += 10
            min_code = raw[pos]
            pos += 1
            lzw_bytes = bytearray()
            while True:
                sub = raw[pos]
                pos += 1
                if sub == 0:
                    break
                lzw_bytes.extend(raw[pos : pos + sub])
                pos += sub
            decoded_frames.append(lzw_decode(bytes(lzw_bytes), min_code))
        else:
            raise AssertionError(f"{label}: unexpected block 0x{b:02X} at {pos}")

    if len(decoded_frames) != len(expected_frames):
        raise AssertionError(f"{label}: frame count {len(decoded_frames)} != {len(expected_frames)}")
    if any(d < 2 for d in gce_delays):
        raise AssertionError(f"{label}: GCE delay < 2 cs ({gce_delays})")
    for idx in range(len(decoded_frames)):
        exp = list(expected_frames[idx][0])
        if decoded_frames[idx] != exp:
            raise AssertionError(f"{label}: LZW round-trip mismatch at frame {idx}")


# --- 120x120 Canvas Primitives (kept inside R <= 50 safe zone) ---
class Canvas:
    def __init__(self, bg: int = 0) -> None:
        self.px = bytearray([bg] * (W * H))

    def pset(self, x: int, y: int, col: int) -> None:
        if 0 <= x < W and 0 <= y < H:
            # Keep inside R=56 circle so edges never clip awkwardly
            dx = x - 60
            dy = y - 60
            if dx * dx + dy * dy <= 56 * 56:
                self.px[y * W + x] = col

    def rect(self, x: int, y: int, w: int, h: int, col: int) -> None:
        for yy in range(y, y + h):
            for xx in range(x, x + w):
                self.pset(xx, yy, col)

    def circle(self, cx: int, cy: int, r: int, col: int) -> None:
        r2 = r * r
        for yy in range(cy - r, cy + r + 1):
            for xx in range(cx - r, cx + r + 1):
                if (xx - cx) ** 2 + (yy - cy) ** 2 <= r2:
                    self.pset(xx, yy, col)

    def round_rect(self, x: int, y: int, w: int, h: int, r: int, col: int) -> None:
        r = max(0, min(r, (w - 1) // 2, (h - 1) // 2))
        self.rect(x + r, y, w - 2 * r, h, col)
        self.rect(x, y + r, w, h - 2 * r, col)
        if r > 0:
            self.circle(x + r, y + r, r, col)
            self.circle(x + w - r - 1, y + r, r, col)
            self.circle(x + r, y + h - r - 1, r, col)
            self.circle(x + w - r - 1, y + h - r - 1, r, col)

    def line(self, x0: int, y0: int, x1: int, y1: int, thick: int, col: int) -> None:
        steps = max(1, int(math.hypot(x1 - x0, y1 - y0) * 1.5))
        rad = max(0, thick // 2)
        for i in range(steps + 1):
            t = i / steps
            x = round(x0 + (x1 - x0) * t)
            y = round(y0 + (y1 - y0) * t)
            if rad == 0:
                self.pset(x, y, col)
            else:
                self.circle(x, y, rad, col)

    def star4(self, cx: int, cy: int, r_out: int, col: int) -> None:
        self.line(cx - r_out, cy, cx + r_out, cy, 2, col)
        self.line(cx, cy - r_out, cx, cy + r_out, 2, col)
        self.circle(cx, cy, max(1, r_out // 3), col)

    def text(self, s: str, cx: int, cy: int, scale: int, col: int) -> None:
        total_w = len(s) * 6 * scale - scale
        sx = cx - total_w // 2
        sy = cy - (7 * scale) // 2
        for idx, ch in enumerate(s):
            glyph = FONT_5X7.get(ch, FONT_5X7[" "])
            gx = sx + idx * 6 * scale
            for r_i, row in enumerate(glyph):
                for c_i, bit in enumerate(row):
                    if bit == "#":
                        self.rect(gx + c_i * scale, sy + r_i * scale, scale, scale, col)

    def scanlines(self, every: int = 2, replace_col: int = 0) -> None:
        for y in range(0, H, every):
            for x in range(W):
                if self.px[y * W + x] != 0:
                    self.px[y * W + x] = replace_col


def draw_eq5(c: Canvas, cx: int, cy: int, f: int, col: int) -> None:
    """5-bar symmetric equalizer mouth matching Dottie's Dancing style."""
    weights = (0.55, 0.85, 1.0, 0.85, 0.55)
    for i, w_scale in enumerate(weights):
        wave = 0.35 + 0.65 * abs(math.sin(f * 1.15 + i * 1.15))
        bh = max(4, round((4.0 + wave * 12.0 * w_scale)))
        bx = cx - 14 + i * 6
        c.round_rect(bx, cy - bh // 2, 4, bh, 2, col)


def make_neon_pulse(slot: str) -> List[Tuple[bytearray, int]]:
    frames = []
    for f in range(5):
        c = Canvas(0)
        pulse = (f % 2 == 0)
        ey = 52 + (int(round(math.sin(f * 1.25) * 4)) if slot == "dance" else 0)
        ex_off = -6 if slot == "corner" else (4 if slot == "idle" and f == 3 else ((1 if pulse else -1) if slot == "scared" else 0))
        col = 4 if slot in ("brake", "scared") else (5 if slot in ("surprised", "chime") else (9 if slot == "dance" else (6 if slot == "accel" else 2)))
        halo = 3 if col == 2 else 13
        eh = 4 if (slot == "idle" and f == 4) or slot == "sleepy" else (22 if slot in ("scared", "surprised") else 18)
        ew = 14 if slot != "scared" else 16
        for idx, sx in enumerate((-20, 20)):
            x = 60 + sx + ex_off
            if slot == "brake":
                arm = x - 7 if idx == 0 else x + 7
                tip = x + 7 if idx == 0 else x - 7
                c.line(arm, ey - 7, tip, ey, 4, col)
                c.line(arm, ey + 7, tip, ey, 4, col)
            else:
                c.round_rect(x - ew // 2 - 2, ey - eh // 2 - 2, ew + 4, eh + 4, 6, halo)
                c.round_rect(x - ew // 2, ey - eh // 2, ew, eh, 5, col)
                if slot == "scared":
                    c.circle(x, ey, 3, 0)
                elif eh > 8:
                    c.circle(x - 2 + (1 if slot == "happy" and pulse else 0), ey - 3, 2, 1)
        if slot == "dance":
            draw_eq5(c, 60, 77, f, col)
        elif slot == "happy":
            c.line(48, 76, 60, 82 if pulse else 80, 3, col)
            c.line(60, 82 if pulse else 80, 72, 76, 3, col)
        elif slot in ("brake", "scared", "surprised"):
            c.circle(60, 78, 7 if (slot == "surprised" and pulse) else (6 if pulse else 5), col)
            c.circle(60, 78, 3, 0)
        elif slot == "accel":
            c.round_rect(44, 75, 32, 5, 2, 6 if pulse else 2)
        elif slot == "corner":
            c.line(48 + (f % 2), 77, 68, 74, 3, col)
        elif slot == "chime":
            c.circle(60, 78, 4, 5)
            if pulse:
                c.line(90, 42, 95, 36, 2, 5)
                c.line(92, 50, 98, 48, 2, 5)
        elif slot == "sleepy":
            c.circle(60, 78, 3 if pulse else 2, 3)
            if f >= 1:
                c.text("z", 86, 36 - f * 2, 1, 2 if pulse else 15)
        else:
            c.line(50, 77, 70, 77, 3, col)
        frames.append((c.px, 230 if slot == "sleepy" else (120 if slot in ("dance", "scared") else 180)))
    return frames


def make_cozmo_bot(slot: str) -> List[Tuple[bytearray, int]]:
    frames = []
    for f in range(5):
        c = Canvas(0)
        pulse = (f % 2 == 0)
        col = 4 if slot in ("brake", "scared") else (5 if slot in ("surprised", "chime") else (6 if slot == "accel" else 2))
        ey = 58 + (int(round(math.sin(f * 1.5) * 4)) if slot == "dance" else (-2 if slot in ("happy", "brake") and pulse else 0))
        ex_off = (-7 + (1 if pulse else 0)) if slot == "corner" else (5 if slot == "idle" and f == 2 else ((1 if pulse else -1) if slot == "scared" else 0))
        eh = 3 if (slot == "idle" and f == 4) or slot == "sleepy" else (24 if slot in ("scared", "surprised") else (14 if slot == "accel" else 20))
        ew = 18
        for idx, sx in enumerate((-20, 20)):
            x = 60 + sx + ex_off
            c.round_rect(x - ew // 2, ey - eh // 2, ew, eh, 6, col)
            if slot == "happy":
                c.rect(x - ew // 2, ey + 3, ew, eh // 2, 0)
            elif slot == "brake":
                if idx == 0:
                    c.line(x - 10, ey - 10, x + 10, ey - 3, 5, 0)
                else:
                    c.line(x - 10, ey - 3, x + 10, ey - 10, 5, 0)
            elif slot == "scared":
                c.circle(x + (1 if pulse else -1), ey, 4, 0)
            elif slot == "surprised":
                c.circle(x, ey, 3 if pulse else 2, 1)
        if slot == "accel":
            c.line(24 + (f * 3) % 12, 42, 34 + (f * 3) % 12, 42, 2, 6)
        elif slot == "chime" and pulse:
            c.text("!", 92, 42, 2, 5)
        elif slot == "dance":
            draw_eq5(c, 60, 81, f, col)
        elif slot == "sleepy":
            c.text("z", 86, 36 - f * 2, 1, 2 if pulse else 3)
        c.scanlines(2, 0)
        frames.append((c.px, 220 if slot == "sleepy" else (110 if slot in ("dance", "scared") else 170)))
    return frames


def make_pwn_cyber(slot: str) -> List[Tuple[bytearray, int]]:
    face_map = {
        "idle": ["(-_-)", "(o_o)", "(-_-)", "(^_~)", "(-_-)"],
        "happy": ["(^w^)", "(^o^)", "(^w^)", "(*w*)"],
        "brake": ["(>_<)", "(!_!)", "(>_<)", "(!_!)"],
        "accel": ["(O_O)", "(>_>)", "(O_O)", "(^o^)"],
        "corner": ["(<_<)", "(<_<)", "(o_<)", "(<_<)"],
        "dance": ["(~o~)", "(^o^)", "(~w~)", "(^w^)"],
        "scared": ["(X_X)", "(@_@)", "(X_X)", "(@_@)"],
        "surprised": ["(O_O)", "(!_!)", "(O_O)", "(!_!)"],
        "chime": ["(?_?)", "(!_!)", "(?_?)", "(!_!)"],
        "sleepy": ["(-_-)z", "(-_-)Z", "(-_-)z", "(-_-)"],
    }
    seq = face_map[slot]
    frames = []
    for f, txt in enumerate(seq):
        c = Canvas(0)
        col = 4 if slot in ("brake", "scared") else (5 if slot in ("surprised", "chime") else 6)
        c.round_rect(20, 32, 80, 56, 8, 7)
        c.round_rect(22, 34, 76, 52, 7, 0)
        c.text(txt, 60, 58, 2, col)
        # Blinking terminal prompt cursor
        if f % 2 == 0:
            c.rect(52, 74, 16, 4, col)
        frames.append((c.px, 160 if slot in ("dance", "scared") else 240))
    return frames


def make_neko_pixel(slot: str) -> List[Tuple[bytearray, int]]:
    frames = []
    for f in range(5):
        c = Canvas(0)
        pulse = (f % 2 == 0)
        col = 4 if slot in ("brake", "scared") else (5 if slot in ("surprised", "chime") else (6 if slot == "accel" else 1))
        by = int(round(math.sin(f * 1.4) * 3)) if slot == "dance" else 0
        # Cat ears (pointed triangles via thick lines)
        for sx in (-1, 1):
            ex = 60 + sx * 24
            c.line(ex - sx * 10, 36 + by, ex, 22 + by, 4, 8)
            c.line(ex, 22 + by, ex + sx * 8, 40 + by, 4, 8)
        # Eyes
        ex_off = (-5 + (1 if pulse else 0)) if slot == "corner" else ((1 if pulse else -1) if slot == "scared" else 0)
        if slot == "happy" or (slot == "idle" and f == 4):
            for sx in (-16, 16):
                c.line(60 + sx - 6, 54 + by, 60 + sx, 48 + by, 3, col)
                c.line(60 + sx, 48 + by, 60 + sx + 6, 54 + by, 3, col)
        elif slot == "sleepy":
            for sx in (-16, 16):
                c.line(60 + sx - 6, 52 + by, 60 + sx + 6, 52 + by, 3, 12)
        elif slot == "brake":
            c.line(38, 48, 50, 53, 3, col)
            c.line(38, 58, 50, 53, 3, col)
            c.line(82, 48, 70, 53, 3, col)
            c.line(82, 58, 70, 53, 3, col)
        else:
            r = 8 if slot in ("scared", "surprised") else 6
            for sx in (-16, 16):
                c.circle(60 + sx + ex_off, 52 + by, r, col)
                if slot == "scared":
                    c.circle(60 + sx + ex_off, 52 + by, 2, 0)
                elif slot == "accel":
                    c.circle(60 + sx + 2, 50 + by, 2, 1 if pulse else 0)
                elif slot == "chime":
                    c.circle(60 + sx, 52 + by, 2, 1 if pulse else 5)
        # Pink cheek blush & whiskers
        for sx in (-26, 26):
            c.rect(60 + sx - 4, 62 + by, 8, 4, 8)
        # ':3' cat mouth or 5-bar dance equalizer
        if slot == "dance":
            draw_eq5(c, 60, 73 + by, f, 8)
        elif slot in ("brake", "scared", "surprised"):
            c.circle(60, 72 + by, 6 if (slot in ("surprised", "brake") and pulse) else 5, 4 if slot != "surprised" else 5)
            c.circle(60, 72 + by, 2, 0)
        else:
            c.text(":3", 60, 70 + by + (1 if slot == "happy" and pulse else 0), 2, 8)
        if slot == "chime" and pulse:
            c.text("!", 92, 42, 2, 5)
        elif slot == "sleepy":
            c.text("z", 86, 38 - f * 2, 1, 15 if pulse else 12)
        frames.append((c.px, 220 if slot == "sleepy" else (130 if slot == "dance" else 190)))
    return frames


def make_mecha_visor(slot: str) -> List[Tuple[bytearray, int]]:
    frames = []
    for f in range(5):
        c = Canvas(0)
        pulse = (f % 2 == 0)
        col = 4 if slot in ("brake", "scared") else (5 if slot in ("surprised", "chime") else (6 if slot == "accel" else 2))
        c.round_rect(22, 42, 76, 36, 6, 13)
        c.round_rect(25, 45, 70, 30, 4, 0)
        ox = -8 if slot == "corner" else (4 * (f % 3 - 1) if slot == "dance" else ((1 if pulse else -1) if slot == "scared" else 0))
        if slot in ("scared", "surprised"):
            c.line(34 + ox, 52, 54 + ox, 60, 4, col)
            c.line(86 + ox, 52, 66 + ox, 60, 4, col)
            c.circle(60, 62, 6 if pulse else 4, col)
        elif slot == "happy":
            c.line(34, 60, 44, 52 if pulse else 54, 4, col)
            c.line(44, 52 if pulse else 54, 54, 60, 4, col)
            c.line(66, 60, 76, 52 if pulse else 54, 4, col)
            c.line(76, 52 if pulse else 54, 86, 60, 4, col)
        elif slot == "brake":
            c.line(34, 52, 52, 60, 5, col)
            c.line(34, 68, 52, 60, 5, col)
            c.line(86, 52, 68, 60, 5, col)
            c.line(86, 68, 68, 60, 5, col)
        elif slot == "sleepy":
            c.line(34, 60, 52, 60, 3, 3)
            c.line(68, 60, 86, 60, 3, 3)
            c.text("z", 86, 36 - f * 2, 1, 3 if pulse else 12)
        else:
            c.line(32 + ox, 54, 54 + ox, 62, 5, col)
            c.line(88 + ox, 54, 66 + ox, 62, 5, col)
        if slot == "chime" and pulse:
            c.text("!", 92, 40, 2, 5)
        if slot == "dance":
            draw_eq5(c, 60, 84, f, col)
        else:
            for i in range(-1, 2):
                c.rect(60 + i * 10 - 3, 84, 6, 3, col if (f + i) % 2 == 0 else 13)
        frames.append((c.px, 110 if slot in ("brake", "scared") else 160))
    return frames


def make_retro_crt(slot: str) -> List[Tuple[bytearray, int]]:
    frames = []
    for f in range(5):
        c = Canvas(0)
        pulse = (f % 2 == 0)
        col = 4 if slot in ("brake", "scared") else (6 if slot == "accel" else 5)
        dim = 14
        c.round_rect(24, 30, 72, 60, 10, dim)
        c.round_rect(27, 33, 66, 54, 8, 0)
        eh = 3 if (slot == "idle" and f == 4) or slot == "sleepy" else (18 if slot in ("scared", "surprised") else 14)
        ox = (-6 + (1 if pulse else 0)) if slot == "corner" else ((1 if pulse else -1) if slot == "scared" else 0)
        for idx, sx in enumerate((-14, 14)):
            if slot == "brake":
                arm = 60 + sx - 5 if idx == 0 else 60 + sx + 5
                tip = 60 + sx + 5 if idx == 0 else 60 + sx - 5
                c.line(arm, 46, tip, 52, 3, col)
                c.line(arm, 58, tip, 52, 3, col)
            else:
                c.round_rect(60 + sx - 5 + ox, 52 - eh // 2, 10, eh, 3, col)
        if slot == "dance":
            draw_eq5(c, 60, 72, f, col)
        elif slot == "happy":
            c.line(48, 70, 60, 76 if pulse else 74, 3, col)
            c.line(60, 76 if pulse else 74, 72, 70, 3, col)
        elif slot in ("scared", "surprised", "brake"):
            c.circle(60, 72, 6 if (slot in ("surprised", "brake") and pulse) else 5, col)
            c.circle(60, 72, 2, 0)
        elif slot == "accel":
            c.rect(42 + (f * 3) % 10, 71, 28, 4, col)
        elif slot == "chime":
            c.circle(60, 72, 4, 5)
            if pulse:
                c.text("!", 84, 42, 1, 5)
        elif slot == "sleepy":
            c.circle(60, 72, 2, dim)
            c.text("z", 82, 40 - f * 2, 1, 5 if pulse else dim)
        else:
            c.rect(50, 72, 20, 3 if pulse else 2, col)
        c.scanlines(2, 0)
        frames.append((c.px, 160))
    return frames


def make_arcade_ghost(slot: str) -> List[Tuple[bytearray, int]]:
    frames = []
    for f in range(5):
        c = Canvas(0)
        pulse = (f % 2 == 0)
        body_col = 10 if slot in ("scared", "brake") else (8 if slot == "happy" else (9 if slot == "dance" else (6 if slot == "accel" else (5 if slot in ("surprised", "chime") else 2))))
        by = int(round(math.sin(f * 1.4) * 3))
        c.circle(60, 50 + by, 24, body_col)
        c.rect(36, 50 + by, 48, 26, body_col)
        for wx in (-16, 0, 16):
            c.circle(60 + wx + (2 if pulse else -2), 78 + by, 6, 0)
        px_off = -3 if slot == "corner" else (3 if slot == "accel" else (2 if f == 2 else 0))
        for idx, sx in enumerate((-10, 10)):
            if slot == "happy":
                c.line(60 + sx - 5, 50 + by, 60 + sx, 44 + by, 3, 1)
                c.line(60 + sx, 44 + by, 60 + sx + 5, 50 + by, 3, 1)
            elif slot == "sleepy":
                c.line(60 + sx - 5, 49 + by, 60 + sx + 5, 49 + by, 3, 1)
            else:
                c.circle(60 + sx, 48 + by, 7, 1)
                c.circle(60 + sx + px_off, 48 + by, 3, 4 if slot in ("scared", "brake") else 13)
                if slot == "brake":
                    c.line(60 + sx - 5, 40 + by + (2 if idx == 0 else -2), 60 + sx + 5, 40 + by + (-2 if idx == 0 else 2), 3, 0)
        if slot == "dance":
            draw_eq5(c, 60, 65 + by, f, 1)
        elif slot in ("scared", "surprised"):
            c.line(48, 64 + by, 72, 64 + by, 3, 15 if slot == "scared" else 4)
        elif slot == "chime" and pulse:
            c.text("!", 92, 38, 2, 5)
        elif slot == "sleepy":
            c.text("z", 88, 36 - f * 2, 1, 15 if pulse else 1)
        frames.append((c.px, 220 if slot == "sleepy" else 130))
    return frames


def make_sakura_kawaii(slot: str) -> List[Tuple[bytearray, int]]:
    frames = []
    for f in range(5):
        c = Canvas(0)
        pulse = (f % 2 == 0)
        col = 4 if slot in ("brake", "scared") else (5 if slot in ("surprised", "chime") else (6 if slot == "accel" else 8))
        by = int(round(math.sin(f * 1.3) * 3)) if slot == "dance" else 0
        ex_off = -4 if slot == "corner" else 0
        if slot == "happy" or slot == "dance":
            for sx in (-17, 17):
                c.line(60 + sx - 8, 54 + by, 60 + sx, 46 + by, 4, col)
                c.line(60 + sx, 46 + by, 60 + sx + 8, 54 + by, 4, col)
        elif slot == "sleepy":
            for sx in (-17, 17):
                c.line(60 + sx - 7, 52 + by, 60 + sx + 7, 52 + by, 3, 8)
            c.text("z", 86, 36 - f * 2, 1, 15 if pulse else 8)
        elif slot == "brake":
            c.line(35, 46, 49, 52, 4, col)
            c.line(35, 58, 49, 52, 4, col)
            c.line(85, 46, 71, 52, 4, col)
            c.line(85, 58, 71, 52, 4, col)
        else:
            for sx in (-17, 17):
                c.circle(60 + sx + ex_off, 52 + by, 10, 1)
                c.circle(60 + sx + ex_off, 53 + by, 7, col if slot in ("brake", "scared", "accel") else 9)
                c.star4(60 + sx + ex_off + 2, 52 + by, 4 if pulse else 3, 5)
        for sx in (-25, 25):
            c.line(60 + sx - 4, 67 + by, 60 + sx + 4, 63 + by, 2, 8)
        if slot == "dance":
            draw_eq5(c, 60, 75 + by, f, 8)
        elif slot == "chime":
            c.circle(60, 74 + by, 4, 5)
            if pulse:
                c.text("!", 92, 42, 2, 5)
        else:
            c.circle(60, 74 + by, 5 if slot in ("surprised", "scared") else 4, col)
        px = 26 + (f * 16) % 68
        py = 26 + (f * 7) % 20
        c.circle(px, py, 2, 8)
        frames.append((c.px, 140))
    return frames


def make_synth_shades(slot: str) -> List[Tuple[bytearray, int]]:
    frames = []
    for f in range(5):
        c = Canvas(0)
        pulse = (f % 2 == 0)
        col = 4 if slot in ("brake", "scared") else (5 if slot in ("surprised", "chime") else (6 if slot == "accel" else (8 if slot == "happy" else 9)))
        ox = -4 if slot == "corner" else 0
        c.round_rect(22 + ox, 40, 34, 22, 5, 1)
        c.round_rect(64 + ox, 40, 34, 22, 5, 1)
        c.rect(54 + ox, 45, 12, 4, 1)
        c.round_rect(24 + ox, 42, 30, 18, 4, col)
        c.round_rect(66 + ox, 42, 30, 18, 4, col)
        rx = 26 + ox + (f * 6) % 22
        c.line(rx, 58, rx + 8, 44, 3, 2 if slot != "scared" else 5)
        c.line(rx + 42, 58, rx + 50, 44, 3, 2 if slot != "scared" else 5)
        if slot == "dance":
            draw_eq5(c, 60, 76, f, 5)
        elif slot == "scared":
            c.circle(60, 76, 6 if pulse else 4, 4)
        elif slot == "surprised":
            c.circle(60, 76, 5 if pulse else 3, 5)
        elif slot == "chime" and pulse:
            c.text("!", 94, 38, 2, 5)
        elif slot == "sleepy":
            c.rect(52, 74, 16, 3, 13)
            c.text("z", 88, 36 - f * 2, 1, 9 if pulse else 13)
        else:
            for i in range(-2, 3):
                c.rect(60 + i * 7 - 2, 74, 4, 4, 5 if slot != "brake" else 4)
        frames.append((c.px, 120 if slot == "dance" else 170))
    return frames


def make_turbo_tach(slot: str) -> List[Tuple[bytearray, int]]:
    frames = []
    for f in range(5):
        c = Canvas(0)
        pulse = (f % 2 == 0)
        col = 4 if slot in ("brake", "scared") else (11 if slot in ("accel", "dance") else (5 if slot in ("surprised", "chime") else (6 if slot == "happy" else 2)))
        ox = -4 if slot == "corner" else 0
        for sx in (-16, 16):
            for seg in range(3):
                active = (seg == 2 and slot == "sleepy") or (slot != "sleepy" and ((f + seg) % 3 != 0 if slot in ("dance", "scared") else (not (slot == "idle" and f == 4))))
                c.rect(60 + sx - 7 + ox, 42 + seg * 7, 14, 4, col if active else 5)
        lit = 1 if slot == "sleepy" else ((5 if pulse else 4) if slot == "accel" else (5 if slot in ("scared", "brake") else (2 + f % 4)))
        for i in range(5):
            bc = (4 if i >= 3 else (5 if i == 2 else 6)) if i < lit else 13
            c.round_rect(34 + i * 11, 74, 8, 8, 2, bc)
        if slot == "brake":
            c.text("!", 92, 42, 2, 4 if pulse else 5)
        elif slot == "chime" and pulse:
            c.text("!", 92, 42, 2, 5)
        elif slot == "surprised":
            c.circle(60, 32, 3 if pulse else 2, 5)
        elif slot == "sleepy":
            c.text("z", 88, 36 - f * 2, 1, 2 if pulse else 13)
        frames.append((c.px, 220 if slot == "sleepy" else (100 if slot in ("accel", "dance", "scared") else 160)))
    return frames


PACK_SPECS = [
    ("neon-pulse", "Neon Pulse", "Cyber-cyan glowing eyes with pulsing synthwave aura", make_neon_pulse),
    ("cozmo-bot", "Cozmo Bot", "OLED rounded-square cyan robot eyes with scanlines", make_cozmo_bot),
    ("pwn-cyber", "Pwn Terminal", "Phosphor-green ASCII kaomoji terminal faces", make_pwn_cyber),
    ("neko-pixel", "Neko Pixel", "8-bit pixel cat with pointed ears and :3 mouth", make_neko_pixel),
    ("mecha-visor", "Mecha Visor", "JDM tactical angular visor slits and chin vents", make_mecha_visor),
    ("retro-crt", "Retro Amber CRT", "Classic warm amber car-dash CRT pixel face", make_retro_crt),
    ("arcade-ghost", "Arcade Ghost", "Retro pixel phantom with shifting eyes and bounce", make_arcade_ghost),
    ("sakura-kawaii", "Sakura Kawaii", "Pastel pink anime starry eyes and drifting petals", make_sakura_kawaii),
    ("synth-shades", "Synth Shades", "80s retrowave visor sunglasses with equalizer", make_synth_shades),
    ("turbo-tach", "Turbo Tach", "LED-segment eyes with 5-bar boost shift lights", make_turbo_tach),
]

ILLUSTRATED_PACKS = [
    ("chibi-dottie", "Chibi Dottie", "Pastel pink-to-cyan chibi anime companion with flower clips"),
    ("cyber-mika", "Cyber Mika", "Cyberpunk twin-tails anime chibi with glowing cyan trim"),
    ("kitsune-yuzu", "Kitsune Yuzu", "Golden-eared anime fox-girl with crimson scarf and emerald eyes"),
    ("neko-sora", "Neko Sora", "Silver-haired anime cat companion with icy-blue eyes"),
]


def main() -> None:
    base_dir = os.path.dirname(os.path.abspath(__file__))
    index_packs = []
    total_files = 0
    total_bytes = 0

    for pack_id, name, desc, builder in PACK_SPECS:
        pack_dir = os.path.join(base_dir, pack_id)
        os.makedirs(pack_dir, exist_ok=True)
        seen_raws = set()
        h = hashlib.sha256()
        for slot in SLOTS:
            frames = builder(slot)
            if len(frames) > 1:
                assert any(frames[i][0] != frames[i + 1][0] for i in range(len(frames) - 1)), (
                    f"{pack_id}/{slot}.gif has static frames"
                )
            raw = encode_gif89a(frames)
            verify_gif(raw, frames, f"{pack_id}/{slot}.gif")
            assert raw not in seen_raws, f"{pack_id}/{slot}.gif duplicates another slot in {pack_id}"
            seen_raws.add(raw)
            h.update(slot.encode("ascii") + b"\x00")
            h.update(raw)
            out_path = os.path.join(pack_dir, f"{slot}.gif")
            with open(out_path, "wb") as f:
                f.write(raw)
            total_files += 1
            total_bytes += len(raw)

        rev = h.hexdigest()[:8]
        assert len(rev) == 8
        index_packs.append({
            "id": pack_id,
            "name": name,
            "desc": desc,
            "rev": rev,
            "slots": list(SLOTS),
        })

    for pack_id, name, desc in ILLUSTRATED_PACKS:
        pack_dir = os.path.join(base_dir, pack_id)
        seen_raws = set()
        h = hashlib.sha256()
        for slot in ANIME_SLOTS:
            gif_path = os.path.join(pack_dir, f"{slot}.gif")
            assert os.path.isfile(gif_path), f"Missing illustrated GIF: {gif_path}"
            with open(gif_path, "rb") as f:
                raw = f.read()
            assert raw[:6] == b"GIF89a", f"{pack_id}/{slot}.gif invalid GIF89a header"
            assert 100 < len(raw) <= 153600, f"{pack_id}/{slot}.gif out-of-range size: {len(raw)}"
            assert raw not in seen_raws, f"{pack_id}/{slot}.gif duplicates another slot in {pack_id}"
            seen_raws.add(raw)
            h.update(slot.encode("ascii") + b"\x00")
            h.update(raw)
            total_files += 1
            total_bytes += len(raw)

        rev = h.hexdigest()[:8]
        assert len(rev) == 8
        index_packs.append({
            "id": pack_id,
            "name": name,
            "desc": desc,
            "rev": rev,
            "slots": list(ANIME_SLOTS),
        })

    index_path = os.path.join(base_dir, "index.json")
    with open(index_path, "w", encoding="utf-8") as f:
        json.dump({"packs": index_packs}, f, indent=2)
        f.write("\n")

    index_size = os.path.getsize(index_path)
    print(f"[OK] Generated/verified {len(index_packs)} packs ({total_files} GIFs, {total_bytes/1024:.1f} KB total)")
    print(f"[OK] index.json size = {index_size} bytes")
    assert len(index_packs) == 14
    assert total_files == 148
    assert index_size < 8192


if __name__ == "__main__":
    main()
