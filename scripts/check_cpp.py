"""Проверки только исходников проекта: форматирование или clang-tidy по базе CMake."""

import argparse
import json
from pathlib import Path
import subprocess

ROOT = Path(__file__).resolve().parents[1]


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("mode", choices=("format", "tidy"))
    parser.add_argument("--build-dir", type=Path, default=ROOT / "build")
    args = parser.parse_args()
    if args.mode == "format":
        files = sorted(
            path for directory in ("include", "src", "tests", "prototypes")
            for path in (ROOT / directory).rglob("*")
            if path.suffix in (".hpp", ".cpp", ".h")
        )
        subprocess.run(["clang-format", "--dry-run", "--Werror", *map(str, files)], check=True)
    else:
        build = args.build_dir.resolve()
        entries = json.loads((build / "compile_commands.json").read_text())
        sources = set()
        for entry in entries:
            path = Path(entry["file"]).resolve()
            if path.is_relative_to(ROOT) and path.relative_to(ROOT).parts[0] in (
                "src", "tests", "prototypes"
            ):
                sources.add(path)
        if not sources:
            raise SystemExit("В compile_commands.json нет исходников проекта.")
        for source in sorted(sources):
            result = subprocess.run(
                ["clang-tidy", "--quiet", "-p", str(build), str(source)],
                text=True, capture_output=True,
            )
            if result.returncode:
                raise SystemExit(result.stdout + result.stderr)
        print(f"clang-tidy: проверено {len(sources)} файлов проекта.")


if __name__ == "__main__":
    main()
