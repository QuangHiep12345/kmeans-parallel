"""Validate benchmark CSVs, summarize measurements and export static figures."""

import argparse
import csv
import sys
import warnings
from pathlib import Path

import matplotlib

matplotlib.use("Agg")
import matplotlib.pyplot as plt
import numpy as np
import pandas as pd


K_COLUMNS = "variant init n d k threads schedule chunk seed run iters inertia t_init t_io t_assign t_update t_compute t_total".split()
D_COLUMNS = "variant n threads run time_s result rel_error".split()
K_KEYS = "variant init n d k threads schedule chunk seed".split()
D_KEYS = "variant n threads".split()
K_BASE = "n d k init seed".split()
K_METRICS = "iters inertia t_init t_io t_assign t_update t_compute t_total".split()
D_METRICS = "time_s result rel_error".split()


def warn(message):
    warnings.warn(message, UserWarning, stacklevel=2)


def collect_staged_dot(input_dir):
    paths = sorted((input_dir / "staging").glob("dot_*.csv"))
    if not paths:
        return
    output = input_dir / "raw_dot.csv"
    rows, seen, baselines = [], set(), {}
    for path in paths:
        with path.open(encoding="utf-8", newline="") as stream:
            reader = csv.DictReader(stream)
            if reader.fieldnames != D_COLUMNS:
                raise ValueError(f"Invalid dot schema: {path}")
            for row in reader:
                key = (row["variant"], int(row["n"]), int(row["threads"]), int(row["run"]))
                if row["variant"] == "seq":
                    base = (key[1], key[3])
                    if base in baselines:
                        if row["result"] != baselines[base]:
                            raise ValueError(f"Inconsistent seq result for {base}")
                        continue
                    baselines[base] = row["result"]
                if key in seen:
                    raise ValueError(f"Duplicate dot configuration/run: {key}")
                seen.add(key)
                rows.append(row)
    if output.exists():
        with output.open(encoding="utf-8", newline="") as stream:
            reader = csv.DictReader(stream)
            if reader.fieldnames != D_COLUMNS or list(reader) != rows:
                raise ValueError(
                    "raw_dot.csv differs from staged dot data; existing CSV preserved. "
                    "Use a new batch instead of mixing measurements."
                )
        return
    with output.open("x", encoding="utf-8", newline="") as stream:
        writer = csv.DictWriter(stream, fieldnames=D_COLUMNS)
        writer.writeheader()
        writer.writerows(rows)


def load_csv(path, kind):
    columns, keys = (K_COLUMNS, K_KEYS) if kind == "kmeans" else (D_COLUMNS, D_KEYS)
    frame = pd.read_csv(path, float_precision="round_trip")
    if list(frame.columns) != columns:
        raise ValueError(f"{path}: expected exact columns/order: {','.join(columns)}")
    if frame.empty or frame.isna().any().any():
        raise ValueError(f"{path}: empty data or NaN/missing value")
    text_columns = {"variant", "init", "schedule"}
    for column in columns:
        if column in text_columns:
            continue
        frame[column] = pd.to_numeric(frame[column], errors="raise")
        if not np.isfinite(frame[column].to_numpy(dtype=float)).all():
            raise ValueError(f"{path}: non-finite {column}")
        if column.startswith("t_") or column in {
            "time_s", "inertia", "rel_error", "iters", "n", "d", "k", "threads"
        }:
            if (frame[column] < 0).any():
                raise ValueError(f"{path}: negative {column}")
    integers = [c for c in "n d k threads chunk seed run iters".split() if c in frame]
    for column in integers:
        if (frame[column] % 1 != 0).any():
            raise ValueError(f"{path}: {column} must be integral")
    for column in ("n", "threads", "run"):
        if (frame[column] <= 0).any():
            raise ValueError(f"{path}: {column} must be positive")
    allowed = {"seq", "atomic", "critical", "local", "nosync"} if kind == "kmeans" else {"seq", "reduction", "atomic"}
    if not frame.variant.isin(allowed).all():
        raise ValueError(f"{path}: unknown variant")
    if (frame.loc[frame.variant == "seq", "threads"] != 1).any():
        raise ValueError(f"{path}: seq must have threads=1")
    if kind == "kmeans":
        if not frame.init.isin(["random", "kpp"]).all() or not frame.schedule.isin(["static", "dynamic"]).all():
            raise ValueError(f"{path}: invalid init/schedule")
        if (frame.d <= 0).any() or (frame.k <= 0).any() or (frame.k > frame.n).any():
            raise ValueError(f"{path}: require d,k > 0 and k <= n")
        if (frame.chunk < 0).any() or (frame.seed < 0).any():
            raise ValueError(f"{path}: chunk and seed must be nonnegative")
        seq = frame[frame.variant == "seq"]
        if (seq.schedule != "static").any() or (seq.chunk != 0).any():
            raise ValueError(f"{path}: ambiguous/noncanonical seq baseline: use static, chunk=0")
    if frame.duplicated(keys + ["run"]).any():
        raise ValueError(f"{path}: duplicate configuration/run; possible mixed benchmark batches")
    return frame


def summarize(frame, kind):
    keys, metrics = (K_KEYS, K_METRICS) if kind == "kmeans" else (D_KEYS, D_METRICS)
    time = "t_compute" if kind == "kmeans" else "time_s"
    rows = []
    for values, group in frame.groupby(keys, sort=True):
        row = dict(zip(keys, values))
        row.update(benchmark=kind, runs=len(group))
        if len(group) < 5:
            warn(f"{kind}: fewer than 5 runs: {dict(zip(keys, values))}")
        for metric in metrics:
            series = group[metric]
            q25, q75 = series.quantile([0.25, 0.75])
            for stat, value in {
                "median": series.median(), "min": series.min(), "max": series.max(),
                "q25": q25, "q75": q75, "iqr": q75 - q25,
            }.items():
                row[f"{metric}_{stat}"] = value
        context = dict(zip(keys, values))
        median = row[f"{time}_median"]
        if median > 0 and row[f"{time}_iqr"] / median > 0.05:
            warn(f"{kind}: IQR/median > 5% for {time}: {context}")
        if row[f"{time}_min"] < 0.01:
            warn(f"{kind}: measurement < 10 ms for {time}: {context}")
        if kind == "dot" and row["rel_error_max"] > 1e-9:
            warn(f"dot: rel_error > 1e-9: {context}")
        rows.append(row)
    summary = pd.DataFrame(rows)
    base_keys = K_BASE if kind == "kmeans" else ["n"]
    for _, group in summary.groupby(base_keys, sort=True):
        baseline = group[group.variant == "seq"]
        if len(baseline) != 1:
            raise ValueError(f"{kind}: missing or ambiguous seq baseline for {group[base_keys].iloc[0].to_dict()}")
        reference = baseline.iloc[0]
        for index, row in group.iterrows():
            if row.variant == "nosync":
                warn("nosync retained in summary only; excluded from speedup and figures")
                continue
            if row[f"{time}_min"] <= 0 or reference[f"{time}_min"] <= 0:
                raise ValueError(f"{kind}: zero time; increase workload for meaningful speedup/log plots")
            speedup = reference[f"{time}_median"] / row[f"{time}_median"]
            summary.loc[index, "speedup"] = speedup
            summary.loc[index, "efficiency"] = speedup / row.threads
            if row.variant != "seq" and speedup > row.threads * (1 + 1e-9):
                warn(f"{kind}: speedup > threads (check baseline and dispersion): {row[keys].to_dict()}")
        if kind == "kmeans":
            # So sanh tung run voi seq cung run-id, neu co; con lai dung median seq.
            mask = np.ones(len(frame), dtype=bool)
            for key in base_keys:
                mask &= frame[key].eq(reference[key]).to_numpy()
            raw = frame.loc[mask]
            seq = raw[raw.variant == "seq"].set_index("run")
            for _, row in raw[raw.variant != "seq"].iterrows():
                baseline_row = seq.loc[row.run] if row.run in seq.index else reference
                suffix = "" if row.run in seq.index else "_median"
                if row.iters != baseline_row[f"iters{suffix}"] or not np.isclose(
                    row.inertia, baseline_row[f"inertia{suffix}"], rtol=1e-9, atol=1e-12
                ):
                    warn(f"kmeans: iters/inertia differs from seq: variant={row.variant}, run={row.run}, config={row[base_keys].to_dict()}")
    return summary


def save_figure(fig, directory, name):
    fig.tight_layout()
    fig.savefig(directory / f"{name}.png", dpi=200)
    fig.savefig(directory / f"{name}.pdf")
    plt.close(fig)


def plot_thread_panel(frame, directory, name, title, time, line_keys, log=False):
    fig, axes = plt.subplots(1, 3, figsize=(15, 4.6))
    for values, group in frame.groupby(line_keys, sort=True):
        group = group.sort_values("threads")
        label = ", ".join(f"{key}={value}" for key, value in zip(line_keys, values))
        x = group.threads.to_numpy()
        median = group[f"{time}_median"].to_numpy()
        errors = np.vstack((median - group[f"{time}_min"], group[f"{time}_max"] - median))
        axes[0].errorbar(x, median, yerr=errors, marker="o", capsize=3, label=label)
        axes[1].plot(x, group.speedup, "o-", label=label)
        axes[2].plot(x, group.efficiency, "o-", label=label)
    threads = sorted(frame.threads.unique())
    axes[1].plot(threads, threads, "k--", label="Ideal S(p)=p")
    axes[2].axhline(1, color="black", linestyle="--", label="Ideal E(p)=1")
    for ax, ylabel in zip(axes, [f"{time} (s); median, min-max bars", "Speedup (ratio)", "Efficiency (ratio)"]):
        ax.set_xlabel("Threads (count)")
        ax.set_ylabel(ylabel)
        ax.set_xticks(threads)
        ax.grid(alpha=0.25)
    if log:
        axes[0].set_yscale("log")
    axes[0].legend(fontsize=7)
    axes[1].legend(fontsize=7)
    fig.suptitle(title)
    save_figure(fig, directory, name)


def figures(summary, directory, kind):
    clean = summary[summary.variant != "nosync"]
    base = K_BASE if kind == "kmeans" else ["n"]
    for number, (values, group) in enumerate(clean.groupby(base, sort=True)):
        title = ", ".join(f"{key}={value}" for key, value in zip(base, values if isinstance(values, tuple) else (values,)))
        plot_thread_panel(group, directory, f"{kind}_threads_{number}", title,
                          "t_compute" if kind == "kmeans" else "time_s",
                          ["variant", "schedule", "chunk"] if kind == "kmeans" else ["variant"],
                          log=kind == "dot")
    if kind != "kmeans":
        return
    # Cung variant/thread/chunk de so sanh lich; khong tron co du lieu/seed.
    for number, (values, group) in enumerate(clean[clean.variant != "seq"].groupby(K_BASE + ["threads", "chunk"], sort=True)):
        fig, ax = plt.subplots(figsize=(7, 4.5))
        for schedule, scheduled in group.groupby("schedule"):
            scheduled = scheduled.sort_values("variant")
            med = scheduled.t_compute_median.to_numpy()
            ax.errorbar(scheduled.variant, med,
                        yerr=np.vstack((med - scheduled.t_compute_min, scheduled.t_compute_max - med)),
                        marker="o", capsize=3, label=schedule)
        ax.set(xlabel="Synchronization variant", ylabel="t_compute (s)",
               title=f"{dict(zip(K_BASE + ['threads', 'chunk'], values))}\nMedian; error bars: min-max")
        ax.legend()
        save_figure(fig, directory, f"kmeans_sync_schedule_{number}")
    init_keys = ["n", "d", "k", "seed", "variant", "threads", "schedule", "chunk"]
    for number, (values, group) in enumerate(clean.groupby(init_keys, sort=True)):
        fig, axes = plt.subplots(1, 3, figsize=(12, 4.5))
        group = group.sort_values("init")
        for ax, metric, unit in zip(axes, ["t_compute", "iters", "inertia"], ["s", "iterations", "squared distance"]):
            med = group[f"{metric}_median"].to_numpy()
            ax.errorbar(group.init, med,
                        yerr=np.vstack((med - group[f"{metric}_min"], group[f"{metric}_max"] - med)),
                        marker="o", capsize=3)
            ax.set(xlabel="Initialization", ylabel=f"{metric} ({unit})")
        fig.suptitle(f"{dict(zip(init_keys, values))}\nMedian; error bars: min-max")
        save_figure(fig, directory, f"kmeans_initialization_{number}")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--input-dir", type=Path, required=True)
    parser.add_argument("--output-dir", type=Path, required=True)
    args = parser.parse_args()
    try:
        collect_staged_dot(args.input_dir)
        batches = []
        for kind, filename in [("kmeans", "raw_kmeans.csv"), ("dot", "raw_dot.csv")]:
            path = args.input_dir / filename
            if path.exists():
                batches.append((kind, summarize(load_csv(path, kind), kind)))
        if not batches:
            raise ValueError("input-dir must contain raw_kmeans.csv and/or raw_dot.csv")
        env_path = args.input_dir / "env.txt"
        env = env_path.read_text(encoding="utf-8-sig") if env_path.exists() else ""
        if any(kind == "kmeans" for kind, _ in batches) and not all(token in env for token in ["max_iter", "tol"]):
            warn("record fixed max_iter and tol for this batch in log/env.txt; CSV cannot detect mixed stopping rules")
        if any(kind == "dot" for kind, _ in batches):
            warn("dot CSV has no seed: input-dir must represent one batch with a fixed seed recorded in env.txt")
        args.output_dir.mkdir(parents=True, exist_ok=True)
        figure_dir = args.output_dir / "figures"
        figure_dir.mkdir(exist_ok=True)
        pd.concat([s for _, s in batches], ignore_index=True, sort=False).to_csv(
            args.output_dir / "summary.csv", index=False, encoding="utf-8", float_format="%.17g")
        for kind, summary in batches:
            figures(summary, figure_dir, kind)
        print(f"Wrote {args.output_dir / 'summary.csv'} and figures/")
        return 0
    except (ValueError, OSError, KeyError) as error:
        print(f"Error: {error}", file=sys.stderr)
        return 1


if __name__ == "__main__":
    sys.exit(main())
