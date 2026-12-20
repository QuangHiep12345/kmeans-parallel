#!/usr/bin/env bash
# Run from MSYS2 MinGW64 Bash. No eval; each command uses an argument array.
set -Eeuo pipefail

mode=quick
dry_run=0
while (( $# )); do
    case "$1" in
        --mode)
            (( $# >= 2 )) || { printf 'Missing --mode value\n' >&2; exit 1; }
            mode=$2; shift 2 ;;
        --dry-run) dry_run=1; shift ;;
        --help) printf 'Usage: run_bench.sh [--mode quick|focused|full] [--dry-run]\n'; exit 0 ;;
        *) printf 'Unknown argument: %s\n' "$1" >&2; exit 1 ;;
    esac
done
[[ "$mode" == quick || "$mode" == focused || "$mode" == full ]] || { printf 'Invalid mode: %s\n' "$mode" >&2; exit 1; }

script_dir=$(CDPATH= cd -- "$(dirname -- "${BASH_SOURCE[0]}")" && pwd -P)
repo_root=$(CDPATH= cd -- "$script_dir/.." && pwd -P)
repeats=5
seed=42
tol=-1
chunk=0
variants=(atomic critical local)
inits=(random kpp)
if [[ "$mode" == quick ]]; then
    datasets=('100000 16 16')
    threads=(1 2)
    schedules=(static)
    dot_sizes=(10000000)
    max_iter=10
elif [[ "$mode" == focused ]]; then
    # Each factor is varied on a fixed reference configuration. No dot run is
    # specified for this K-means-only slide experiment.
    n_datasets=('100000 16 16' '1000000 16 16' '10000000 16 16')
    sweep_datasets=('500000 4 16' '500000 16 16' '500000 64 16'
                    '500000 16 4' '500000 16 64')
    threads=(1 2 4 8)
    dot_sizes=()
    max_iter=10
else
    # Unique tuples; (500000,16,16) shared by both sweeps appears once.
    datasets=('100000 16 16' '1000000 16 16' '10000000 16 16'
              '500000 4 16' '500000 16 16' '500000 64 16'
              '500000 16 4' '500000 16 64')
    threads=(1 2 4 8)
    schedules=(static dynamic)
    dot_sizes=(1000000 10000000)
    max_iter=100
fi

batch="$repo_root/results/batch_$(date '+%Y%m%d_%H%M%S')_${mode}_$$"
build="$repo_root/build-bench-ninja"
log="$batch/run.log"
kmeans="$build/kmeans.exe"
dot="$build/dot_bench.exe"
python_bin=${PYTHON:-python}
export OMP_DYNAMIC=FALSE

print_command() { printf '  '; printf '%q ' "$@"; printf '\n'; }
run() {
    if (( dry_run )); then print_command "$@"; return; fi
    print_command "$@" | tee -a "$log"
    local rc
    if "$@" 2>&1 | tee -a "$log"; then return; else rc=$?; fi
    { printf 'FAILED (exit %s):\n' "$rc"; print_command "$@"; } | tee -a "$log" >&2
    exit "$rc"
}

if [[ "$mode" == focused ]]; then
    # n sweep: 3 x (seq + local at 1/2/4/8)
    # d/k sweeps: 5 x (seq + local at 8)
    # synchronization/schedule: 5 extra variants at n=1M
    # initialization: random seq + local at 8
    k_configs=$(( ${#n_datasets[@]} * (1 + ${#threads[@]}) +
                 ${#sweep_datasets[@]} * 2 + 5 + 2 ))
else
    k_configs=$(( ${#datasets[@]} * ${#inits[@]} * (1 + ${#variants[@]} * ${#threads[@]} * ${#schedules[@]}) ))
fi
dot_configs=$(( ${#dot_sizes[@]} * (1 + 2 * ${#threads[@]}) ))
printf 'Mode=%s; repeats=%s; seed=%s; max_iter=%s; tol=%s\n' "$mode" "$repeats" "$seed" "$max_iter" "$tol"
printf 'K-means: %s configurations, %s measured calls + %s warm-up calls\n' "$k_configs" "$((k_configs * repeats))" "$k_configs"
printf 'Dot: %s final configurations; %s measured process calls (3 variants/call)\n' "$dot_configs" "$(( ${#dot_sizes[@]} * ${#threads[@]} * repeats ))"
printf 'Batch: %s\n' "$batch"

if (( ! dry_run )); then
    for tool in cmake ctest g++ ninja bash git powershell.exe tee; do
        command -v "$tool" >/dev/null || { printf 'Missing tool: %s (use MSYS2 MinGW64 shell)\n' "$tool" >&2; exit 1; }
    done
    command -v "$python_bin" >/dev/null || { printf 'Missing Python: %s\n' "$python_bin" >&2; exit 1; }
    if ! "$python_bin" -c 'import pandas, numpy, matplotlib'; then
        printf 'FAILED dependency check. Install pandas numpy matplotlib into this Python, or set PYTHON to an existing interpreter.\n' >&2
        exit 1
    fi
    mkdir -- "$batch"
    mkdir -- "$batch/staging" "$batch/warmup"
fi

run cmake -S "$repo_root" -B "$build" -G Ninja \
    -DCMAKE_BUILD_TYPE=Release -DBUILD_TESTING=ON -DBUILD_KMEANS_APP=ON -DBUILD_DOT_BENCH=ON
run cmake --build "$build" --config Release --parallel 2
run ctest --test-dir "$build" -C Release --output-on-failure --no-tests=error
if [[ "$mode" == focused && "$dry_run" == 0 ]]; then
    cp -- "$script_dir/run_bench.sh" "$batch/run_recipe.sh"
    cp -- "$build/compile_commands.json" "$batch/compile_commands.json"
    sha256sum -- "$kmeans" > "$batch/kmeans_exe_sha256.txt"
fi
run bash "$script_dir/env_info.sh" --out "$batch/env.txt"
if (( ! dry_run )); then
    printf '\nBenchmark: mode=%s; repeats=%s; seed=%s; max_iter=%s; tol=%s; chunk=%s\n' \
        "$mode" "$repeats" "$seed" "$max_iter" "$tol" "$chunk" >> "$batch/env.txt"
    printf 'Declared build settings: cmake Release; C++17; -O3 -fopenmp -Wall -Wextra; OMP_DYNAMIC=FALSE (not extracted from binary)\n' >> "$batch/env.txt"
    if [[ "$mode" == focused ]]; then
        printf 'Focused K-means matrix: n sweep at d=k=16, kpp, seq/local threads=1,2,4,8, static; d/k sweeps at n=500000, kpp, seq/local threads=8, static; synchronization at n=1000000,d=k=16,kpp, threads=8, atomic/critical static/dynamic and local dynamic; random seq/local threads=8, static at n=1000000,d=k=16. No dot measurements.\n' >> "$batch/env.txt"
    else
        printf 'Dot baseline: first staged file per (n,run); repeated seq rows retained in staging only.\n' >> "$batch/env.txt"
    fi
    # Relative ASCII output paths also work with dot_bench narrow Windows argv.
    cd -- "$batch"
else
    printf '  cd %q\n' "$batch"
fi

# Round 0 is separate process-level warm-up and never enters official CSVs.
# dot_bench also warms each variant internally before its measured call.
run_kmeans() {
    local n=$1 d=$2 k=$3 init=$4 variant=$5 threads=$6 schedule=$7
    run "$kmeans" --n "$n" --d "$d" --k "$k" --init "$init" --seed "$seed" \
        --max-iter "$max_iter" --tol "$tol" --run-id "$run_id" --out "$k_out" \
        --variant "$variant" --threads "$threads" --schedule "$schedule" --chunk "$chunk"
}

for (( round=0; round<=repeats; round++ )); do
    run_id=$round
    k_out=raw_kmeans.csv
    if (( round == 0 )); then run_id=1; k_out=warmup/kmeans.csv; fi
    if [[ "$mode" == focused ]]; then
        for dataset in "${n_datasets[@]}"; do
            read -r n d k <<< "$dataset"
            run_kmeans "$n" "$d" "$k" kpp seq 1 static
            for p in "${threads[@]}"; do
                run_kmeans "$n" "$d" "$k" kpp local "$p" static
            done
        done
        for dataset in "${sweep_datasets[@]}"; do
            read -r n d k <<< "$dataset"
            run_kmeans "$n" "$d" "$k" kpp seq 1 static
            run_kmeans "$n" "$d" "$k" kpp local 8 static
        done
        for variant in atomic critical; do
            for schedule in static dynamic; do
                run_kmeans 1000000 16 16 kpp "$variant" 8 "$schedule"
            done
        done
        run_kmeans 1000000 16 16 kpp local 8 dynamic
        run_kmeans 1000000 16 16 random seq 1 static
        run_kmeans 1000000 16 16 random local 8 static
    else
        for dataset in "${datasets[@]}"; do
            read -r n d k <<< "$dataset"
            for init in "${inits[@]}"; do
                run_kmeans "$n" "$d" "$k" "$init" seq 1 static
                for variant in "${variants[@]}"; do
                    for p in "${threads[@]}"; do
                        for schedule in "${schedules[@]}"; do
                            run_kmeans "$n" "$d" "$k" "$init" "$variant" "$p" "$schedule"
                        done
                    done
                done
            done
        done
    fi
    for n in "${dot_sizes[@]}"; do
        for p in "${threads[@]}"; do
            dot_out="staging/dot_${n}_${p}.csv"
            if (( round == 0 )); then dot_out="warmup/dot_${n}_${p}.csv"; fi
            run "$dot" --size "$n" --threads "$p" --seed "$seed" --run-id "$run_id" --out "$dot_out"
        done
    done
done
run "$python_bin" "$script_dir/plot.py" --input-dir "$batch" --output-dir "$batch/analysis"
if (( dry_run )); then
    printf 'Dry-run complete; no files created.\n'
else
    printf 'Completed: %s\n' "$batch" | tee -a "$log"
fi
