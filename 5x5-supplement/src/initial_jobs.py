"""Generate the candidate-opening jobs used at the beginning of each Black search."""
import argparse
import subprocess
from pathlib import Path

POSITIONS = {
    "baby": (
        "kqbnr/ppppp/5/PPPPP/RNBQK", 16_000_000,
        "a2a3b4a3 b2b3e4e3 c2c3a4a3 d2d3c4c3 e2e3d4e3 b1a3b4a3 b1c3b4c3 "
        "a2a3d4d3 a2a3b4b3 c2c3b4c3 d2d3e4d3 b2b3c4c3 b1c3d5c3",
    ),
    "jacobs": (
        "bnrqk/ppppp/5/PPPPP/KQRNB", 12_000_000,
        "a2a3b4a3 a2a3c4c3 b2b3b5a3 b2b3a4b3 b2b3c4b3 c2c3b4b3 c2c3a4a3 "
        "c2c3d4d3 d2d3c4c3 d2d3a4a3 d2d3e4d3 e2e3d4e3 e2e3c4c3 e2e3d4d3 "
        "e2e3b4b3 d1c3b4c3 d1c3d4c3 d1e3d4e3",
    ),
}

parser = argparse.ArgumentParser(description=__doc__)
parser.add_argument("game", choices=POSITIONS)
args = parser.parse_args()
placement, budget, pairs = POSITIONS[args.game]
folder = Path("work") / args.game
folder.mkdir(parents=True, exist_ok=True)
for pair in pairs.split():
    first, second = pair[:4], pair[4:]
    result = subprocess.check_output(
        ["bin/check", "5", placement, "0", "perft", "1", first, second],
        text=True,
    )
    for row in result.splitlines()[2:]:
        reply = row.split()[0]
        print(folder / (pair + reply), placement, 0, budget, 2, 0, 0, first, second, reply)
