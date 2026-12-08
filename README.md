# morphing-rovers

# Morphing Rover DAA Project

A university Design and Analysis of Algorithms project using the ESA SPoC2
Morphing Rovers evaluator. The optimizer is implemented in C++17; Python loads
and calls ESA's original NumPy/PyTorch evaluator. The evaluator and its source
data under `SpOC2/` are kept unchanged.

The verified official example contains **19,133 variables** and has fitness
**7.984453201293945** across all 30 scenarios. Lower fitness is better. The
current optimizer compares two algorithms: uniform Random Search and a
blockwise antithetic Evolution Strategy.

## Project layout

- `SpOC2/`: original ESA source and challenge data, including the evaluator's
  expected `SpOC2/data/spoc2/morphing` data path.
- `src/`: C++ chromosome model, seeded random generator, search algorithms,
  evaluator client, logging, and timing.
- `evaluator/`: persistent Python bridge to the official UDP.
- `results/`: fitness history, experiment summaries, plots, and local
  checkpoints. Generated checkpoint files are ignored by Git.
- `tests/`: C++ unit tests and Python evaluator tests.
- `docs/`: architecture, algorithms, and complexity notes.

The root `.venv/` is the Python 3.12 environment and is ignored by Git.

## Setup

Install a C++17 compiler and CMake, then install the pinned Python packages in
the root virtual environment:

```powershell
py -3.12 -m venv .venv
.\.venv\Scripts\python.exe -m pip install -r requirements.txt
cmake -S . -B build
cmake --build build --config Release
```

If `.venv/` already exists, skip its creation step. The evaluator bridge uses
the root environment; `evaluator/requirements.txt` refers to the same pinned
requirements.

## Run

From the project root in PowerShell:

```powershell
.\build\Release\morphing_optimizer.exe --algorithm baseline
.\build\Release\morphing_optimizer.exe --algorithm random --budget 10 --seed 42
.\build\Release\morphing_optimizer.exe --algorithm es --budget 10 --seed 42
```

With a single-configuration CMake generator, the executable may instead be at
`build/morphing_optimizer.exe`. The baseline command evaluates and saves the
official example. Search commands load that cached baseline when available;
otherwise they evaluate it first. Their budgets count new candidates, and each
candidate uses the official full 30-scenario evaluator.

Resume a run by passing its state-file name without the `.state` extension:

```powershell
.\build\Release\morphing_optimizer.exe --algorithm es --budget 100 --seed 42 --resume es-seed-42-state
```

The budget is the target total number of candidate evaluations for that seed.
The bridge process stays alive for the entire run, so maps and PyTorch load
once rather than once per candidate.

## Tests and results

```powershell
ctest --test-dir build -C Release --output-on-failure
.\.venv\Scripts\python.exe -m unittest discover -s tests -p test_evaluator.py -v
.\.venv\Scripts\python.exe scripts\plot_results.py
```

The evaluator test includes a fresh official baseline run and can take over a
minute on a CPU. Run summaries go to `results/experiments.csv`; per-candidate
incumbent history goes to `results/fitness_history.csv`. The current graph is
`results/fitness_comparison.png`.

The checked-in comparison is a **one-candidate smoke run per algorithm**. Both
kept the official baseline at 7.9844532, so this run validates integration,
logging, and checkpointing; it does not establish which optimizer performs
better. See `docs/algorithms.md` and `docs/complexity.md` before choosing a
larger evaluation budget.
