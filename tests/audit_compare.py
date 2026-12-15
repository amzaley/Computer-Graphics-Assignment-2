"""Compare 8-bit RGB renders with references. Requires NumPy, SciPy and Pillow."""
import argparse
import csv
import shutil
from pathlib import Path

import numpy as np
from PIL import Image, ImageDraw
from scipy.ndimage import gaussian_filter

NAMES = ("1", "2", "21", "3", "4", "41", "5", "51", "6")


def ssim_rgb(a, b):
    """Mean channel SSIM, Gaussian 11x11 window, population covariance."""
    scores = []
    for channel in range(3):
        x, y = a[:, :, channel], b[:, :, channel]
        def smooth(z):
            return gaussian_filter(z, sigma=1.5, truncate=3.5, mode="reflect")
        mx, my = smooth(x), smooth(y)
        vx, vy = smooth(x*x)-mx*mx, smooth(y*y)-my*my
        covariance = smooth(x*y)-mx*my
        numerator = (2*mx*my + 2.55**2)*(2*covariance + 7.65**2)
        denominator = (mx*mx+my*my+2.55**2)*(vx+vy+7.65**2)
        scores.append(np.mean((numerator/denominator)[5:-5, 5:-5]))
    return float(np.mean(scores))


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("renders", type=Path)
    parser.add_argument("output", type=Path)
    parser.add_argument("--metrics-only", action="store_true")
    args = parser.parse_args()
    fixtures = Path(__file__).parent / "fixtures"
    args.output.mkdir(parents=True, exist_ok=True)
    rows = []
    for name in NAMES:
        reference_path = fixtures / f"scene{name}.png"
        render_path = args.renders / f"scene{name}.png"
        a = np.asarray(Image.open(reference_path).convert("RGB"), dtype=np.float64)
        b = np.asarray(Image.open(render_path).convert("RGB"), dtype=np.float64)
        if a.shape != b.shape or min(a.shape[:2]) < 11:
            raise ValueError(f"Invalid dimensions for scene {name}")
        error = np.abs(a-b)
        mae, rmse, ssim = float(error.mean()), float(np.sqrt((error**2).mean())), ssim_rgb(a, b)
        rows.append((name, f"{mae:.6f}", f"{rmse:.6f}", f"{ssim:.8f}"))
        print(f"scene{name}: MAE {mae:.6f}, RMSE {rmse:.6f}, SSIM {ssim:.8f}", flush=True)
        if args.metrics_only:
            continue
        folder = args.output / f"scene{name}"
        folder.mkdir(exist_ok=True)
        shutil.copyfile(reference_path, folder / "reference.png")
        shutil.copyfile(render_path, folder / "render.png")
        diff = Image.fromarray(error.astype(np.uint8))
        diff.save(folder / "absolute-difference.png")
        Image.fromarray(np.minimum(error*3, 255).astype(np.uint8)).save(folder / "difference-x3.png")
        images = [Image.fromarray(a.astype(np.uint8)), Image.fromarray(b.astype(np.uint8)), diff]
        width, height = images[0].size
        panel = Image.new("RGB", (width*3, height+26), "white")
        draw = ImageDraw.Draw(panel)
        for i, (image, label) in enumerate(zip(images, ("Reference", "Render", "Absolute difference"))):
            panel.paste(image, (i*width, 26))
            draw.text((i*width+8, 6), f"Scene {name}  |  {label}", fill="black")
        panel.save(folder / "side-by-side.png")
    with (args.output / "metrics.csv").open("w", newline="", encoding="utf-8") as stream:
        writer = csv.writer(stream)
        writer.writerow(("scene", "MAE_8bit", "RMSE_8bit", "SSIM_RGB"))
        writer.writerows(rows)


if __name__ == "__main__":
    main()
