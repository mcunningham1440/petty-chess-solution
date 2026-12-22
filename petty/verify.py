"""Run the archived readers in fresh workspaces, keeping prior results separate."""
import argparse
import hashlib
import os
from pathlib import Path
import shutil
import subprocess
import sys
import tempfile

ROOT = Path(__file__).resolve().parent
KIT = ROOT / "verifier"
SEAL = Path("phase7/seal/seal4")
EVIDENCE = ROOT / "evidence"


def require(ok, message):
    if not ok:
        raise SystemExit(message)


def rows(path):
    return [line.split() for line in path.read_text().splitlines()]


def metadata():
    # Check the exported archive files before using its internal paths.
    for digest, name in rows(ROOT / "SHA256SUMS"):
        require(hashlib.sha256((ROOT / name).read_bytes()).hexdigest() == digest,
                f"Digest mismatch for {name}")
    jobs = rows(KIT / SEAL / "jobs")
    objects = {key: int(size) for _, size, key in rows(KIT / SEAL / "payloads")}
    require(len(jobs) == 25 and len(objects) == 26 and
            sum(objects.values()) == 41609721904, "Unexpected archive inventory")
    require({job[-1] for job in jobs} | {"common/zero.tar"} == set(objects),
            "Payload list differs from jobs")
    return jobs, objects


def check_totals(jobs, objects, results):
    lines = rows(EVIDENCE / "totals")
    require(len(lines) == 29, "Unexpected totals file")
    counts = []
    for job, saved in zip(jobs, lines[1:26]):
        name, _, _, _, key = job
        last = (results / name).read_text().splitlines()[-1].split(" CPU ")[0].split()
        values = [int(n) for n in last[2::2]] + [objects[key]]
        require([name, *map(str, values)] == saved, f"Unexpected totals for {name}")
        counts.append(values)
    for label, group, row in (("BLACK", counts[1:], lines[26]), ("ALL", counts, lines[27])):
        require([label, *(str(sum(col)) for col in zip(*group))] == row,
                f"Incorrect {label} aggregate")
    require(lines[-1][-1] == str(sum(objects.values())), "Incorrect archive size")


def main():
    ap = argparse.ArgumentParser(description=__doc__)
    modes = ap.add_mutually_exclusive_group(required=True)
    modes.add_argument("--records", action="store_true", help="check saved evidence only")
    modes.add_argument("--local", type=Path, metavar="DIR", help="replay from local archive")
    modes.add_argument("--s3", metavar="BUCKET", help="replay from the original S3 archive")
    args = ap.parse_args()
    require(__debug__ and "BOX" not in os.environ, "Run with ./verify.sh")
    jobs, objects = metadata()
    if args.local:
        source = args.local.resolve()
        for name, size in objects.items():
            path = source / name
            require(path.is_file() and path.stat().st_size == size,
                    f"Missing or wrong size ({size} expected) for {path}")
    if not args.records:
        require(sys.platform.startswith("linux") and sys.byteorder == "little",
                "Full replay requires little-endian Linux")
        require(1 <= int(os.getenv("W", "44")) <= 192, "W must be between 1 and 192")
        for tool in ["g++", "c++", "bash", "zstd", "tar", "sha256sum", "/usr/bin/time"]:
            require(shutil.which(tool), f"Missing {tool}")
        if args.s3:
            require(shutil.which("aws"), "Install the AWS CLI for --s3")
    with tempfile.TemporaryDirectory(prefix="petty-") as tmp:
        work = Path(tmp).resolve()
        shutil.copytree(KIT, work, dirs_exist_ok=True)
        env = dict(os.environ, TMPDIR=str(work))
        def run(*cmd, **kwargs):
            return subprocess.run(cmd, cwd=work, env=env, check=True, **kwargs)

        check = [sys.executable, "-B", "phase7/seal/check.py", "seal4"]
        if args.records:
            run(*check, "--records")
            # The original comparator prints a replay success line even for
            # historical input. Never emit that line in records-only mode.
            shutil.copytree(EVIDENCE / "replay", work / "seal-results")
            check_totals(jobs, objects, work / "seal-results")
            result = run(*check, stdout=subprocess.PIPE, text=True)
            require(result.stdout.splitlines() == (EVIDENCE / "finalcheck").read_text().splitlines(),
                    "The saved result comparison changed")
            print("PASS opening structure and saved results. No proof tapes or tables replayed.")
            return

        if args.local:
            (work / "reuse").symlink_to(source, target_is_directory=True)
        else:
            (work / "reuse").mkdir()

        def fetch(key):
            if args.s3:
                f = work / "reuse" / key
                f.parent.mkdir(parents=True, exist_ok=True)
                run("aws", "s3", "cp", f"s3://{args.s3}/{key}", str(f),
                    "--only-show-errors", "--region", "us-east-2")

        # Nothing from evidence/replay is copied or used as a traversal result.
        run(*check, "--records")
        play = ["bash", "phase7/seal/play", "seal4"]
        fetch("common/zero.tar")
        run(*play, "build")
        run("bash", "phase7/safety/check")
        for i, (name, _, _, _, key) in enumerate(jobs, 1):
            print(f"[{i}/25] {name}", flush=True)
            fetch(key)
            run(*play, name)
        check_totals(jobs, objects, work / "seal-results")
        run(*check)


if __name__ == "__main__":
    try:
        main()
    except subprocess.CalledProcessError as exc:
        sys.exit(f"Verification failed at {exc.cmd[0]} (exit {exc.returncode})")
