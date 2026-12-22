# Verifying the Petty chess result

This is a weak solution certificate for the specified starting position. Its intended claim is a draw. Use the full check described below to establish that claim. An intermediate archive may contain only some openings.

## Rules and proof principle

White moves first from `qkbnr/ppppp/5/5/PPPPP/QKBNR`. Files run from a to e. Both players have QKBNR on the back rank and five pawns immediately in front. There is no double step, en passant or castling. An advancing pawn promotes to any queen, rook, bishop or knight. Stalemate is drawn. The project permits a draw at three occurrences or 100 reversible plies, with mate taking priority. The result is specific to these rules.

For one color to avoid losing, it suffices to provide one legal choice on its own turns, all legal continuations on opposing turns, and a safe outcome at every exit. Cycles are allowed. An infinite play cannot force a loss, and the defender can claim a draw. A terminal defender position is accepted only if safe. A bare opposing king cannot checkmate. A drop to six or fewer pieces from above six is a capture and starts a fresh counter. The table check verifies that every label used this way gives the required side a non-loss. The proof requires no engine evaluations.

The White proof starts at the initial position. It exchanges colors and reverses the rank order to use the same defender-to-move convention as the Black tapes. This is a symmetry of the rules, including promotion and pawn movement. White selects 1.b3. To prove the matching bound for Black, the opening checker enumerates all possible White starts and all legal continuations through three plies with two move generators. It checks the initial board of the appropriate tape, either after White's first move or after the selected Black reply and every legal second move by White. The shorter policy in phase7/stitch/check.py also checks every exit against its two component proofs.

Above the tables a tape specifies a legal move by ordinal on the first visit to a defender board. The verifier follows every opponent reply, compares complete board keys to handle repeated positions, and rejects missing or surplus data. The graph can be partitioned by the opening history. When two such graphs share a later position, either branch may keep its own strategy. Summing the board counts of separate tapes therefore counts overlaps.

## Reproduce from the final archive

Obtain the SHA-256 digest of phase7/whole/complete.tar from the run record. Use a fresh Linux directory, a C++20 compiler with OpenMP, Python 3, GNU tar, GNU time, zstd, zlib and their development packages. Install the AWS CLI if fetching over S3. A large-memory machine is needed for the largest replay. The trial uses a 192-core worker with about 186 GiB available for shared memory. Plan for 256 GiB RAM or more, at least 80 GB of free workspace and several hours for a fresh replay. Do not run Python with optimization flags. No solver, engine, search memory, other historical working directory or model is needed.

```sh
# Set BUCKET to the archive bucket name and EXPECTED to the recorded SHA-256.
aws s3 cp "s3://$BUCKET/phase7/whole/complete.tar" complete.tar --region us-east-2
echo "$EXPECTED  complete.tar" | sha256sum -c -
tar xf complete.tar
export TMPDIR="$PWD/scratch"
mkdir -p "$TMPDIR"
W=80 bash phase7/seal/restore seal4 "$BUCKET"
```

The script fetches each payload as needed. Alternatively, place every object in phase7/seal/seal4/payloads under reuse/ with its original key, including common/zero.tar. The columns give SHA-256, byte length and object key. Local payloads are checked against the same manifest. For offline verification give the restore script a dummy bucket as its second argument. Every check must succeed. The final line must be `PASS complete replay, both sides`. Keep seal-results with the directory to rerun the result comparison using `python3 -B phase7/seal/check.py seal4`.

The restore builds a bitboard verifier from phase4/wave and tests the table outcomes with phase7/safety/check using the separate mailbox move generator. The table layout and symmetry indexing are shared. For the exceptions at the reversible-move limit the checker analyzes all remaining 99 plies. The files in phase7/safety/first record the comparison counts, clock exceptions and hashes. The current replay must reproduce them. The opening check also compares the defender boards, moves, reply counts, and terminal and transposition totals with those recorded when each tape was made. Matching counts alone are insufficient. Only the full replay independently verifies move legality, exhaustive replies and safe exits.

A check using `--records` only validates manifests, saved totals and opening structure. A check using `--partial` permits missing openings. Neither mode is sufficient to establish the final result.
