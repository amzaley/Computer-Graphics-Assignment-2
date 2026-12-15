"""Investigate checker registration for a scene with one visible tilted plane.

The reference mask is inferred from red-channel ratios against the centered
render. This is a diagnostic estimate, not ground-truth geometry.
"""
import argparse
from pathlib import Path

import numpy as np
from PIL import Image, ImageDraw


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("scene", type=Path)
    parser.add_argument("reference", type=Path)
    parser.add_argument("centered", type=Path)
    parser.add_argument("probe", type=Path)
    parser.add_argument("output", type=Path)
    args = parser.parse_args()
    records = [line.split() for line in args.scene.read_text().splitlines()
               if line.strip() and not line.lstrip().startswith("#")]
    def record(tag):
        return np.array(next(r[1:] for r in records if r[0] == tag), dtype=float)
    eye, up, forward = record("e"), record("u"), record("f")
    plane = next(np.array(r[1:], dtype=float) for r in records
                 if r[0] == "o" and float(r[4]) <= 0)
    def unit(v):
        return v / np.linalg.norm(v)
    f = unit(forward[:3])
    right = unit(np.cross(f, up[:3]))
    vertical = np.cross(right, f)
    ref = np.asarray(Image.open(args.reference).convert("RGB"), dtype=float)[:, :, 0]
    actual = np.asarray(Image.open(args.centered).convert("RGB"), dtype=float)[:, :, 0]
    h, w = ref.shape
    yy, xx = np.mgrid[:h, :w]
    def mask(ox, oy):
        # Unnormalized screen rays are sufficient for plane intersection.
        d = (f*eye[3] + ((xx+ox)/w-.5)[..., None]*forward[3]*right
             + (.5-(yy+oy)/h)[..., None]*up[3]*vertical)
        t = -(plane[:3]@eye[:3]+plane[3]) / (d@plane[:3])
        p = eye[:3]+t[..., None]*d
        def cell(a):
            return np.floor(np.where(a < 0, .5-a, a)/.5).astype(np.int64)
        return (cell(p[:, :, 0])+cell(p[:, :, 1])) % 2 == 0
    center_mask = mask(.5, .5)
    ratio = ref/np.maximum(actual, 1)
    inferred = np.where(ratio > 1.5, True, np.where(ratio < .75, False, center_mask))
    roi = ((yy < h//4) & (actual > 40) & (ref > 30) & (ref < 250)
           & (actual < 250) & (xx > 10) & (xx < w-10))
    if not roi.any():
        raise ValueError("No usable checker pixels in top quarter")
    lines = [f"Pixels in diagnostic region: {roi.sum()}"]
    for ox, oy in ((.5, .5), (0, 2), (0, 1), (0, 0), (0, 1.5), (.5, 2)):
        agreement = np.mean(mask(ox, oy)[roi] == inferred[roi])
        lines.append(f"offset ({ox}, {oy}) inferred mask agreement: {agreement:.6f}")
    args.output.mkdir(parents=True, exist_ok=True)
    (args.output / "mask-analysis.txt").write_text("\n".join(lines)+"\n", encoding="utf-8")
    images = [Image.open(p).convert("RGB") for p in (args.reference, args.centered, args.probe)]
    panel = Image.new("RGB", (w*3, h+26), "white")
    draw = ImageDraw.Draw(panel)
    for i, (im, label) in enumerate(zip(images, ("Reference", "Pixel centers", "Diagnostic offsets (0,2)"))):
        panel.paste(im, (i*w, 26))
        draw.text((i*w+8, 6), label, fill="black")
    panel.save(args.output / "registration.png")
    print("\n".join(lines))


if __name__ == "__main__":
    main()
