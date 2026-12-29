import os
from pathlib import Path


def scan_for_iram(root_dir: str = ".", target: str = "IRAM", ignore_dirs: set[str] | None = None) -> None:
    if ignore_dirs is None:
        ignore_dirs = {".git", ".pio", "build", "__pycache__", "node_modules", ".venv", "venv"}

    root = Path(root_dir)

    for current_root, dirs, files in os.walk(root):
        dirs[:] = [d for d in dirs if d not in ignore_dirs]

        for filename in sorted(files):
            filepath = Path(current_root) / filename

            try:
                with filepath.open("r", encoding="utf-8", errors="ignore") as f:
                    matches = []
                    for line_num, line in enumerate(f, start=1):
                        if target in line:
                            matches.append((line_num, line.rstrip("\r\n")))

                    if matches:
                        print(f"[{filepath.as_posix()}]")
                        for line_num, content in matches:
                            print(f"line {line_num} - {content}")
                        print()
            except OSError:
                continue


if __name__ == "__main__":
    scan_for_iram()
