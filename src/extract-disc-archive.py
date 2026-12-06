"""Validate archive paths before letting idecomp write the game files."""

import os
import sys
from pathlib import Path


def main():
    dependencies, source, output = map(Path, sys.argv[1:])
    sys.path.insert(0, str(dependencies))
    import idecomp

    encoding = "Windows-1252"
    archive = idecomp.Archive(str(source), encoding)
    root = output.resolve()
    for entry in idecomp.filter_list(False, archive, archive.get_part(1)):
        member = Path(entry.path)
        if (not member.parts or member.anchor or any(
                ":" in part or part.endswith((" ", ".")) or is_reserved(part)
                for part in member.parts)
                or not (root / member).resolve().is_relative_to(root)):
            raise ValueError(f"Unsafe path in DISK1/data.z: {entry.path!r}")
    idecomp.extract_files(str(source), str(output), encoding=encoding)


def is_reserved(name):
    if hasattr(os.path, "isreserved"):
        return os.path.isreserved(name)
    return Path(name).is_reserved()


if __name__ == "__main__":
    main()
