# Verifying the Petty chess draw

The [claim](PROOF.md) concerns the [specified starting position and rules](RULES.md). Run the commands below from the repository root. No chess engine, model or discovery run is required.

| Check | Inputs | What it establishes |
|---|---|---|
| Saved results | This checkout, Python 3.9+ and a C++17 compiler | Opening coverage and consistency of the recorded results |
| Short example | This checkout, Make, C++20 and libzstd | A small strategy can be found, encoded and replayed by two readers |
| **Full verification** | This checkout, Linux tools and the 26 external files | **Both non-loss strategies from the initial position** |

## Check the saved results

```sh
./petty/verify.sh --records
```

This checks [file hashes](SHA256SUMS), reconstructs legal opening moves in Python and C++, checks the connecting strategy, and reconciles recorded counts, table exceptions and input digests. Expect `PASS opening structure and saved results. No proof tapes or tables replayed.` The original [negative tests](evidence/negative4) document eight deliberately broken inputs rejected during assembly.

To try the format on a small position, run `make -C petty/solver example`. See the [solver notes](solver/README.md) for the position, build options and the last-branch example.

## Obtain the proof data

The 25 proof tapes and shared endgame archive are available from [Zenodo](https://doi.org/10.5281/zenodo.25506467) as ten tar files (41.6 GB total). All ten files should be downloaded to the same directory. From that directory, the 26 files listed in the [payload manifest](verifier/phase7/seal/seal4/payloads) can be extracted with the following commands.

```sh
mkdir petty-data && (
  set -e
  for part in 01 02 03 04 05 06 07 08 09 10; do
    tar -xf "petty-proof-${part}-of-10.tar" -C petty-data
  done
)
```

For the local replay below, `/path/to/archive` should be replaced with the absolute path to `petty-data`. The two inner tar files, `common/zero.tar` and `phase4/blackwave.tar`, should be left intact. About 83.2 GB is needed if both the downloads and extracted files are retained, in addition to the replay workspace.

The 26 rows give the SHA-256 digest, exact size in bytes and relative path. Keep the directory structure intact. The total is **41,609,721,904 bytes** for 25 compressed proof tapes and one endgame archive. The historical [starter kit](evidence/kit.sha) was a 27th object. Its 278 files are already unpacked under [verifier/](verifier/). The original directory names and internal paths are preserved for reproducibility. A separate [census note](verifier/ENDINGS.md) supplies context for the endgame counts.

## Run a fresh replay

Use a little-endian 64-bit Linux host with GCC supporting C++20 and OpenMP, Python 3.9+, Bash, GNU coreutils, GNU tar, GNU time at `/usr/bin/time`, zstd, and development headers for zstd and zlib. On Ubuntu the relevant packages include `build-essential python3 time zstd libzstd-dev zlib1g-dev`. The S3 option also needs the AWS CLI and read access to the listed objects.

Allow **256 GiB of RAM** and **80 GB of free temporary disk** in addition to any existing archive copy. Set `TMPDIR` to an existing disk-backed directory if the system temporary directory is small. Allow several hours depending on the CPU, storage and network. The largest recorded tape replay used about 101 GiB of resident memory. The script processes one tape at a time. `W` sets the OpenMP thread count from 1 to 192 and defaults to 44.

With a local archive, supply the directory containing `common/zero.tar`, `phase4/blackwave.tar` and the `phase5`, `phase6` and `phase7` payload directories.

```sh
W=80 ./petty/verify.sh --local /path/to/archive
```

With access to the original S3 archive, set `BUCKET` to the bucket name and run

```sh
W=80 ./petty/verify.sh --s3 "${BUCKET:?Set BUCKET to the archive bucket name}"
```

Both options use a fresh temporary working directory and leave the checkout and any local input files unchanged. The S3 option downloads into that directory. Temporary downloads and scratch files are removed on exit. To retain the console output, redirect it to a log and check the command's exit status.

**Require exit status zero and the final line below.**

```text
PASS complete replay, both sides
```

The initial `PASS records only` line is an intermediate check. A missing file, failed digest, incomplete opening, illegal action, unconsumed instruction, unsafe endgame or mismatched result invalidates the run. The full modes create fresh results for all 25 tapes and never seed them from [the historical replays](evidence/replay/).

## How to audit the code

1. [The driver](verify.py) checks the inventory, creates an isolated workspace and selects the replay mode. The [job list](verifier/phase7/seal/seal4/jobs) maps each tape to its starting boards, reference counts, tape digests and stored file.
2. [The opening checker](verifier/phase7/seal/check.py) regenerates the branches. [The connecting check](verifier/phase7/stitch/check.py) ties a short explicit policy to the `estate` and `four` starting sets. [The tape script](verifier/phase7/seal/play) checks both compressed and expanded digests.
3. [The bitboard reader](verifier/phase4/wave/portable.cpp) constructs the next layer of defender boards. [The parallel build](verifier/phase4/wave/parallel.py) partitions this work across 128 groups. Each group has a little-endian 32-bit byte count per layer. A new decision consumes a zero-based index into the ordered legal moves. Byte 254 requires stalemate. Exact repeats consume no byte. The queue and the input must end together.
4. The defender is internally Black. For the White tape, swapping colors and reflecting ranks preserves the initial array and maps the internal move `b5b4` to White's `b2b3`. Endgame lookups use the actual side to move after each capture.
5. [The endgame checker](verifier/phase7/safety/README.md) tests the safety implications of the shared table data using a [separate move generator](verifier/assistant1/run2/mailbox.h). [The result comparison](verifier/phase7/safety/compare.py) checks the census and the exceptional positions. The bitboard reader and endgame checker share the table layout and symmetry indexing.

The historical kit includes its original internal instructions. The commands above are the entry points for this repository.
