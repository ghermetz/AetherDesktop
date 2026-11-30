²#!/usr/bin/env python3
"""Generate 5 distinct Xcursor themes for Aether Desktop and a visual comparison preview."""

import math
import os
import struct
from pathlib import Path
from PIL import Image, ImageDraw, ImageFilter

SIZES = [24, 32, 48]
BASE_DIR = Path(__file__).resolve().parent

THEMES = {
    "Aether-Glass": {
        "comment": "Verre dépoli translucide avec reflet glacé",
        "fill": (215, 240, 255, 190),
        "edge": (255, 255, 255, 245),
        "accent": (56, 189, 248, 240),
        "sheen": (255, 255, 255, 105),
        "shadow_color": (8, 16, 32),
        "shadow_alpha": 0.45,
        "faceted": False,
    },
    "Aether-Aurora": {
        "comment": "Noyau verre sombre avec bordure néon cyan-violet",
        "fill": (20, 28, 48, 215),
        "edge": (56, 220, 255, 255),
        "accent": (168, 85, 247, 255),
        "sheen": (125, 211, 252, 85),
        "shadow_color": (56, 189, 248),
        "shadow_alpha": 0.50,
        "faceted": False,
    },
    "Aether-Minimal": {
        "comment": "Épuré haute lisibilité (blanc pur + contour contrasté)",
        "fill": (250, 252, 255, 250),
        "edge": (24, 30, 42, 245),
        "accent": (37, 99, 235, 245),
        "sheen": (255, 255, 255, 140),
        "shadow_color": (0, 0, 0),
        "shadow_alpha": 0.35,
        "faceted": False,
    },
    "Aether-Crystal": {
        "comment": "Cristal taillé à facettes géométriques",
        "fill": (186, 230, 253, 205),
        "edge": (240, 249, 255, 255),
        "accent": (14, 165, 233, 255),
        "sheen": (255, 255, 255, 140),
        "shadow_color": (12, 36, 72),
        "shadow_alpha": 0.48,
        "faceted": True,
    },
    "Aether-DarkGlass": {
        "comment": "Verre fumé obsidienne avec liseré argent",
        "fill": (30, 36, 48, 205),
        "edge": (226, 232, 240, 235),
        "accent": (96, 165, 250, 245),
        "sheen": (255, 255, 255, 65),
        "shadow_color": (0, 0, 0),
        "shadow_alpha": 0.55,
        "faceted": False,
    },
}


def write_xcursor(filepath: Path, frames: list[tuple[int, int, int, int, Image.Image]]) -> None:
    n_toc = len(frames)
    offset = 16 + n_toc * 12
    chunks, toc_entries = [], []
    for nominal, xhot, yhot, delay, img in frames:
        w, h = img.size
        rgba = img.convert("RGBA").tobytes()
        bgra = bytearray(len(rgba))
        for i in range(0, len(rgba), 4):
            r, g, b, a = rgba[i], rgba[i + 1], rgba[i + 2], rgba[i + 3]
            if a == 0:
                bgra[i:i + 4] = b"\x00\x00\x00\x00"
            elif a == 255:
                bgra[i], bgra[i + 1], bgra[i + 2], bgra[i + 3] = b, g, r, 255
            else:
                bgra[i] = (b * a + 127) // 255
                bgra[i + 1] = (g * a + 127) // 255
                bgra[i + 2] = (r * a + 127) // 255
                bgra[i + 3] = a
        chunk_header = struct.pack("<IIIIIIIII", 36, 0xFFFD0002, nominal, 1, w, h, xhot, yhot, delay)
        chunk = chunk_header + bytes(bgra)
        toc_entries.append(struct.pack("<III", 0xFFFD0002, nominal, offset))
        chunks.append(chunk)
        offset += len(chunk)

    with open(filepath, "wb") as f:
        f.write(struct.pack("<IIII", 0x72756358, 16, 0x00010000, n_toc))
        for t in toc_entries:
            f.write(t)
        for c in chunks:
            f.write(c)


def finish_glass(canvas_4x: Image.Image, target_size: int, style: dict) -> Image.Image:
    sr, sg, sb = style["shadow_color"]
    shadow_alpha = canvas_4x.getchannel("A").filter(ImageFilter.GaussianBlur(radius=target_size * 0.16))
    shadow = Image.new("RGBA", canvas_4x.size, (sr, sg, sb, 0))
    shadow.putalpha(shadow_alpha.point(lambda p: int(p * style["shadow_alpha"])))
    shifted = Image.new("RGBA", canvas_4x.size, (0, 0, 0, 0))
    shift = max(2, int(target_size * 0.12))
    shifted.paste(shadow, (shift, shift * 2))
    combined = Image.alpha_composite(shifted, canvas_4x)
    return combined.resize((target_size, target_size), Image.Resampling.LANCZOS)


def draw_arrow_poly(draw: ImageDraw.ImageDraw, s: float, style: dict, canvas: Image.Image = None) -> None:
    # Modern tail-less rounded triangle silhouette (Bibata / macOS style)
    pts = [
        (s * 0.16, s * 0.07),
        (s * 0.16, s * 0.89),
        (s * 0.40, s * 0.65),
        (s * 0.79, s * 0.65),
    ]
    edge_w = max(3, int(s * 0.055))

    if canvas is not None:
        # Build exact polygon mask for full Liquid Glass gradient & specular reflection
        si = int(round(s))
        mask = Image.new("L", (si, si), 0)
        ImageDraw.Draw(mask).polygon(pts, fill=255)

        r0, g0, b0, a0 = style["fill"]
        glass_layer = Image.new("RGBA", (si, si), (0, 0, 0, 0))
        gd = ImageDraw.Draw(glass_layer)
        # Smooth diagonal glass gradient across the whole body
        for y in range(int(s * 0.06), int(s * 0.90)):
            t = (y - s * 0.06) / max(1.0, s * 0.84)
            rr = min(255, int(r0 * (1.15 - 0.30 * t) + 35 * (1.0 - t)))
            gg = min(255, int(g0 * (1.10 - 0.20 * t) + 30 * (1.0 - t)))
            bb = min(255, int(b0 * (1.05 - 0.10 * t) + 25 * (1.0 - t)))
            aa = max(90, min(255, int(a0 * (1.08 - 0.25 * t))))
            gd.line([(0, y), (si, y)], fill=(rr, gg, bb, aa))

        # Full glossy glass reflection sweep (curved diagonal sheen across upper-left)
        refl = Image.new("RGBA", (si, si), (0, 0, 0, 0))
        rd = ImageDraw.Draw(refl)
        rd.polygon([(s * 0.12, s * 0.02), (s * 0.12, s * 0.64), (s * 0.68, s * 0.44), (s * 0.44, s * 0.14)], fill=(255, 255, 255, 130))
        rd.polygon([(s * 0.17, s * 0.11), (s * 0.17, s * 0.44), (s * 0.48, s * 0.36)], fill=(255, 255, 255, 165))
        # Secondary bottom-right caustic bounce light
        rd.polygon([(s * 0.28, s * 0.72), (s * 0.40, s * 0.62), (s * 0.76, s * 0.62), (s * 0.64, s * 0.68)], fill=(style["accent"][0], style["accent"][1], style["accent"][2], 95))
        refl = refl.filter(ImageFilter.GaussianBlur(radius=max(1.5, s * 0.03)))

        composed_fill = Image.alpha_composite(glass_layer, refl)
        canvas.paste(composed_fill, (0, 0), mask)
    else:
        draw.polygon(pts, fill=style["fill"])
        draw.polygon([(s * 0.20, s * 0.16), (s * 0.20, s * 0.60), (s * 0.52, s * 0.56)], fill=style["sheen"])

    if style.get("faceted"):
        draw.polygon([(s * 0.19, s * 0.15), (s * 0.19, s * 0.78), (s * 0.39, s * 0.58)], fill=style["sheen"])
        draw.polygon([(s * 0.19, s * 0.15), (s * 0.39, s * 0.58), (s * 0.70, s * 0.61)], fill=(14, 116, 144, 75))

    # Crisp rounded glass edge bevel
    draw.line(pts + [pts[0]], fill=style["edge"], width=edge_w, joint="curve")
    for px, py in pts:
        r = edge_w * 0.48
        draw.ellipse([px - r, py - r, px + r, py + r], fill=style["edge"])


def render_left_ptr(size: int, style: dict) -> tuple[int, int, Image.Image]:
    s = size * 4
    img = Image.new("RGBA", (s, s), (0, 0, 0, 0))
    draw_arrow_poly(ImageDraw.Draw(img), s, style, canvas=img)
    return int(size * 0.14), int(size * 0.08), finish_glass(img, size, style)


def render_hand(size: int, style: dict, grabbing: int = 0) -> tuple[int, int, Image.Image]:
    s = size * 4
    img = Image.new("RGBA", (s, s), (0, 0, 0, 0))
    d = ImageDraw.Draw(img)
    fill, edge = style["fill"], style["edge"]
    w = max(2, int(s * 0.045))
    if grabbing == 0:
        # Tilted pointing hand (matching user's reference) drawn upright then rotated +42 deg
        tmp = Image.new("RGBA", (s, s), (0, 0, 0, 0))
        td = ImageDraw.Draw(tmp)
        # Palm + 3 curled fingers + index finger + thumb
        td.rounded_rectangle([s * 0.41, s * 0.18, s * 0.55, s * 0.58], radius=s * 0.07, fill=fill, outline=edge, width=w)
        td.rounded_rectangle([s * 0.53, s * 0.34, s * 0.65, s * 0.58], radius=s * 0.06, fill=fill, outline=edge, width=w)
        td.rounded_rectangle([s * 0.63, s * 0.38, s * 0.75, s * 0.60], radius=s * 0.06, fill=fill, outline=edge, width=w)
        td.rounded_rectangle([s * 0.73, s * 0.43, s * 0.84, s * 0.64], radius=s * 0.055, fill=fill, outline=edge, width=w)
        # Thumb
        td.rounded_rectangle([s * 0.24, s * 0.48, s * 0.46, s * 0.62], radius=s * 0.065, fill=fill, outline=edge, width=w)
        # Palm body covering inner seams
        td.rounded_rectangle([s * 0.36, s * 0.47, s * 0.84, s * 0.84], radius=s * 0.16, fill=fill, outline=edge, width=w)
        # 4 crisp click rays around index tip (cx=0.48, cy=0.22)
        cx, cy = s * 0.48, s * 0.22
        for ang_deg in (-165, -125, -85, -45):
            ang = math.radians(ang_deg)
            x1 = cx + math.cos(ang) * (s * 0.12)
            y1 = cy + math.sin(ang) * (s * 0.12)
            x2 = cx + math.cos(ang) * (s * 0.19)
            y2 = cy + math.sin(ang) * (s * 0.19)
            td.line([(x1, y1), (x2, y2)], fill=style["accent"], width=max(2, int(s * 0.038)))
        img = tmp.rotate(38, resample=Image.Resampling.BICUBIC)
        return int(size * 0.26), int(size * 0.24), finish_glass(img, size, style)
    elif grabbing == 1:
        for idx, x0 in enumerate([0.24, 0.38, 0.52, 0.66]):
            top = 0.18 if idx in (1, 2) else 0.24
            d.rounded_rectangle([s * x0, s * top, s * (x0 + 0.12), s * 0.56], radius=s * 0.06, fill=fill, outline=edge, width=w)
        d.rounded_rectangle([s * 0.22, s * 0.42, s * 0.78, s * 0.84], radius=s * 0.16, fill=fill, outline=edge, width=w)
        return size // 2, size // 2, finish_glass(img, size, style)
    else:
        d.rounded_rectangle([s * 0.24, s * 0.34, s * 0.76, s * 0.80], radius=s * 0.18, fill=fill, outline=edge, width=w)
        return size // 2, size // 2, finish_glass(img, size, style)


def render_text(size: int, style: dict) -> tuple[int, int, Image.Image]:
    s = size * 4
    img = Image.new("RGBA", (s, s), (0, 0, 0, 0))
    d = ImageDraw.Draw(img)
    fill, edge = style["fill"], style["edge"]
    w = max(2, int(s * 0.03))
    d.rounded_rectangle([s * 0.44, s * 0.14, s * 0.56, s * 0.86], radius=s * 0.04, fill=fill, outline=edge, width=w)
    d.rounded_rectangle([s * 0.32, s * 0.12, s * 0.68, s * 0.22], radius=s * 0.04, fill=fill, outline=edge, width=w)
    d.rounded_rectangle([s * 0.32, s * 0.78, s * 0.68, s * 0.88], radius=s * 0.04, fill=fill, outline=edge, width=w)
    return size // 2, size // 2, finish_glass(img, size, style)


def render_crosshair(size: int, style: dict) -> tuple[int, int, Image.Image]:
    s = size * 4
    img = Image.new("RGBA", (s, s), (0, 0, 0, 0))
    d = ImageDraw.Draw(img)
    fill, edge = style["fill"], style["edge"]
    w = max(2, int(s * 0.025))
    d.rounded_rectangle([s * 0.45, s * 0.12, s * 0.55, s * 0.88], radius=s * 0.03, fill=fill, outline=edge, width=w)
    d.rounded_rectangle([s * 0.12, s * 0.45, s * 0.88, s * 0.55], radius=s * 0.03, fill=fill, outline=edge, width=w)
    d.ellipse([s * 0.43, s * 0.43, s * 0.57, s * 0.57], fill=style["accent"], outline=edge, width=w)
    return size // 2, size // 2, finish_glass(img, size, style)


def render_double_arrow(size: int, style: dict, angle_deg: float) -> tuple[int, int, Image.Image]:
    s = size * 4
    img = Image.new("RGBA", (s, s), (0, 0, 0, 0))
    d = ImageDraw.Draw(img)
    w = max(2, int(s * 0.035))
    d.polygon([
        (s * 0.10, s * 0.50), (s * 0.30, s * 0.32), (s * 0.30, s * 0.43),
        (s * 0.70, s * 0.43), (s * 0.70, s * 0.32), (s * 0.90, s * 0.50),
        (s * 0.70, s * 0.68), (s * 0.70, s * 0.57), (s * 0.30, s * 0.57),
        (s * 0.30, s * 0.68),
    ], fill=style["fill"], outline=style["edge"], width=w)
    if angle_deg != 0:
        img = img.rotate(angle_deg, resample=Image.Resampling.BICUBIC)
    return size // 2, size // 2, finish_glass(img, size, style)


def render_move(size: int, style: dict) -> tuple[int, int, Image.Image]:
    s = size * 4
    img = Image.new("RGBA", (s, s), (0, 0, 0, 0))
    d = ImageDraw.Draw(img)
    fill, edge = style["fill"], style["edge"]
    w = max(2, int(s * 0.03))
    d.polygon([
        (s * 0.10, s * 0.50), (s * 0.26, s * 0.36), (s * 0.26, s * 0.45),
        (s * 0.74, s * 0.45), (s * 0.74, s * 0.36), (s * 0.90, s * 0.50),
        (s * 0.74, s * 0.64), (s * 0.74, s * 0.55), (s * 0.26, s * 0.55),
        (s * 0.26, s * 0.64),
    ], fill=fill, outline=edge, width=w)
    d.polygon([
        (s * 0.50, s * 0.10), (s * 0.64, s * 0.26), (s * 0.55, s * 0.26),
        (s * 0.55, s * 0.74), (s * 0.64, s * 0.74), (s * 0.50, s * 0.90),
        (s * 0.36, s * 0.74), (s * 0.45, s * 0.74), (s * 0.45, s * 0.26),
        (s * 0.36, s * 0.26),
    ], fill=fill, outline=edge, width=w)
    return size // 2, size // 2, finish_glass(img, size, style)


def render_not_allowed(size: int, style: dict) -> tuple[int, int, Image.Image]:
    s = size * 4
    img = Image.new("RGBA", (s, s), (0, 0, 0, 0))
    d = ImageDraw.Draw(img)
    d.ellipse([s * 0.16, s * 0.16, s * 0.84, s * 0.84], fill=(255, 180, 180, 175), outline=(248, 113, 113, 245), width=max(3, int(s * 0.08)))
    d.line([s * 0.28, s * 0.28, s * 0.72, s * 0.72], fill=(255, 255, 255, 240), width=max(3, int(s * 0.08)))
    return size // 2, size // 2, finish_glass(img, size, style)


def render_spinner_frame(size: int, style: dict, frame_idx: int, with_arrow: bool) -> tuple[int, int, Image.Image]:
    s = size * 4
    img = Image.new("RGBA", (s, s), (0, 0, 0, 0))
    d = ImageDraw.Draw(img)
    if with_arrow:
        draw_arrow_poly(d, s * 0.76, style)
        cx, cy, r = s * 0.66, s * 0.66, s * 0.20
        xhot, yhot = int(size * 0.10), int(size * 0.06)
    else:
        cx, cy, r = s * 0.50, s * 0.50, s * 0.32
        xhot, yhot = size // 2, size // 2

    d.ellipse([cx - r, cy - r, cx + r, cy + r], fill=style["fill"], outline=style["edge"], width=max(2, int(s * 0.04)))
    start_deg = frame_idx * 30
    d.arc([cx - r, cy - r, cx + r, cy + r], start=start_deg, end=start_deg + 135, fill=style["accent"], width=max(3, int(s * 0.07)))
    return xhot, yhot, finish_glass(img, size, style)


def render_help(size: int, style: dict) -> tuple[int, int, Image.Image]:
    s = size * 4
    img = Image.new("RGBA", (s, s), (0, 0, 0, 0))
    d = ImageDraw.Draw(img)
    draw_arrow_poly(d, s * 0.78, style)
    d.ellipse([s * 0.48, s * 0.48, s * 0.86, s * 0.86], fill=style["accent"], outline=style["edge"], width=max(2, int(s * 0.035)))
    return int(size * 0.11), int(size * 0.06), finish_glass(img, size, style)


def build_theme(theme_name: str, style: dict) -> None:
    out_dir = BASE_DIR / theme_name
    cursors_dir = out_dir / "cursors"
    cursors_dir.mkdir(parents=True, exist_ok=True)

    static_specs = {
        "left_ptr": lambda sz: render_left_ptr(sz, style),
        "hand2": lambda sz: render_hand(sz, style, 0),
        "grab": lambda sz: render_hand(sz, style, 1),
        "grabbing": lambda sz: render_hand(sz, style, 2),
        "xterm": lambda sz: render_text(sz, style),
        "crosshair": lambda sz: render_crosshair(sz, style),
        "fleur": lambda sz: render_move(sz, style),
        "sb_h_double_arrow": lambda sz: render_double_arrow(sz, style, 0),
        "sb_v_double_arrow": lambda sz: render_double_arrow(sz, style, 90),
        "fd_double_arrow": lambda sz: render_double_arrow(sz, style, 45),
        "bd_double_arrow": lambda sz: render_double_arrow(sz, style, -45),
        "not-allowed": lambda sz: render_not_allowed(sz, style),
        "help": lambda sz: render_help(sz, style),
    }

    for name, fn in static_specs.items():
        frames = [(sz, *fn(sz)[:2], 50, fn(sz)[2]) for sz in SIZES]
        write_xcursor(cursors_dir / name, frames)

    for name, with_arrow in [("watch", False), ("left_ptr_watch", True)]:
        frames = []
        for sz in SIZES:
            for f_idx in range(12):
                xh, yh, im = render_spinner_frame(sz, style, f_idx, with_arrow)
                frames.append((sz, xh, yh, 65, im))
        write_xcursor(cursors_dir / name, frames)

    aliases = {
        "left_ptr": ["default", "arrow", "top_left_arrow"],
        "hand2": ["pointer", "hand", "hand1", "pointing_hand"],
        "xterm": ["text", "ibeam"],
        "watch": ["wait"],
        "left_ptr_watch": ["progress", "half-busy"],
        "crosshair": ["cross", "plus", "tcross"],
        "fleur": ["move", "all-scroll", "size_all"],
        "sb_h_double_arrow": ["ew-resize", "h_double_arrow", "size_hor", "col-resize", "e-resize", "w-resize", "left_side", "right_side"],
        "sb_v_double_arrow": ["ns-resize", "v_double_arrow", "size_ver", "row-resize", "n-resize", "s-resize", "top_side", "bottom_side"],
        "fd_double_arrow": ["nesw-resize", "size_bdiag", "ne-resize", "sw-resize", "top_right_corner", "bottom_left_corner"],
        "bd_double_arrow": ["nwse-resize", "size_fdiag", "nw-resize", "se-resize", "top_left_corner", "bottom_right_corner"],
        "not-allowed": ["crossed_circle", "no-drop", "forbidden"],
        "grab": ["openhand"],
        "grabbing": ["closedhand", "dnd-move", "dnd-none"],
        "help": ["question_arrow", "whats_this"],
    }
    for target, names in aliases.items():
        for alias in names:
            link_path = cursors_dir / alias
            if link_path.exists() or link_path.is_symlink():
                link_path.unlink()
            os.symlink(target, link_path)

    (out_dir / "index.theme").write_text(
        f"[Icon Theme]\nName={theme_name}\nComment={style['comment']}\nInherits=breeze_cursors\n",
        encoding="utf-8",
    )


def render_preview_sheet(out_png: Path) -> None:
    row_h = 84
    w = 780
    h = 40 + len(THEMES) * row_h
    sheet = Image.new("RGBA", (w, h), (18, 24, 38, 255))
    d = ImageDraw.Draw(sheet)

    for idx, (tname, style) in enumerate(THEMES.items()):
        y0 = 24 + idx * row_h
        d.rounded_rectangle([16, y0, w - 16, y0 + row_h - 10], radius=12, fill=(28, 36, 54, 255), outline=(60, 75, 105, 255))
        d.text((32, y0 + 14), tname, fill=(240, 245, 255, 255))
        d.text((32, y0 + 36), style["comment"], fill=(160, 175, 200, 255))

        samples = [
            render_left_ptr(48, style)[2],
            render_hand(48, style, 0)[2],
            render_text(48, style)[2],
            render_spinner_frame(48, style, 2, False)[2],
            render_move(48, style)[2],
            render_not_allowed(48, style)[2],
        ]
        for j, im in enumerate(samples):
            sheet.alpha_composite(im, (390 + j * 60, y0 + 13))

    sheet.save(out_png)


def main() -> None:
    for name, style in THEMES.items():
        build_theme(name, style)
        print(f"Built {name}")
    preview_path = BASE_DIR / "cursor_designs_preview.png"
    render_preview_sheet(preview_path)
    print(f"Saved preview sheet: {preview_path}")


if __name__ == "__main__":
    main()
