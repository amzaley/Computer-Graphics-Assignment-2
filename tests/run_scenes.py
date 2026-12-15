"""Render the nine fixtures using a built raytrace executable."""
import argparse
import subprocess
from pathlib import Path

def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("executable", type=Path)
    parser.add_argument("output", type=Path)
    parser.add_argument("--checker-lighting", choices=("diffuse", "reference"), default="diffuse")
    args = parser.parse_args()
    args.output.mkdir(parents=True, exist_ok=True)
    fixtures = Path(__file__).parent / "fixtures"
    for name in ("1", "2", "21", "3", "4", "41", "5", "51", "6"):
        subprocess.run([
            str(args.executable.resolve()), str(fixtures / f"scene{name}.txt"),
            str(args.output / f"scene{name}.png"), "1000", "1000", "free", "world", args.checker_lighting
        ], check=True)

if __name__ == "__main__":
    main()
