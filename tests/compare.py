"""Compare rendered PNG files with supplied reference images (Pillow, NumPy)."""
import argparse
import csv
from pathlib import Path
import numpy as np
from PIL import Image, ImageDraw

NAMES = ("1", "2", "21", "3", "4", "41", "5", "51", "6")

def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("renders", type=Path)
    parser.add_argument("diagnostics", type=Path)
    args = parser.parse_args()
    fixtures = Path(__file__).parent / "fixtures"
    args.diagnostics.mkdir(parents=True, exist_ok=True)
    rows = []
    overview = Image.new("RGB", (906, len(NAMES)*310), "white")
    labels = ImageDraw.Draw(overview)
    for index, name in enumerate(NAMES):
        reference = np.asarray(Image.open(fixtures / f"scene{name}.png").convert("RGB"), dtype=float)
        actual = np.asarray(Image.open(args.renders / f"scene{name}.png").convert("RGB"), dtype=float)
        if reference.shape != actual.shape:
            raise ValueError(f"Size mismatch for scene{name}")
        error = actual - reference
        mae = np.abs(error).mean()
        rmse = np.sqrt((error * error).mean())
        rows.append((name, f"{mae:.4f}", f"{rmse:.4f}"))
        difference = Image.fromarray(np.clip(np.abs(error) * 3, 0, 255).astype("uint8"))
        difference.save(args.diagnostics / f"scene{name}-difference.png")
        panels = [Image.fromarray(reference.astype("uint8")),
                  Image.fromarray(actual.astype("uint8")), difference]
        for column, panel in enumerate(panels):
            overview.paste(panel.resize((300, 300), Image.Resampling.NEAREST),
                           (column*302, index*310+10))
        labels.text((3,index*310), f"Scene {name}: reference / render / absolute difference x3", fill="black")
        print(f"scene{name}: MAE {mae:.4f}, RMSE {rmse:.4f}")
    overview.save(args.diagnostics / "comparison-overview.png")
    with (args.diagnostics / "metrics.csv").open("w", newline="") as stream:
        writer = csv.writer(stream)
        writer.writerow(("scene", "MAE_8bit", "RMSE_8bit"))
        writer.writerows(rows)

if __name__ == "__main__":
    main()
