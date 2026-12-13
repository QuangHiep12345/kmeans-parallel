#!/usr/bin/env bash
# MSYS2 Bash; output is UTF-8. Existing benchmark metadata is never replaced.
set -u
set -o pipefail

unknown='không xác định'
script_dir=$(CDPATH= cd -- "$(dirname -- "${BASH_SOURCE[0]}")" && pwd -P) || exit 1
repo_root=$(CDPATH= cd -- "$script_dir/.." && pwd -P) || exit 1
output="$repo_root/results/env.txt"
if (( $# )); then
    if [[ $# -ne 2 || "$1" != --out || -z "$2" ]]; then
        printf '%s\n' 'Usage: env_info.sh [--out PATH]' >&2
        exit 1
    fi
    output=$2
fi

if [[ -e "$output" || -L "$output" ]]; then
    printf '%s\n' 'Refusing to overwrite existing environment file; archive the batch first.' >&2
    exit 2
fi
mkdir -p -- "$(dirname -- "$output")" || exit 1

# Return only a version number, never a tool path, banner or diagnostic.
version() {
    local banner value
    if ! banner=$("$@" 2>/dev/null); then
        printf '%s' "$unknown"
        return
    fi
    if [[ "$banner" =~ ([0-9]+\.[0-9]+(\.[0-9]+)?) ]]; then
        value=${BASH_REMATCH[1]}
        printf '%s' "$value"
    else
        printf '%s' "$unknown"
    fi
}

hardware() {
    local details
    # ASCII PowerShell source works with Windows PowerShell 5.1 too.
    # Select individual properties only; never serialize entire CIM instances.
    if details=$(powershell.exe -NoLogo -NoProfile -NonInteractive -Command '
        $ErrorActionPreference = "Stop"
        [Console]::OutputEncoding = New-Object System.Text.UTF8Encoding($false)
        $unknown = -join @("kh",[char]0x00f4,"ng x",[char]0x00e1,"c ",[char]0x0111,[char]0x1ecb,"nh")
        function Value($x) {
            if ($null -eq $x -or [string]::IsNullOrWhiteSpace([string]$x)) { return $unknown }
            $text = [string]$x
            foreach ($private in @($env:USERPROFILE, $env:USERNAME)) {
                if (-not [string]::IsNullOrWhiteSpace($private)) {
                    $text = [regex]::Replace($text, [regex]::Escape($private), "<redacted>", "IgnoreCase")
                }
            }
            return ($text -replace "[\r\n]", " ")
        }
        $cpu = $null; $cs = $null; $os = $null
        try { $cpu = @(Get-CimInstance Win32_Processor) } catch {}
        try { $cs = Get-CimInstance Win32_ComputerSystem } catch {}
        try { $os = Get-CimInstance Win32_OperatingSystem } catch {}
        "CPU: " + (Value (($cpu | ForEach-Object { $_.Name }) -join "; "))
        "Sockets: " + (Value $cs.NumberOfProcessors)
        $cores = $null
        if ($cpu -and @($cpu | Where-Object { $null -eq $_.NumberOfCores }).Count -eq 0) {
            $cores = ($cpu | Measure-Object NumberOfCores -Sum).Sum
        }
        "Physical cores: " + (Value $cores)
        "Logical processors: " + (Value $cs.NumberOfLogicalProcessors)
        foreach ($level in @("L2CacheSize", "L3CacheSize")) {
            $cache = @($cpu | ForEach-Object { if ($_."$level" -gt 0) { [string]$_."$level" + " KiB" } })
            $level + " (per socket): " + (Value ($cache -join "; "))
        }
        "RAM (bytes): " + (Value $cs.TotalPhysicalMemory)
        "Windows: " + (Value $os.Caption)
        "Windows version: " + (Value $os.Version)
        "Windows build: " + (Value $os.BuildNumber)
        "Windows architecture: " + (Value $os.OSArchitecture)
        "PowerShell: " + (Value $PSVersionTable.PSVersion)
        $vm = $unknown
        if ($cs) {
            if (($cs.Manufacturer + " " + $cs.Model) -match "(?i)virtual|vmware|kvm|qemu|xen|parallels") {
                $vm = "virtual-machine indicators detected"
            } elseif ($cs.HypervisorPresent) {
                $vm = "hypervisor detected; virtual machine not confirmed"
            } else { $vm = "not detected" }
        }
        "Virtual machine: " + $vm
    ' 2>/dev/null) && [[ -n "$details" ]]; then
        printf '%s\n' "$details" | tr -d '\r'
    else
        local field
        for field in CPU Sockets 'Physical cores' 'Logical processors' \
            'L2CacheSize (per socket)' 'L3CacheSize (per socket)' 'RAM (bytes)' \
            Windows 'Windows version' 'Windows build' 'Windows architecture' PowerShell 'Virtual machine'; do
            printf '%s: %s\n' "$field" "$unknown"
        done
    fi
}

report() {
    local timestamp commit status name value found=0
    printf '%s\n' '# Benchmark environment (MSYS2 Bash)'
    timestamp=$(date '+%Y-%m-%dT%H:%M:%S%:z (%Z)' 2>/dev/null) || timestamp=$unknown
    printf 'Timestamp and time zone: %s\n\n' "$timestamp"
    hardware
    if [[ -n "${WSL_INTEROP:-}${WSL_DISTRO_NAME:-}" ]]; then
        printf 'WSL: detected\n'
    else
        printf 'WSL: not detected\n'
    fi
    printf '\nCompiler (g++): %s\n' "$(version g++ -dumpfullversion -dumpversion)"
    printf 'CMake: %s\n' "$(version cmake --version)"
    printf 'Python: %s\n' "$(version "${PYTHON:-python}" --version)"
    local package
    for package in numpy pandas matplotlib scikit-learn; do
        printf '%s: %s\n' "$package" "$(version "${PYTHON:-python}" -c \
            'import importlib.metadata, sys; print(importlib.metadata.version(sys.argv[1]))' "$package")"
    done
    printf '%s\n' 'Project build flags (declared, not verified from binary): -std=c++17 -O3 -fopenmp -Wall -Wextra'
    printf '%s\n' 'Actual build flags: không xác định (record the build command in batch log)'
    printf '\n%s\n' '## OpenMP environment'
    # compgen enumerates names only. No unrelated environment values are printed.
    while IFS= read -r name; do
        [[ "$name" == OMP_* ]] || continue
        value=${!name}
        # Avoid leaking identities/addresses even through a custom OMP_* value.
        if [[ "$value" == *$'\n'* || "$value" == *$'\r'* ||
              "$value" == *'/'* || "$value" == *'\'* || "$value" == *'@'* ||
              "$value" =~ [0-9]+\.[0-9]+\.[0-9]+\.[0-9]+ ||
              ( -n "${USERNAME:-}" && "$value" == *"$USERNAME"* ) ||
              ( -n "${USER:-}" && "$value" == *"$USER"* ) ||
              "$value" =~ ([[:xdigit:]]{0,4}:){2,} ]]; then
            value='<redacted>'
        fi
        printf '%s=%s\n' "$name" "$value"
        found=1
    done < <(compgen -e | LC_ALL=C sort)
    (( found )) || printf '%s\n' 'OMP_*: not set'
    commit=$(git -C "$repo_root" rev-parse --verify HEAD 2>/dev/null) || commit=$unknown
    [[ "$commit" =~ ^[0-9a-fA-F]{40,64}$ ]] || commit=$unknown
    if status=$(git -C "$repo_root" status --porcelain --untracked-files=normal 2>/dev/null); then
        if [[ -z "$status" ]]; then status='clean'; else status='has uncommitted changes'; fi
    else
        status=$unknown
    fi
    printf '\nCommit: %s\nWorking tree: %s\n' "$commit" "$status"
}

text=$(report) || exit 1
# noclobber also protects against another invocation creating env.txt meanwhile.
if ! (set -o noclobber; printf '%s\n' "$text" > "$output") 2>/dev/null; then
    printf '%s\n' 'Cannot create environment file; existing file preserved.' >&2
    exit 2
fi
printf '%s\n' 'Wrote environment metadata (UTF-8).'
