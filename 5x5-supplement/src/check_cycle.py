"""Verify the final Jacobs opening closure and its strongly connected component."""
import struct
import subprocess
import sys
from pathlib import Path

checker, certificate = sys.argv[1:]
opening = Path(__file__).resolve().parents[1] / "proof" / "jacobs-opening.txt"
choices = dict(row.split() for row in opening.read_text().splitlines())
root = "bnrqk/ppppp/2P2/PP1PP/KQRNB"

successors = {}
for position, move in choices.items():
    result = subprocess.check_output(
        [checker, "5", position, "1", "perft", "1", move], text=True
    )
    successors[position] = [row.split()[1] for row in result.splitlines()[2:]]


def reachable(start):
    seen = set()
    pending = [start]
    while pending:
        position = pending.pop()
        if position in choices and position not in seen:
            seen.add(position)
            pending.extend(successors[position])
    return seen


def counts(positions):
    replies = [child for pos in positions for child in successors[pos]]
    outside = [child for child in replies if child not in positions]
    return len(positions), len(replies), len(replies) - len(outside), len(outside), len(set(outside))


def position_key(position):
    squares = "".join(
        "".join("." * int(c) if c.isdigit() else c for c in rank)
        for rank in reversed(position.split("/"))
    )
    low = high = 0
    for index, piece in enumerate(squares):
        kind = ".pnbrqk".index(piece.lower())
        low |= ((kind & 1) | ((kind >> 1 & 1) << 25)) << index
        high |= ((kind >> 2) | (int(piece.isupper()) << 25)) << index
    return low, high


def square(index):
    return chr(97 + index % 5) + str(index // 5 + 1)


core = reachable(root)
access = {position: reachable(position) for position in core}
components = {frozenset(other for other in access[p] if p in access[other]) for p in core}
largest = max(components, key=len)
if len(choices) != 33 or counts(core) != (26, 215, 49, 166, 134):
    raise SystemExit("Opening closure counts differ")
if counts(largest) != (19, 155, 40, 115, 91):
    raise SystemExit("King cycle counts differ")
if any(choices[p] not in ("e4e5", "e5e4") for p in largest):
    raise SystemExit("Unexpected move in king cycle")

# Check the reached prefix against the full, independently verified strategy.
needed = {position_key(position): position for position in core}
with open(certificate, "rb") as stream:
    while needed and (block := stream.read(1 << 20)):
        for low, high in struct.iter_unpack("<QQ", block):
            position = needed.pop((low, high & ((1 << 50) - 1)), None)
            if position is not None:
                move = high >> 50
                if square(move >> 9) + square((move >> 3) & 31) != choices[position]:
                    raise SystemExit("Opening move differs at " + position)
if needed:
    raise SystemExit("Opening closure missing from full proof")
print("PASS Jacobs opening closure, 26 decisions and 215 replies")
print("PASS king cycle, 19 positions, 40 internal replies and 115 exits to 91 boards")
