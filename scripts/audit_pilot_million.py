"""Audit the bounded million-point K-means pilot without changing its raw CSV."""

import argparse
import csv
import math
import statistics
from collections import defaultdict
from pathlib import Path

FIELDS = ["variant", "init", "n", "d", "k", "threads", "schedule", "chunk",
          "seed", "run", "iters", "inertia", "t_init", "t_io", "t_assign",
          "t_update", "t_compute", "t_total"]


def percentile(values, fraction):
    ordered = sorted(values)
    index = (len(ordered) - 1) * fraction
    low = math.floor(index)
    high = math.ceil(index)
    return ordered[low] + (ordered[high] - ordered[low]) * (index - low)


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("batch", type=Path)
    args = parser.parse_args()
    path = args.batch / "raw_kmeans.csv"
    groups = defaultdict(list)
    baselines = {}
    seen = set()
    with path.open(newline="", encoding="utf-8") as handle:
        reader = csv.DictReader(handle)
        assert reader.fieldnames == FIELDS, reader.fieldnames
        for line, row in enumerate(reader, 2):
            key = (row["init"], row["variant"], int(row["threads"]), row["schedule"])
            run = int(row["run"])
            assert (key, run) not in seen, (line, key, run)
            seen.add((key, run))
            assert (int(row["n"]), int(row["d"]), int(row["k"]), int(row["chunk"]),
                    int(row["seed"]), int(row["iters"])) == (1000000, 16, 16, 0, 42, 100), line
            assert 1 <= run <= 5, line
            for name in FIELDS[11:]:
                assert math.isfinite(float(row[name])), (line, name)
            assert float(row["t_compute"]) > 0, line
            groups[key].append((line, row))
            if row["variant"] == "seq":
                assert key[2:] == (1, "static"), line
                baselines[(row["init"], run)] = (line, row)

    expected = {(init, "seq", 1, "static") for init in ("random", "kpp")}
    expected |= {(init, variant, threads, schedule)
                 for init in ("random", "kpp")
                 for variant in ("atomic", "critical", "local")
                 for threads in (4, 8) for schedule in ("static", "dynamic")}
    assert set(groups) == expected, (expected - set(groups), set(groups) - expected)
    assert len(seen) == 130
    assert all({int(row["run"]) for _, row in rows} == set(range(1, 6)) and len(rows) == 5
               for rows in groups.values())

    max_rel = 0.0
    failures = []
    for key, rows in groups.items():
        for line, row in rows:
            seq_line, seq = baselines[(row["init"], int(row["run"]))]
            rel = abs(float(row["inertia"]) - float(seq["inertia"])) / abs(float(seq["inertia"]))
            max_rel = max(max_rel, rel)
            if int(row["iters"]) != int(seq["iters"]) or not math.isclose(
                    float(row["inertia"]), float(seq["inertia"]), rel_tol=1e-9, abs_tol=1e-12):
                failures.append((line, seq_line))
    assert not failures, failures

    output = args.batch / "analysis" / "pilot_audit.csv"
    output.parent.mkdir(exist_ok=True)
    with output.open("w", newline="", encoding="utf-8") as handle:
        writer = csv.writer(handle)
        writer.writerow(["init", "variant", "threads", "schedule", "count", "raw_lines",
                         "median_t_compute_s", "q25_s", "q75_s", "iqr_s", "iqr_over_median",
                         "min_s", "max_s", "below_10ms", "speedup_vs_seq"])
        for key in sorted(groups):
            rows = groups[key]
            times = [float(row["t_compute"]) for _, row in rows]
            med = statistics.median(times)
            q25, q75 = percentile(times, .25), percentile(times, .75)
            seq_times = [float(row["t_compute"]) for _, row in groups[(key[0], "seq", 1, "static")]]
            writer.writerow([*key, len(rows), ";".join(str(line) for line, _ in rows),
                             med, q25, q75, q75 - q25, (q75 - q25) / med,
                             min(times), max(times), sum(t < .01 for t in times),
                             statistics.median(seq_times) / med])
    print(f"PASS: {len(groups)} configs, {len(seen)} runs; max inertia relative difference {max_rel:.6g}; "
          f"below 10 ms: {sum(float(row['t_compute']) < .01 for rows in groups.values() for _, row in rows)}")
    print(output)


if __name__ == "__main__":
    main()
