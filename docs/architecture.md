# Project architecture

The project has two main parts. C++17 owns chromosome generation, candidate
updates, search state, progress records, and elapsed-time measurement. Python
loads the original ESA evaluator once and runs the NumPy/PyTorch simulation.
The evaluator in `SpOC2/Morphing Rovers/morphing_udp.py` and ESA's source data
are used without modification.

```mermaid
flowchart LR
    M[main.cpp] --> O[Random Search or Evolution Strategy]
    O --> C[Chromosome and seeded RNG]
    O --> B[EvaluatorClient]
    B <-->|persistent pipes, tab and CSV lines| P[evaluator/evaluate.py]
    P --> E[evaluator/bridge.py]
    E --> U[Original ESA UDP]
    U --> D[SpOC2/data/spoc2/morphing]
    O --> R[results CSV and checkpoints]
```

## Process protocol

The C++ client starts `.venv/Scripts/python.exe` on Windows (or
`.venv/bin/python` on POSIX) with `evaluator/evaluate.py`. The process remains
alive across evaluations, so PyTorch and the map images load only once.

Each request and response occupies one line. Tab characters separate fields;
each chromosome is a comma-separated field formatted with 17 significant
digits. The protocol supports:

- `INFO`: returns dimension, integer count, and the actual lower and upper
  bounds from `udp.get_bounds()`.
- `EXAMPLE`: loads and evaluates `udp.example()` and returns the chromosome
  and fitness.
- `EVALUATE`: validates and evaluates one candidate using `udp.fitness()`.
- `SAVE` and `LOAD`: store and restore compressed NumPy chromosome checkpoints.
- `QUIT`: ends the persistent process cleanly.

Python responses use stdout only for protocol lines. Startup diagnostics go to
stderr. Every reply includes the request ID. Errors are returned as `RESULT`
lines and do not terminate the process. C++ checks dimension, bounds, finite
values, and integer genes before sending candidates.

## Checkpoint files

`results/checkpoints/<name>.npz` contains a chromosome and its fitness.
`results/checkpoints/<name>.state` contains the algorithm, seed, evaluation
count, elapsed time, mutation state, and serialized C++ random generator.
These files are local run artifacts and are ignored by Git. The resume
argument names the state file without its `.state` suffix.
