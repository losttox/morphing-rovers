param(
    [ValidateSet("Release", "Debug")]
    [string]$Configuration = "Release",
    [string]$Generator = "Auto",
    [switch]$SkipEvaluatorTest
)

$ErrorActionPreference = "Stop"
$ProjectRoot = (Resolve-Path (Join-Path $PSScriptRoot "..")).Path
$VenvPython = Join-Path $ProjectRoot ".venv\Scripts\python.exe"

Push-Location $ProjectRoot
try {
    if (-not (Test-Path -LiteralPath $VenvPython)) {
        $Launcher = Get-Command py -ErrorAction SilentlyContinue
        $Python312 = Get-Command python3.12 -ErrorAction SilentlyContinue
        $Python = Get-Command python -ErrorAction SilentlyContinue
        if ($Launcher) {
            & $Launcher.Source -3.12 -m venv .venv
        } elseif ($Python312) {
            & $Python312.Source -m venv .venv
        } elseif ($Python) {
            $InstalledVersion = & $Python.Source -c "import sys; print(f'{sys.version_info.major}.{sys.version_info.minor}')"
            if ($LASTEXITCODE -ne 0 -or $InstalledVersion.Trim() -ne "3.12") {
                throw "Python 3.12 was not found. Install Python 3.12 (with the py launcher) and rerun this script."
            }
            & $Python.Source -m venv .venv
        } else {
            throw "Python 3.12 was not found. Install Python 3.12 (with the py launcher) and rerun this script."
        }
        if ($LASTEXITCODE -ne 0) { throw "Could not create .venv with Python 3.12." }
    }

    $PythonVersion = & $VenvPython -c "import sys; print(f'{sys.version_info.major}.{sys.version_info.minor}')"
    if ($LASTEXITCODE -ne 0 -or $PythonVersion.Trim() -ne "3.12") {
        throw "The existing .venv must use Python 3.12. Recreate it with py -3.12 -m venv .venv, then rerun this script."
    }

    & $VenvPython -m pip install -r requirements.txt
    if ($LASTEXITCODE -ne 0) { throw "Python dependency installation failed." }

    $CMake = Get-Command cmake -ErrorAction SilentlyContinue
    if (-not $CMake) {
        throw "CMake was not found. Install CMake and a C++17 compiler, then rerun this script."
    }

    # Do not inherit CMAKE_GENERATOR from a developer shell: it may name a
    # generator (commonly NMake) whose tools are not installed or on PATH.
    $ChosenGenerator = $Generator
    if ($ChosenGenerator -eq "Auto") {
        $VsWhereCandidates = @(
            (Join-Path ${env:ProgramFiles(x86)} "Microsoft Visual Studio\Installer\vswhere.exe"),
            (Join-Path $env:ProgramFiles "Microsoft Visual Studio\Installer\vswhere.exe")
        ) | Where-Object { $_ -and (Test-Path -LiteralPath $_) }

        $VsVersion = $null
        foreach ($VsWhere in $VsWhereCandidates) {
            $InstalledVersion = & $VsWhere -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationVersion
            if ($LASTEXITCODE -eq 0 -and $InstalledVersion -match '^(\d+)\.') {
                $VsMajor = [int]$Matches[1]
                $CMakeHelp = & $CMake.Source --help
                $VsGeneratorLine = $CMakeHelp | Where-Object { $_ -match "^\s*Visual Studio $VsMajor (\d{4})\s*$" } | Select-Object -First 1
                if ($VsGeneratorLine -match "Visual Studio $VsMajor (\d{4})") {
                    $VsYear = $Matches[1]
                    $VsVersion = "Visual Studio $VsMajor $VsYear"
                    break
                }
            }
        }

        if ($VsVersion) {
            $ChosenGenerator = $VsVersion
        } elseif ((Get-Command ninja -ErrorAction SilentlyContinue) -and
                  ((Get-Command cl -ErrorAction SilentlyContinue) -or
                   (Get-Command g++ -ErrorAction SilentlyContinue) -or
                   (Get-Command clang++ -ErrorAction SilentlyContinue))) {
            $ChosenGenerator = "Ninja"
        } elseif ((Get-Command mingw32-make -ErrorAction SilentlyContinue) -and
                  (Get-Command g++ -ErrorAction SilentlyContinue)) {
            $ChosenGenerator = "MinGW Makefiles"
        } elseif ((Get-Command nmake -ErrorAction SilentlyContinue) -and
                  (Get-Command cl -ErrorAction SilentlyContinue)) {
            $ChosenGenerator = "NMake Makefiles"
        } else {
            throw "No usable Windows C++ toolchain was found. Install Visual Studio Build Tools (C++ workload), or install MSYS2/MinGW-w64 with CMake and mingw32-make, then rerun this script."
        }
    }

    $GeneratorName = switch -Regex ($ChosenGenerator) {
        '^Visual Studio \d+ (\d{4})$' { "vs$($Matches[1])"; break }
        '^Ninja$' { "ninja"; break }
        '^MinGW Makefiles$' { "mingw"; break }
        '^NMake Makefiles$' { "nmake"; break }
        default { ($ChosenGenerator -replace '[^A-Za-z0-9]+', '-').Trim('-').ToLowerInvariant() }
    }
    $BuildDirectory = Join-Path $ProjectRoot "build-$GeneratorName"

    $CMakeArguments = @("-S", ".", "-B", $BuildDirectory, "-G", $ChosenGenerator)
    if ($ChosenGenerator -like "Visual Studio*") {
        $CMakeArguments += @("-A", "x64")
    } else {
        $CMakeArguments += @("-DCMAKE_BUILD_TYPE=$Configuration")
    }
    & $CMake.Source @CMakeArguments
    if ($LASTEXITCODE -ne 0) { throw "CMake configuration failed." }
    & $CMake.Source --build $BuildDirectory --config $Configuration
    if ($LASTEXITCODE -ne 0) { throw "C++ build failed." }
    ctest --test-dir $BuildDirectory -C $Configuration --output-on-failure
    if ($LASTEXITCODE -ne 0) { throw "C++ tests failed." }

    if (-not $SkipEvaluatorTest) {
        & $VenvPython -m unittest discover -s tests -p test_evaluator.py -v
        if ($LASTEXITCODE -ne 0) { throw "Python evaluator tests failed." }
    }

    $MultiConfigBinary = Join-Path $BuildDirectory "$Configuration\morphing_optimizer.exe"
    $SingleConfigBinary = Join-Path $BuildDirectory "morphing_optimizer.exe"
    if (Test-Path -LiteralPath $MultiConfigBinary) {
        Write-Output "Build ready: $MultiConfigBinary"
    } elseif (Test-Path -LiteralPath $SingleConfigBinary) {
        Write-Output "Build ready: $SingleConfigBinary"
    } else {
        Write-Output "Build completed under $ProjectRoot\build"
    }
} finally {
    Pop-Location
}
