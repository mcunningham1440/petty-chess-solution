"""Reconstruct and authenticate the five proof files in a scratch directory."""
import hashlib
import sys
from pathlib import Path


def prepare(dest):
    base = Path(__file__).resolve().parents[1]
    dest.mkdir(parents=True, exist_ok=False)
    for line in (base / "SHA256SUMS").read_text().splitlines():
        expected, name = line.split()
        path = base / name
        if path.name in {"baby-b", "jacobs-b"}:
            parts = sorted(path.with_suffix(".parts").iterdir())
            data = b"".join(part.read_bytes() for part in parts if part.name.isdigit())
        else:
            data = path.read_bytes()
        if hashlib.sha256(data).hexdigest() != expected:
            raise SystemExit("Digest mismatch for " + name)
        (dest / path.name).write_bytes(data)
    print("Certificate digests match")


if __name__ == "__main__":
    if len(sys.argv) != 2:
        raise SystemExit("Usage: python3 src/prepare.py NEW_DIRECTORY")
    prepare(Path(sys.argv[1]))
