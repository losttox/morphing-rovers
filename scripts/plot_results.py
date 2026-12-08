"""Plot the recorded best-fitness traces and experiment runtimes."""

from __future__ import annotations

import csv
from pathlib import Path

import matplotlib.pyplot as plt


ROOT = Path(__file__).resolve().parents[1]
BASELINE = 7.984453201293945


def read_rows(path: Path) -> list[dict[str, str]]:
    if not path.is_file():
        raise FileNotFoundError(f"Run results not found: {path}")
    with path.open(newline="", encoding="utf-8") as source:
        return list(csv.DictReader(source))


def main() -> None:
    history = read_rows(ROOT / "results" / "fitness_history.csv")
    experiments = read_rows(ROOT / "results" / "experiments.csv")
    algorithms = sorted({row["algorithm"] for row in history})
    if not algorithms:
        raise RuntimeError("No fitness-history rows are available to plot")

    figure, (fitness_axis, time_axis) = plt.subplots(1, 2, figsize=(11, 4.5))
    for algorithm in algorithms:
        rows = sorted(
            (row for row in history if row["algorithm"] == algorithm),
            key=lambda row: int(row["evaluation"]),
        )
        evaluations = [0] + [int(row["evaluation"]) for row in rows]
        scores = [BASELINE] + [float(row["best_fitness"]) for row in rows]
        fitness_axis.plot(evaluations, scores, marker="o", linewidth=1.8, label=algorithm)

    fitness_axis.axhline(BASELINE, color="black", linestyle="--", linewidth=1,
                         label="official example baseline")
    fitness_axis.set_title("Best fitness by candidate evaluations")
    fitness_axis.set_xlabel("Candidate evaluations")
    fitness_axis.set_ylabel("Fitness (lower is better)")
    fitness_axis.grid(alpha=0.25)
    fitness_axis.legend(fontsize=8)

    labels = [row["algorithm"] for row in experiments]
    durations = [float(row["elapsed_seconds"]) for row in experiments]
    time_axis.bar(labels, durations, color=["#3975A8" if "random" in label else "#D28B36"
                                             for label in labels])
    time_axis.set_title("Observed search time")
    time_axis.set_ylabel("Seconds")
    time_axis.tick_params(axis="x", labelrotation=20)
    time_axis.grid(axis="y", alpha=0.25)

    figure.suptitle("Morphing Rover optimizer smoke comparison (1 candidate each)")
    figure.tight_layout()
    output = ROOT / "results" / "fitness_comparison.png"
    figure.savefig(output, dpi=170)
    print(output)


if __name__ == "__main__":
    main()
