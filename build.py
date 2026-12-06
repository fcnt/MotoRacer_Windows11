#!/usr/bin/env python3
"""Build a private Windows 11 installation from a Moto Racer disc."""

import argparse
import hashlib
import os
import shutil
import subprocess
import sys
import tempfile
from pathlib import Path
from urllib.request import urlopen
from struct import unpack
from wave import Error as WaveError, open as open_wave
from zipfile import ZipFile


ROOT = Path(__file__).resolve().parent
SHIMS = ("mrreg032.dll", "mrmmx.dll")
IDECOMP = "bd2b77624b96bb2a4f347518d087126759296a03"
DEPS = {
    "idecomp.py": (
        f"https://raw.githubusercontent.com/lephilousophe/idecomp/{IDECOMP}/idecomp.py",
        "a116f3cafc4e59be461b40ebe15b50c0782e7040a0ead7da7950f98e8359545a",
    ),
    "pwexplode.py": (
        f"https://raw.githubusercontent.com/lephilousophe/idecomp/{IDECOMP}/pwexplode.py",
        "3e9818e19f44c162df0baec649c09394bc149f829eeb7dcd67ed807c0ec1a3f9",
    ),
    "DDrawCompat-v0.7.2.zip": (
        "https://github.com/narzoul/DDrawCompat/releases/download/v0.7.2/DDrawCompat-v0.7.2.zip",
        "a932a4dcb2100552b6918fd4a3cc7de138bb97448bbca2a7051954993a397b39",
    ),
    "DDrawCompat-LICENSE.txt": (
        "https://raw.githubusercontent.com/narzoul/DDrawCompat/v0.7.2/LICENSE.txt",
        "3662a9adfe6feddb077f96dfad3cb30408540a2a3eae5a656b7ff4375e622be0",
    ),
    "DirectWinMM-x86-v2.3.2.zip": (
        "https://github.com/Jione/Direct-WinMM/releases/download/v2.3.2/DirectWinMM-x86-v2.3.2.zip",
        "56a7a4a529b1b700dc1ce1483971ef1336798da5f2b48a4115938ff0b42b8813",
    ),
}


def sha256(path):
    with path.open("rb") as stream:
        return hashlib.file_digest(stream, "sha256").hexdigest()


def find_tool(name, install_dir):
    path = shutil.which(f"{name}.exe")
    if path:
        return Path(path)
    fallback = Path(os.environ["ProgramFiles"]) / install_dir / f"{name}.exe"
    if fallback.is_file():
        return fallback
    raise ValueError(f"{name}.exe was not found. Install it or add its folder to PATH.")


def find_sdk():
    kits = Path(os.environ["ProgramFiles(x86)"]) / "Windows Kits" / "10" / "Lib"
    candidates = [
        path for path in kits.glob("*/um/x86")
        if all((path / name).is_file()
               for name in ("advapi32.lib", "kernel32.lib", "winmm.lib", "xinput.lib"))
    ]
    if not candidates:
        raise ValueError("Install the Windows 10 or 11 SDK with the x86 libraries.")
    return max(candidates, key=lambda path: tuple(map(int, path.parent.parent.name.split("."))))


def run(*command, cwd=None):
    subprocess.run([os.fspath(argument) for argument in command], cwd=cwd, check=True)


def get_dependencies(directory, cache):
    for name, (url, expected) in DEPS.items():
        target = directory / name
        if cache is None:
            print(f"Downloading {name}", flush=True)
            with urlopen(url, timeout=45) as response, target.open("wb") as output:
                shutil.copyfileobj(response, output)
        else:
            shutil.copyfile(cache / name, target)
        if sha256(target) != expected:
            raise ValueError(f"SHA-256 mismatch for {name}.")


def convert_disc(source, target):
    print("Reading the data track", flush=True)
    sync = b"\x00" + b"\xff" * 10 + b"\x00"
    with source.open("rb") as image:
        image.seek(16 * 2048)
        if image.read(7) == b"\x01CD001\x01":
            shutil.copyfile(source, target)
            return
        image.seek(16 * 2352 + 16)
        if image.read(7) != b"\x01CD001\x01":
            raise ValueError("Expected a Mode 1 data track with an ISO 9660 volume.")
        image.seek(0)
        with target.open("wb") as output:
            while sector := image.read(2352):
                if len(sector) != 2352 or sector[:12] != sync or sector[15] != 1:
                    raise ValueError(f"Invalid Mode 1 sector at byte {image.tell() - len(sector)}.")
                output.write(sector[16:2064])


def find_tracks(image, audio_dir):
    if not image.stem.endswith("_01"):
        raise ValueError("Name the data track with the _01 suffix, e.g. MOTORACER_01.iso.")
    tracks = []
    for number in range(2, 14):
        path = audio_dir / f"{image.stem[:-2]}{number:02d}.wav"
        with open_wave(str(path), "rb") as track:
            samples = track.getnframes()
            if track.getparams()[:3] != (2, 2, 44100) or not samples or samples % 588:
                raise ValueError(f"Expected a whole number of CD audio frames in {path.name}.")
        with path.open("rb") as track:
            header = track.read(44)
        # The game DLL reports exact lengths for the original CD rip's PCM layout.
        chunks = b"WAVEfmt \x10\0\0\0\x01\0\x02\0\x44\xac\0\0\x10\xb1\x02\0\x04\0\x10\0data"
        if (len(header) != 44 or header[8:40] != chunks
                or unpack("<I", header[40:44])[0] != samples * 4
                or path.stat().st_size != 44 + samples * 4):
            raise ValueError(f"Expected the original 44-byte PCM WAV header in {path.name}.")
        tracks.append(path)
    return tracks


def compile_shim(clang, linker, sdk, temporary, output, sources, name, *libraries):
    source_dir = ROOT / "src"
    objects = []
    for source in sources:
        obj = temporary / f"{source}.obj"
        run(clang, "--target=i686-pc-windows-msvc", "-O2", "-fno-builtin",
            "-fno-stack-protector", "-c", source_dir / f"{source}.c", "-o", obj)
        objects.append(obj)
    definition = source_dir / f"{sources[0]}.def"
    run(linker, "/DLL", "/NOENTRY", "/NODEFAULTLIB", "/MACHINE:X86",
        f"/DEF:{definition}", f"/IMPLIB:{temporary / (name + '.lib')}",
        f"/OUT:{output / (name + '.dll')}", f"/LIBPATH:{sdk}", *libraries, *objects)


def compile_compatibility(temporary, output):
    clang = find_tool("clang", "LLVM/bin")
    linker = find_tool("lld-link", "LLVM/bin")
    sdk = find_sdk()
    compile_shim(clang, linker, sdk, temporary, output, ("moto-registry",), "mrreg032",
                 "advapi32.lib", "kernel32.lib")
    compile_shim(clang, linker, sdk, temporary, output, ("moto-cdda", "moto-xinput"),
                 "mrmmx", "kernel32.lib", "winmm.lib", "xinput.lib")


def build(args):
    if os.name != "nt":
        raise ValueError("Run this build on Windows 11.")
    source = args.image.resolve(strict=True)
    output = args.output.resolve()
    if output.exists():
        raise ValueError(f"Choose a new output directory: {output}")
    tracks = find_tracks(source, args.audio_dir or source.parent)
    seven_zip = find_tool("7z", "7-Zip")
    output.parent.mkdir(parents=True, exist_ok=True)

    with tempfile.TemporaryDirectory(prefix=".moto-build-", dir=output.parent) as scratch:
        temporary = Path(scratch)
        game = temporary / "game"
        game.mkdir()
        if args.prebuilt_dir is None:
            compile_compatibility(temporary, game)
        else:
            for shim in SHIMS:
                shutil.copyfile(args.prebuilt_dir / shim, game / shim)

        disc = game / "Moto Racer Disc.iso"
        convert_disc(source, disc)
        run(seven_zip, "x", disc, "DISK1/data.z", f"-o{temporary}", "-y")
        archive = temporary / "DISK1" / "data.z"
        if not archive.is_file():
            raise ValueError("DISK1/data.z was not found on the disc.")

        dependencies = temporary / "dependencies"
        dependencies.mkdir()
        get_dependencies(dependencies, args.dependency_cache)
        run(sys.executable, ROOT / "src" / "extract-disc-archive.py",
            dependencies, archive, game)
        original = game / "MOTO.EXE"
        if not original.is_file():
            raise ValueError("MOTO.EXE was not found in DISK1/data.z.")
        run(sys.executable, ROOT / "src" / "redirect-imports.py", original, original)

        music = game / "Music"
        music.mkdir()
        for number, track in enumerate(tracks, 2):
            shutil.copyfile(track, music / f"Track{number:02d}.wav")
        for file in (ROOT / "runtime").iterdir():
            shutil.copyfile(file, game / file.name)

        with ZipFile(dependencies / "DDrawCompat-v0.7.2.zip") as wrapper:
            (game / "ddraw.dll").write_bytes(wrapper.read("ddraw.dll"))
        shutil.copyfile(dependencies / "DDrawCompat-LICENSE.txt", game / "DDrawCompat-LICENSE.txt")
        with ZipFile(dependencies / "DirectWinMM-x86-v2.3.2.zip") as wrapper:
            (game / "_mrcda.dll").write_bytes(wrapper.read("winmm.dll"))
            (game / "THIRD-PARTY-NOTICES.txt").write_bytes(wrapper.read("THIRD-PARTY-NOTICES.txt"))

        game.rename(output)

    print(f"Ready: {output / 'Play Moto Racer.cmd'}")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("image", type=Path, nargs="?", help="Path to your MOTORACER_01.iso")
    parser.add_argument("--audio-dir", type=Path, help="Directory with tracks 02–13 (default: next to the ISO)")
    parser.add_argument("--output", type=Path, default=ROOT / "build" / "MotoRacer",
                        help="New directory for the private playable copy")
    parser.add_argument("--dependency-cache", type=Path,
                        help="Optional directory with the pinned dependency files for an offline build")
    parser.add_argument("--prebuilt-dir", type=Path, help="Use compatibility DLLs from this directory")
    parser.add_argument("--prompt", action="store_true", help="Ask for the disc image path")
    args = parser.parse_args()
    try:
        if args.image is None:
            if not args.prompt:
                parser.error("specify the disc image path")
            path = input("Disc image path (for example D:\\CDImages\\MOTORACER_01.iso): ").strip().strip('"')
            if not path:
                raise ValueError("The disc image path is required.")
            args.image = Path(path)
        build(args)
    except (OSError, ValueError, EOFError, WaveError, subprocess.CalledProcessError) as error:
        parser.exit(1, f"Build failed: {error}\n")


if __name__ == "__main__":
    main()
