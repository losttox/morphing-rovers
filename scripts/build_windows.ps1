param(
    [ValidateSet("Release", "Debug")]
    [string]$Configuration = "Release",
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

    if (-not (Get-Command cmake -ErrorAction SilentlyContinue)) {
        throw "CMake was not found. Install CMake and a C++17 compiler, then rerun this script."
    }

    cmake -S . -B build -DCMAKE_BUILD_TYPE=$Configuration
    if ($LASTEXITCODE -ne 0) { throw "CMake configuration failed." }
    cmake --build build --config $Configuration
    if ($LASTEXITCODE -ne 0) { throw "C++ build failed." }
    ctest --test-dir build -C $Configuration --output-on-failure
    if ($LASTEXITCODE -ne 0) { throw "C++ tests failed." }

    if (-not $SkipEvaluatorTest) {
        & $VenvPython -m unittest discover -s tests -p test_evaluator.py -v
        if ($LASTEXITCODE -ne 0) { throw "Python evaluator tests failed." }
    }

    $MultiConfigBinary = Join-Path $ProjectRoot "build\$Configuration\morphing_optimizer.exe"
    $SingleConfigBinary = Join-Path $ProjectRoot "build\morphing_optimizer.exe"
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
