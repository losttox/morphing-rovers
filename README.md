# morphing-rovers

# Morphing Rovers project

This repository contains the ESA SpOC2 Morphing Rovers evaluator, its data, and the Python environment requirements used to run the official example.

## Python setup

From this repository root in PowerShell:

```powershell
py -3.12 -m venv .venv
.\.venv\Scripts\python.exe -m pip install -r requirements.txt
Set-Location .\SpOC2
.\..\.venv\Scripts\python.exe -c "import sys; sys.path.insert(0, r'Morphing Rovers'); import morphing_udp as m; x=m.udp.example(); print('variables:', len(x)); print('fitness:', m.udp.fitness(x))"
```

The example chromosome should contain 19,133 variables. Its fitness is evaluated across all 30 official scenarios; lower fitness is better.

The ESA evaluator source is in `SpOC2/Morphing Rovers/morphing_udp.py`. Its default data path is `SpOC2/data/spoc2/morphing`, which is included here for a ready-to-run local setup. The original challenge data also remains under `SpOC2/Morphing Rovers/data`.
