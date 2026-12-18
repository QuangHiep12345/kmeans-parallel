"""Compare actual C++ implementations with sklearn using identical fixed centers."""

import argparse
import os
from pathlib import Path
import subprocess
import sys

# Set before importing BLAS/OpenMP consumers; only this process and children.
os.environ["OMP_NUM_THREADS"] = "1"
os.environ["OMP_DYNAMIC"] = "FALSE"


def fixtures(np):
    yield "hand_1d", np.array([[0.], [2.], [10.], [12.]]), np.array([[0.], [10.]])
    yield "hand_2d", np.array([[0., 0.], [0., 2.], [4., 0.], [4., 2.]]), np.array([[0., 0.], [4., 0.]])
    for seed, d in [(42, 2), (2026, 16)]:
        rng = np.random.default_rng(seed)
        centers = np.repeat(np.array([[-10.], [0.], [10.]]), d, axis=1)
        data = np.vstack([rng.normal(center, .5, size=(60, d)) for center in centers])
        # Perturbed fixed centers, independent of each implementation RNG.
        initial = centers + rng.normal(0, .2, size=centers.shape)
        yield f"blobs_seed{seed}_d{d}", data, initial


def compare(np, assignment, model, data, output, max_iter):
    lines = output.strip().splitlines()
    if len(lines) != 3:
        raise ValueError("runner must output exactly three lines")
    header = lines[0].split()
    inertia, iters = float(header[0]), int(header[1])
    labels = np.array([int(x) for x in lines[1].split()])
    centers = np.array([float(x) for x in lines[2].split()]).reshape(model.cluster_centers_.shape)
    if labels.shape != (len(data),) or not np.isfinite(centers).all() or not np.isfinite(inertia):
        raise ValueError("invalid/non-finite C++ result")
    k = len(centers)
    if (labels < 0).any() or (labels >= k).any() or iters != max_iter:
        raise ValueError("invalid labels or fixed iteration count")
    # Require a stationary solution, not just a coincidentally similar inertia.
    distances = ((data[:, None, :] - centers[None, :, :]) ** 2).sum(axis=2)
    np.testing.assert_array_equal(labels, distances.argmin(axis=1))
    np.testing.assert_allclose(inertia, distances[np.arange(len(data)), labels].sum(), rtol=1e-9, atol=1e-12)
    for c in range(k):
        if not np.any(labels == c):
            raise ValueError("external-reference fixture unexpectedly has an empty cluster")
        np.testing.assert_allclose(centers[c], data[labels == c].mean(axis=0), rtol=1e-9, atol=1e-12)
    costs = ((centers[:, None, :] - model.cluster_centers_[None, :, :]) ** 2).sum(axis=2)
    rows, cols = assignment(costs)
    mapping = np.empty(k, dtype=int)
    mapping[rows] = cols
    np.testing.assert_array_equal(mapping[labels], model.labels_)
    np.testing.assert_allclose(centers[rows], model.cluster_centers_[cols], rtol=1e-9, atol=1e-12)
    np.testing.assert_allclose(inertia, model.inertia_, rtol=1e-9, atol=1e-12)
    relative_error = abs(inertia - model.inertia_) / max(abs(model.inertia_), 1e-300)
    return iters, relative_error


def main():
    root = Path(__file__).resolve().parents[1]
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--exe", type=Path, default=root / "build" / ("sklearn_runner.exe" if os.name == "nt" else "sklearn_runner"))
    parser.add_argument("--threads", nargs="+", type=int, default=[1, 2, 4, 8])
    args = parser.parse_args()
    if not args.exe.is_file():
        parser.error("runner missing; build target sklearn_runner or pass --exe PATH")
    if any(p <= 0 for p in args.threads) or len(set(args.threads)) != len(args.threads):
        parser.error("--threads must contain distinct positive integers")
    try:
        import numpy as np
        import sklearn
        from sklearn.cluster import KMeans
        from scipy.optimize import linear_sum_assignment
        from threadpoolctl import threadpool_limits
    except ImportError as error:
        print(f"Missing dependency: {error}; install numpy scipy scikit-learn", file=sys.stderr)
        return 2
    max_iter = 100
    failures = total = 0
    print(f"numpy={np.__version__}, sklearn={sklearn.__version__}; rtol=1e-9, atol=1e-12")
    print("Same arrays and initial centers; iteration counts need not match sklearn.")
    configurations = [("seq", 1)] + [(v, p) for v in ["atomic", "critical", "local"] for p in args.threads]
    for name, data, initial in fixtures(np):
        with threadpool_limits(limits=1):
            model = KMeans(n_clusters=len(initial), init=initial.copy(), n_init=1,
                           algorithm="lloyd", tol=0.0, max_iter=max_iter, random_state=42).fit(data)
        if model.n_iter_ >= max_iter:
            print(f"FAIL {name}: reference reached iteration limit", file=sys.stderr)
            failures += 1
            continue
        payload = f"{len(data)} {data.shape[1]} {len(initial)} {max_iter}\n"
        payload += " ".join(format(x, ".17g") for x in data.ravel()) + "\n"
        payload += " ".join(format(x, ".17g") for x in initial.ravel()) + "\n"
        for variant, threads in configurations:
            total += 1
            label = f"{name} {variant} threads={threads}"
            try:
                process = subprocess.run([str(args.exe.resolve()), variant, str(threads)],
                                         input=payload, text=True, capture_output=True,
                                         timeout=60, check=True)
                iters, error = compare(np, linear_sum_assignment, model, data, process.stdout, max_iter)
                print(f"PASS {label}: inertia={model.inertia_:.17g}, rel_error={error:.3g}, iters_cpp={iters}, iters_sklearn={model.n_iter_}")
            except (ValueError, AssertionError, subprocess.SubprocessError) as error:
                failures += 1
                print(f"FAIL {label}: {error}", file=sys.stderr)
                if isinstance(error, subprocess.CalledProcessError):
                    print(error.stderr, file=sys.stderr)
    print(f"comparisons={total}; failures={failures}")
    return 1 if failures else 0


if __name__ == "__main__":
    sys.exit(main())
