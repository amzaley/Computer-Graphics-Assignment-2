"""Compare the local WebGL project against an unpacked official starter."""
import argparse
import difflib
from pathlib import Path


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("starter", type=Path)
    parser.add_argument("output", type=Path)
    args = parser.parse_args()
    current = Path(__file__).resolve().parents[1] / "webgl"
    args.output.mkdir(parents=True, exist_ok=True)
    summary, patches = [], []
    for file in sorted(current.rglob("*")):
        if not file.is_file():
            continue
        name = file.relative_to(current).as_posix()
        original = args.starter / name
        if not original.exists():
            summary.append(f"ADDED {name}")
            continue
        # Normalize line endings for a meaningful comparison on Windows.
        a, b = original.read_bytes(), file.read_bytes()
        if a == b or a.replace(b"\r\n", b"\n") == b.replace(b"\r\n", b"\n"):
            summary.append(f"UNCHANGED {name}")
        else:
            summary.append(f"CHANGED {name}")
            patches.extend(difflib.unified_diff(a.decode("utf-8").splitlines(True),
                                                 b.decode("utf-8").splitlines(True),
                                                 fromfile=f"starter/{name}", tofile=f"local/{name}"))
    (args.output / "files.txt").write_text("\n".join(summary)+"\n", encoding="utf-8")
    (args.output / "changes.diff").write_text("".join(patches), encoding="utf-8")


if __name__ == "__main__":
    main()
