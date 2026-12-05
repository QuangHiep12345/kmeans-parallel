# Tuong thich Windows PowerShell 5.1.
[CmdletBinding()]
param()

$ErrorActionPreference = 'Stop'
$script:Unknown = -join @(
    'kh', [char]0x00F4, 'ng x', [char]0x00E1, 'c ',
    [char]0x0111, [char]0x1ECB, 'nh'
)

function Get-PropertyValue {
    param(
        [Parameter(Mandatory = $false)]$InputObject,
        [Parameter(Mandatory = $true)][string]$Name
    )

    if ($null -eq $InputObject) {
        return $null
    }
    $property = $InputObject.PSObject.Properties[$Name]
    if ($null -eq $property) {
        return $null
    }
    return $property.Value
}

function Format-Value {
    param([Parameter(Mandatory = $false)]$Value)

    if ($null -eq $Value) {
        return $script:Unknown
    }
    $text = [string]$Value
    if ([string]::IsNullOrWhiteSpace($text)) {
        return $script:Unknown
    }
    return $text.Trim()
}

function Invoke-VersionCommand {
    param(
        [Parameter(Mandatory = $true)][string]$Command,
        [Parameter(Mandatory = $true)][string[]]$Arguments
    )

    try {
        $application = Get-Command -Name $Command -CommandType Application `
            -ErrorAction SilentlyContinue | Select-Object -First 1
        if ($null -eq $application) {
            return $script:Unknown
        }

        $commandOutput = & $application.Source @Arguments 2>&1
        if ($LASTEXITCODE -ne 0) {
            return $script:Unknown
        }

        $firstLine = $commandOutput | ForEach-Object { ([string]$_).Trim() } |
            Where-Object { -not [string]::IsNullOrWhiteSpace($_) } |
            Select-Object -First 1
        return Format-Value $firstLine
    } catch {
        return $script:Unknown
    }
}

function Get-CacheDescription {
    param(
        [Parameter(Mandatory = $false)]$Processors,
        [Parameter(Mandatory = $true)][string]$PropertyName
    )

    if ($null -eq $Processors) {
        return $script:Unknown
    }

    $values = @()
    foreach ($processor in @($Processors)) {
        $value = Get-PropertyValue $processor $PropertyName
        if ($null -ne $value -and [uint64]$value -gt 0) {
            $values += ('{0} KiB' -f [uint64]$value)
        }
    }
    if ($values.Count -eq 0) {
        return $script:Unknown
    }
    return ($values -join '; ')
}

function Protect-PersonalText {
    param([Parameter(Mandatory = $false)]$Value)

    $text = Format-Value $Value
    if ($text -eq $script:Unknown) {
        return $text
    }

    if (-not [string]::IsNullOrWhiteSpace($env:USERPROFILE)) {
        $text = [regex]::Replace(
            $text,
            [regex]::Escape($env:USERPROFILE),
            '<USERPROFILE>',
            [System.Text.RegularExpressions.RegexOptions]::IgnoreCase)
    }
    if (-not [string]::IsNullOrWhiteSpace($env:USERNAME)) {
        $text = [regex]::Replace(
            $text,
            [regex]::Escape($env:USERNAME),
            '<USER>',
            [System.Text.RegularExpressions.RegexOptions]::IgnoreCase)
    }
    return $text
}

$repoRoot = Split-Path -Parent $PSScriptRoot
$resultsDirectory = Join-Path $repoRoot 'results'
$outputPath = Join-Path $resultsDirectory 'env.txt'

if (-not (Test-Path -LiteralPath $resultsDirectory -PathType Container)) {
    New-Item -ItemType Directory -Path $resultsDirectory -Force | Out-Null
}

$processors = $null
$computerSystem = $null
$operatingSystem = $null

try {
    $processors = @(Get-CimInstance Win32_Processor -ErrorAction Stop)
} catch {
    $processors = $null
}
try {
    $computerSystem = Get-CimInstance Win32_ComputerSystem -ErrorAction Stop
} catch {
    $computerSystem = $null
}
try {
    $operatingSystem = Get-CimInstance Win32_OperatingSystem -ErrorAction Stop
} catch {
    $operatingSystem = $null
}

$cpuName = $script:Unknown
if ($null -ne $processors) {
    $cpuNames = @($processors | ForEach-Object {
        Format-Value (Get-PropertyValue $_ 'Name')
    } | Where-Object { $_ -ne $script:Unknown } | Select-Object -Unique)
    if ($cpuNames.Count -gt 0) {
        $cpuName = $cpuNames -join '; '
    }
}

$socketCount = Get-PropertyValue $computerSystem 'NumberOfProcessors'
if ($null -eq $socketCount -and $null -ne $processors) {
    $socketCount = @($processors).Count
}

$physicalCores = $null
$logicalCores = Get-PropertyValue $computerSystem 'NumberOfLogicalProcessors'
if ($null -ne $processors) {
    $physicalSum = [uint64]0
    $logicalSum = [uint64]0
    $havePhysical = $false
    $haveLogical = $false
    foreach ($processor in @($processors)) {
        $cores = Get-PropertyValue $processor 'NumberOfCores'
        $logical = Get-PropertyValue $processor 'NumberOfLogicalProcessors'
        if ($null -ne $cores) {
            $physicalSum += [uint64]$cores
            $havePhysical = $true
        }
        if ($null -ne $logical) {
            $logicalSum += [uint64]$logical
            $haveLogical = $true
        }
    }
    if ($havePhysical) {
        $physicalCores = $physicalSum
    }
    if ($null -eq $logicalCores -and $haveLogical) {
        $logicalCores = $logicalSum
    }
}

$ramDescription = $script:Unknown
$ramBytes = Get-PropertyValue $computerSystem 'TotalPhysicalMemory'
if ($null -ne $ramBytes) {
    $ramGiB = [double]$ramBytes / 1GB
    $ramDescription = [string]::Format(
        [System.Globalization.CultureInfo]::InvariantCulture,
        '{0:F2} GiB ({1} bytes)',
        $ramGiB,
        [uint64]$ramBytes)
}

$windowsDescription = $script:Unknown
if ($null -ne $operatingSystem) {
    $windowsParts = @(
        Format-Value (Get-PropertyValue $operatingSystem 'Caption')
        'version ' + (Format-Value (Get-PropertyValue $operatingSystem 'Version'))
        'build ' + (Format-Value (Get-PropertyValue $operatingSystem 'BuildNumber'))
        Format-Value (Get-PropertyValue $operatingSystem 'OSArchitecture')
    )
    $windowsDescription = $windowsParts -join '; '
}

$powerShellEdition = Get-PropertyValue $PSVersionTable 'PSEdition'
if ($null -eq $powerShellEdition) {
    $powerShellEdition = 'Desktop'
}
$powerShellDescription = '{0} ({1})' -f $PSVersionTable.PSVersion.ToString(), $powerShellEdition

$compilerDescription = Invoke-VersionCommand 'g++' @('--version')
if ($compilerDescription -eq $script:Unknown) {
    $compilerDescription = Invoke-VersionCommand 'clang++' @('--version')
}
$cmakeDescription = Invoke-VersionCommand 'cmake' @('--version')
$pythonDescription = Invoke-VersionCommand 'python' @('--version')
if ($pythonDescription -eq $script:Unknown) {
    $pythonDescription = Invoke-VersionCommand 'py' @('--version')
}

$gitCommit = $script:Unknown
$gitState = $script:Unknown
try {
    $gitApplication = Get-Command -Name 'git' -CommandType Application `
        -ErrorAction SilentlyContinue | Select-Object -First 1
    if ($null -ne $gitApplication) {
        $commitOutput = & $gitApplication.Source -C $repoRoot rev-parse HEAD 2>$null
        if ($LASTEXITCODE -eq 0) {
            $gitCommit = Format-Value ($commitOutput | Select-Object -First 1)
        }

        $statusOutput = @(& $gitApplication.Source -C $repoRoot status --porcelain `
            --untracked-files=normal 2>$null)
        if ($LASTEXITCODE -eq 0) {
            if ($statusOutput.Count -eq 0) {
                $gitState = 'clean (no uncommitted changes)'
            } else {
                $gitState = 'has uncommitted changes'
            }
        }
    }
} catch {
    $gitCommit = $script:Unknown
    $gitState = $script:Unknown
}

$isWsl = $false
if (-not [string]::IsNullOrWhiteSpace($env:WSL_INTEROP) -or
    -not [string]::IsNullOrWhiteSpace($env:WSL_DISTRO_NAME)) {
    $isWsl = $true
} elseif (Test-Path -LiteralPath '/proc/version') {
    try {
        $procVersion = [System.IO.File]::ReadAllText('/proc/version')
        if ($procVersion -match '(?i)microsoft|wsl') {
            $isWsl = $true
        }
    } catch {
        $isWsl = $false
    }
}
$wslDescription = if ($isWsl) { 'detected' } else { 'not detected' }

$virtualMachineDescription = $script:Unknown
if ($null -ne $computerSystem) {
    $manufacturer = Format-Value (Get-PropertyValue $computerSystem 'Manufacturer')
    $model = Format-Value (Get-PropertyValue $computerSystem 'Model')
    $hypervisorPresent = Get-PropertyValue $computerSystem 'HypervisorPresent'
    $vmText = $manufacturer + ' ' + $model
    if ($vmText -match '(?i)virtual|vmware|virtualbox|kvm|qemu|xen|parallels') {
        $virtualMachineDescription = 'virtual-machine indicators detected'
    } elseif ($hypervisorPresent -eq $true) {
        $virtualMachineDescription = 'hypervisor detected; virtual machine not confirmed'
    } else {
        $virtualMachineDescription = 'not detected'
    }
}

$now = [DateTimeOffset]::Now
$timeZone = [TimeZoneInfo]::Local
$lines = New-Object 'System.Collections.Generic.List[string]'
$lines.Add('# Benchmark environment')
$lines.Add('')
$lines.Add('Timestamp: ' + $now.ToString('o', [System.Globalization.CultureInfo]::InvariantCulture))
$lines.Add('Time zone: ' + (Format-Value $timeZone.Id) + ' (UTC offset ' + $now.Offset.ToString() + ')')
$lines.Add('')
$lines.Add('## Hardware and operating system')
$lines.Add('CPU: ' + $cpuName)
$lines.Add('Sockets: ' + (Format-Value $socketCount))
$lines.Add('Physical cores: ' + (Format-Value $physicalCores))
$lines.Add('Logical processors: ' + (Format-Value $logicalCores))
$lines.Add('L2 cache (per CPU from Win32_Processor): ' + (Get-CacheDescription $processors 'L2CacheSize'))
$lines.Add('L3 cache (per CPU from Win32_Processor): ' + (Get-CacheDescription $processors 'L3CacheSize'))
$lines.Add('Total RAM: ' + $ramDescription)
$lines.Add('Windows: ' + $windowsDescription)
$lines.Add('WSL: ' + $wslDescription)
$lines.Add('Virtual machine: ' + $virtualMachineDescription)
$lines.Add('')
$lines.Add('## Tools')
$lines.Add('PowerShell: ' + $powerShellDescription)
$lines.Add('Compiler: ' + $compilerDescription)
$lines.Add('CMake: ' + $cmakeDescription)
$lines.Add('Python: ' + $pythonDescription)
$lines.Add('C++ standard: C++17')
$lines.Add('Project compile flags (MinGW/GCC Release): -O3 -fopenmp -Wall -Wextra')
$lines.Add('Fast math: -ffast-math is not used')
$lines.Add('')
$lines.Add('## OpenMP')
$ompVariables = @(Get-ChildItem Env: | Where-Object { $_.Name -like 'OMP_*' } |
    Sort-Object Name)
if ($ompVariables.Count -eq 0) {
    $lines.Add('OMP_*: not set')
} else {
    foreach ($variable in $ompVariables) {
        $lines.Add($variable.Name + '=' + (Protect-PersonalText $variable.Value))
    }
}
$lines.Add('')
$lines.Add('## Git')
$lines.Add('Commit: ' + $gitCommit)
$lines.Add('Working tree: ' + $gitState)

$text = [string]::Join([Environment]::NewLine, $lines) + [Environment]::NewLine
$utf8WithoutBom = New-Object System.Text.UTF8Encoding($false)
[System.IO.File]::WriteAllText($outputPath, $text, $utf8WithoutBom)

Write-Host 'Wrote results/env.txt (UTF-8).'
