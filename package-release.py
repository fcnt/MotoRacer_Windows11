"""Package the player kit with prebuilt shims and the official CPython embeddable ZIP."""

import argparse
import os
import sys
import tempfile
from pathlib import Path
from zipfile import ZIP_DEFLATED, ZipFile

sys.path.insert(0, str(Path(__file__).resolve().parent))
from build import ROOT, SHIMS, compile_compatibility


def package(python_embed, output):
    output = output.resolve()
    output.parent.mkdir(parents=True, exist_ok=True)
    prefix = "moto-racer-win11"
    with tempfile.TemporaryDirectory(prefix=".moto-release-", dir=output.parent) as scratch:
        staging = Path(scratch)
        compile_compatibility(staging, staging)
        archive = staging / "player.zip"
        with ZipFile(python_embed) as python, ZipFile(archive, "w", ZIP_DEFLATED) as kit:
            names = python.namelist()
            if (not {"python.exe", "LICENSE.txt"}.issubset(names)
                    or not any(name.endswith("._pth") for name in names)
                    or any(Path(name).name != name or "/" in name or ":" in name for name in names)):
                raise ValueError("Expected the official Windows x64 CPython embeddable ZIP.")
            for name in names:
                kit.writestr(f"{prefix}/python/{name}", python.read(name))
            for shim in SHIMS:
                kit.write(staging / shim, f"{prefix}/prebuilt/{shim}")
            for name in ("README.md", "LICENSE", "build.py",
                         "src/extract-disc-archive.py", "src/redirect-imports.py"):
                kit.write(ROOT / name, f"{prefix}/{name}")
            for file in (ROOT / "runtime").iterdir():
                kit.write(file, f"{prefix}/runtime/{file.name}")
            launcher = ROOT / "release" / "Build-Moto-Racer.cmd"
            kit.writestr(f"{prefix}/{launcher.name}", launcher.read_text().replace("\n", "\r\n"))
        os.replace(archive, output)
    print(f"Ready: {output}")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("python_embed", type=Path, help="Official Windows x64 CPython embeddable ZIP")
    parser.add_argument("output", type=Path, help="Output path for the player ZIP")
    args = parser.parse_args()
    package(args.python_embed, args.output)
