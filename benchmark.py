"""Generate synthetic traces, verify expected counts and print comparison CSV."""
import csv
from pathlib import Path
import subprocess
import sys
from tempfile import TemporaryDirectory


def main():
    binary = Path(sys.argv[1] if len(sys.argv) > 1 else "cache").resolve()
    workloads = {
        "stream": (i * 4 for i in range(16384)),
        "conflict": ((i % 2) * 4096 for i in range(16384)),
        "hot": (a for i in range(8192) for a in (0, (i + 1) * 4096)),
        "loop": ((i % 2048) * 4 for i in range(16384)),
    }
    with TemporaryDirectory() as tmp:
        for name, addresses in workloads.items():
            (Path(tmp) / name).write_text("".join(f"{a}\n" for a in addresses))
        rows = []
        for size, ways in [(4096, 1), (4096, 2), (4096, 4), (8192, 2)]:
            result = subprocess.run(
                [str(binary), str(size), "64", str(ways), "all", *workloads],
                cwd=tmp, check=True, capture_output=True, text=True,
            )
            rows.extend(csv.DictReader(result.stdout.splitlines()))
        assert len(rows) == 48
        for row in rows:
            hits, misses = int(row["hits"]), int(row["misses"])
            assert hits + misses == 16384
            if row["trace"] == "stream":
                assert misses == 1024
            if row["trace"] == "conflict":
                assert misses == (16384 if row["ways"] == "1" else 2)
            if row["trace"] == "hot" and row["ways"] == "2" and row["bytes"] == "4096":
                if row["policy"] == "lru":
                    assert hits == 8191
                if row["policy"] == "fifo":
                    assert hits == 4096
        writer = csv.DictWriter(sys.stdout, fieldnames=rows[0], lineterminator="\n")
        writer.writeheader()
        writer.writerows(rows)


if __name__ == "__main__":
    main()
