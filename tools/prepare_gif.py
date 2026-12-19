"""HoloCube GIF Optimizer — Resize to 240x240, limit FPS/colors, and optional pure black (#000000) background.

Usage:
  python prepare_gif.py input.gif output.gif
  python prepare_gif.py input.gif output.gif --fps 12 --colors 64 --black-bg --threshold 40

Requires Pillow (already installed in D:/Workspace/Projects/holocube_cad/venv).
"""

import argparse
from pathlib import Path
import numpy as np
from PIL import Image, ImageSequence


def remove_bg_to_black(rgba: Image.Image, threshold: int = 38) -> Image.Image:
    """Turn background matching the 4 image corners into pure #000000 black for Pepper's Ghost prism."""
    arr = np.array(rgba.convert("RGBA"), dtype=np.int16)
    h, w, _ = arr.shape
    # Sample average RGB of the 4 corners
    corners = np.array([
        arr[0, 0, :3],
        arr[0, w - 1, :3],
        arr[h - 1, 0, :3],
        arr[h - 1, w - 1, :3],
    ])
    bg_color = np.median(corners, axis=0)
    dist = np.sqrt(np.sum((arr[:, :, :3] - bg_color) ** 2, axis=2))
    mask = (dist < threshold) | (arr[:, :, 3] < 40)
    arr[mask, :3] = 0
    arr[:, :, 3] = 255
    return Image.fromarray(arr.astype(np.uint8), "RGBA").convert("RGB")


def optimize_gif(src: Path, dst: Path, size: int = 240, target_fps: float = 12.0,
                 colors: int = 64, black_bg: bool = False, threshold: int = 38) -> None:
    im = Image.open(src)
    min_frame_ms = int(1000.0 / target_fps)

    out_frames: list[Image.Image] = []
    out_durations: list[int] = []
    acc_ms = 0

    for frame in ImageSequence.Iterator(im):
        dur = int(frame.info.get("duration", 80))
        acc_ms += dur
        if out_frames and acc_ms < min_frame_ms:
            continue

        rgba = frame.convert("RGBA")
        # Fit inside size x size preserving aspect ratio, centered on pure black
        rgba.thumbnail((size, size), Image.Resampling.LANCZOS)
        canvas = Image.new("RGBA", (size, size), (0, 0, 0, 255))
        ox = (size - rgba.width) // 2
        oy = (size - rgba.height) // 2
        canvas.paste(rgba, (ox, oy), rgba)

        if black_bg:
            rgb = remove_bg_to_black(canvas, threshold=threshold)
        else:
            rgb = canvas.convert("RGB")

        # Quantize palette to shrink file size dramatically for ESP32 LittleFS
        pal = rgb.quantize(colors=colors, method=Image.Quantize.MEDIANCUT, dither=Image.Dither.NONE)
        out_frames.append(pal)
        out_durations.append(max(min_frame_ms, acc_ms))
        acc_ms = 0

    if not out_frames:
        raise RuntimeError("No frames extracted from GIF!")

    out_frames[0].save(
        dst,
        save_all=True,
        append_images=out_frames[1:],
        duration=out_durations,
        loop=0,
        optimize=True,
    )

    src_kb = src.stat().st_size / 1024.0
    dst_kb = dst.stat().st_size / 1024.0
    print(f"Done! {len(out_frames)} frames @ ~{target_fps:.0f} FPS, {size}x{size}, {colors} colors")
    print(f"Size: {src_kb:.1f} KB -> {dst_kb:.1f} KB ({dst_kb / max(1e-6, src_kb) * 100:.1f}%)")
    print(f"Saved: {dst}")


def main() -> None:
    p = argparse.ArgumentParser(description="Optimize GIFs for HoloCube ESP32-S3 LittleFS")
    p.add_argument("input", type=Path, help="Input .gif path")
    p.add_argument("output", type=Path, help="Output .gif path")
    p.add_argument("--size", type=int, default=240, help="Square target resolution (default: 240)")
    p.add_argument("--fps", type=float, default=12.0, help="Max FPS (default: 12)")
    p.add_argument("--colors", type=int, default=64, help="Palette size 16..256 (default: 64)")
    p.add_argument("--black-bg", action="store_true", help="Convert uniform corner background to pure #000000")
    p.add_argument("--threshold", type=int, default=38, help="Color distance threshold for --black-bg (default: 38)")
    args = p.parse_args()
    optimize_gif(args.input, args.output, args.size, args.fps, args.colors, args.black_bg, args.threshold)


if __name__ == "__main__":
    main()
