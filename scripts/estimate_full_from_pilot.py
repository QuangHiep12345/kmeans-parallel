"""Transparent planning extrapolation; never labels pilot data as Full results."""

import argparse
import csv
import statistics
from collections import defaultdict
from pathlib import Path

DATASETS = [(100000, 16, 16), (1000000, 16, 16), (10000000, 16, 16),
            (500000, 4, 16), (500000, 16, 16), (500000, 64, 16),
            (500000, 16, 4), (500000, 16, 64)]
RETRY = Path("results/batch_20261213_233529_pilot_retry_1386/raw_kmeans.csv")


def medians(path):
    rows = defaultdict(list)
    with path.open(newline="", encoding="utf-8") as handle:
        for row in csv.DictReader(handle):
            key = (row["init"], row["variant"], int(row["threads"]), row["schedule"])
            rows[key].append(row)
    return {key: {name: statistics.median(float(row[name]) for row in values)
                  for name in ("t_assign", "t_update", "t_init", "t_compute", "t_total")}
            for key, values in rows.items()}


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("batch", type=Path)
    args = parser.parse_args()
    pilot = medians(args.batch / "raw_kmeans.csv")
    retry = medians(RETRY)
    output = args.batch / "analysis" / "full_estimate.csv"
    output.parent.mkdir(exist_ok=True)
    total = 0.0
    with output.open("w", newline="", encoding="utf-8") as handle:
        writer = csv.writer(handle)
        writer.writerow(["n", "d", "k", "full_configs", "calls_including_warmup",
                         "estimated_kmeans_seconds", "estimated_kmeans_hours"])
        for n, d, k in DATASETS:
            estimated = 0.0
            configs = 0
            for init in ("random", "kpp"):
                base = pilot[(init, "seq", 1, "static")]
                old_base = retry[(init, "seq", 1, "static")]
                generation = max(0.0, base["t_total"] - base["t_compute"] - base["t_init"])
                configurations = [("seq", 1, "static")]
                configurations += [(variant, threads, schedule)
                                   for variant in ("atomic", "critical", "local")
                                   for threads in (1, 2, 4, 8)
                                   for schedule in ("static", "dynamic")]
                for variant, threads, schedule in configurations:
                    configs += 1
                    if variant == "seq" or threads in (4, 8):
                        measured = pilot[(init, variant, threads, schedule)]
                        assign, update = measured["t_assign"], measured["t_update"]
                    else:
                        old = retry[(init, variant, threads, "static")]
                        assign = base["t_assign"] * old["t_assign"] / old_base["t_assign"]
                        update = base["t_update"] * old["t_update"] / old_base["t_update"]
                        if schedule == "dynamic":
                            for phase, value in (("t_assign", assign), ("t_update", update)):
                                ratios = [pilot[(init, variant, p, "dynamic")][phase] /
                                          pilot[(init, variant, p, "static")][phase]
                                          for p in (4, 8)]
                                if phase == "t_assign":
                                    assign = value * statistics.median(ratios)
                                else:
                                    update = value * statistics.median(ratios)
                    work = n * d * k / (1000000 * 16 * 16)
                    volume = n * d / (1000000 * 16)
                    init_scale = work if init == "kpp" else volume
                    estimated += 6 * (assign * work + update * volume +
                                      base["t_init"] * init_scale + generation * volume)
            writer.writerow([n, d, k, configs, configs * 6, estimated, estimated / 3600])
            total += estimated
        writer.writerow(["TOTAL_KMEANS", "", "", 400, 2400, total, total / 3600])
    print(f"K-means Full planning estimate: {total / 3600:.3f} h (six calls/config, including warm-up)")
    print(output)


if __name__ == "__main__":
    main()
