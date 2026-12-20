#!/usr/bin/env bash
# One bounded retry of flagged Quick groups; no Full execution.
set -Eeuo pipefail
mode=pilot_retry
dry_run=0
(( $# == 0 )) || { printf 'This retry recipe takes no arguments\n' >&2; exit 1; }

script_dir=$(CDPATH= cd -- "$(dirname -- "${BASH_SOURCE[0]}")" && pwd -P)
repo_root=$(CDPATH= cd -- "$script_dir/.." && pwd -P)
script_dir="$repo_root/scripts"
repeats=5
seed=42
tol=-1
chunk=0
variants=(atomic critical local)
inits=(random kpp)
if [[ "$mode" == pilot_retry ]]; then
    datasets=('100000 16 16')
    threads=(1 2)
    schedules=(static)
    dot_sizes=(100000000)
    max_iter=100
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

k_configs=$(( ${#datasets[@]} * ${#inits[@]} * (1 + ${#variants[@]} * ${#threads[@]} * ${#schedules[@]}) ))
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
    cp -- "${BASH_SOURCE[0]}" "$batch/run_recipe.sh"
fi

run cmake -S "$repo_root" -B "$build" -G Ninja \
    -DCMAKE_BUILD_TYPE=Release -DBUILD_TESTING=ON -DBUILD_KMEANS_APP=ON -DBUILD_DOT_BENCH=ON
run cmake --build "$build" --config Release --parallel 2
run ctest --test-dir "$build" -C Release --output-on-failure --no-tests=error
run bash "$script_dir/env_info.sh" --out "$batch/env.txt"
run powershell.exe -NoProfile -NonInteractive -Command '$ErrorActionPreference="Stop"; $os=Get-CimInstance Win32_OperatingSystem; "Start free physical RAM (KiB): " + $os.FreePhysicalMemory; $cpu=Get-CimInstance Win32_Processor; "Start CPU load percent: " + (($cpu | Measure-Object LoadPercentage -Average).Average); $b=Get-CimInstance Win32_Battery; if ($b) { $b | ForEach-Object { "BatteryStatus raw: " + $_.BatteryStatus; "Battery remaining percent: " + $_.EstimatedChargeRemaining } } else { "Battery: unknown" }'

if (( ! dry_run )); then
    printf '\nBenchmark: mode=%s; repeats=%s; seed=%s; max_iter=%s; tol=%s; chunk=%s\n' \
        "$mode" "$repeats" "$seed" "$max_iter" "$tol" "$chunk" >> "$batch/env.txt"
    printf 'Declared build settings: cmake Release; C++17; -O3 -fopenmp -Wall -Wextra; OMP_DYNAMIC=FALSE (not extracted from binary)\n' >> "$batch/env.txt"
    printf 'Dot baseline: first staged file per (n,run); repeated seq rows retained in staging only.\n' >> "$batch/env.txt"
    printf 'Retry of batch_20261213_230612_quick_476: K-means n=100000,d=16,k=16, max_iter 10->100; dot size 10000000->100000000. Not Full.\n' >> "$batch/env.txt"
    printf 'No power/affinity/background-service changes by agent; battery/free-RAM/CPU-load sample in run.log. Temperature and sustained frequency not measured; background interference unknown.\n' >> "$batch/env.txt"
    # Relative ASCII output paths also work with dot_bench narrow Windows argv.
    cd -- "$batch"
else
    printf '  cd %q\n' "$batch"
fi

# Round 0 is separate process-level warm-up and never enters official CSVs.
# dot_bench also warms each variant internally before its measured call.
for (( round=0; round<=repeats; round++ )); do
    run_id=$round
    k_out=raw_kmeans.csv
    if (( round == 0 )); then run_id=1; k_out=warmup/kmeans.csv; fi
    for dataset in "${datasets[@]}"; do
        read -r n d k <<< "$dataset"
        for init in "${inits[@]}"; do
            common=(--n "$n" --d "$d" --k "$k" --init "$init" --seed "$seed"
                    --max-iter "$max_iter" --tol "$tol" --run-id "$run_id" --out "$k_out")
            run "$kmeans" "${common[@]}" --variant seq --threads 1 --schedule static --chunk 0
            for variant in "${variants[@]}"; do
                for p in "${threads[@]}"; do
                    for schedule in "${schedules[@]}"; do
                        run "$kmeans" "${common[@]}" --variant "$variant" --threads "$p" \
                            --schedule "$schedule" --chunk "$chunk"
                    done
                done
            done
        done
    done
    for n in "${dot_sizes[@]}"; do
        for p in "${threads[@]}"; do
            dot_out="staging/dot_${n}_${p}.csv"
            if (( round == 0 )); then dot_out="warmup/dot_${n}_${p}.csv"; fi
            run "$dot" --size "$n" --threads "$p" --seed "$seed" --run-id "$run_id" --out "$dot_out"
        done
    done
done
run powershell.exe -NoProfile -NonInteractive -Command '$ErrorActionPreference="Stop"; $os=Get-CimInstance Win32_OperatingSystem; "End free physical RAM (KiB): " + $os.FreePhysicalMemory; $cpu=Get-CimInstance Win32_Processor; "End CPU load percent: " + (($cpu | Measure-Object LoadPercentage -Average).Average)'
run "$python_bin" "$script_dir/plot.py" --input-dir "$batch" --output-dir "$batch/analysis"
if (( dry_run )); then
    printf 'Dry-run complete; no files created.\n'
else
    printf 'Completed: %s\n' "$batch" | tee -a "$log"
fi
