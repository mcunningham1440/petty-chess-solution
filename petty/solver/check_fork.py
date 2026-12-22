"""Replay a conditional branch. Only the full Archway tape proves its exits."""
import sys
from pathlib import Path

here = Path(__file__).resolve().parent
sys.path.insert(0, str(here.parent / "verifier/scripts"))
from game import BOX, play, fen, legal, moves

if BOX or not __debug__:
    raise SystemExit("Unset BOX and enable assertions")
line = "a2a3 a5a4 a1a2 c5c4 e2e3 d6e4 d1c3 e6d6 a2a1 a6a5 e1d1 d5d4 c3a2 d4d3 c2c3 e4c5 e3e4"
root, side = play(line)
assert side == 1
source = Path(sys.argv[1]) if len(sys.argv) == 2 else here / "examples/fork.moves"
rows = [line.split() for line in source.read_text().splitlines()]
policy = dict(rows)
boundary = set((here / "examples/fork.exits").read_text().splitlines())
assert len(policy) == len(rows) and not policy.keys() & boundary
pending, visited, exits = [root], set(), set()
edges = 0
while pending:
    board = pending.pop()
    key = fen(board)
    if key in boundary:
        exits.add(key)
        continue
    if key in visited:
        continue
    visited.add(key)
    after = legal(board, 1)[policy[key]]
    for move, child in moves(after, 0):
        if board == root:
            print(policy[key], move, policy[fen(child)])
        edges += 1
        pending.append(child)
assert visited == policy.keys()
assert exits == boundary
print(f"{len(visited)} decisions, {edges} replies, {len(exits)} assumed exits")
