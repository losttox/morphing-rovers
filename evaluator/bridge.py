"""Persistent bridge to ESA's original Morphing Rovers evaluator."""

from __future__ import annotations

import importlib
import io
import math
import os
import re
import sys
from pathlib import Path
from typing import Sequence

import numpy as np


PROJECT_ROOT = Path(__file__).resolve().parents[1]
SPOC2_ROOT = PROJECT_ROOT / "SpOC2"
ESA_SOURCE = SPOC2_ROOT / "Morphing Rovers"
CHECKPOINT_DIR = PROJECT_ROOT / "results" / "checkpoints"
EXPECTED_VARIABLES = 19_133


class EvaluatorBridge:
    """Loads ESA's UDP once and serves validated evaluations."""

    def __init__(self) -> None:
        if not (ESA_SOURCE / "morphing_udp.py").is_file():
            raise FileNotFoundError(f"ESA evaluator not found: {ESA_SOURCE / 'morphing_udp.py'}")
        if not SPOC2_ROOT.is_dir():
            raise FileNotFoundError(f"SpOC2 directory not found: {SPOC2_ROOT}")

        # ESA's source uses a relative ./data path, so import it from SpOC2.
        sys.path.insert(0, str(ESA_SOURCE))
        os.chdir(SPOC2_ROOT)
        self.module = importlib.import_module("morphing_udp")
        self.udp = self.module.udp
        self.lower, self.upper = self.udp.get_bounds()
        self.dimension = len(self.lower)
        self.integer_count = int(self.udp.get_nix())

        if self.dimension != EXPECTED_VARIABLES:
            raise RuntimeError(
                f"Expected {EXPECTED_VARIABLES} variables, evaluator reports {self.dimension}"
            )
        if len(self.upper) != self.dimension:
            raise RuntimeError("Evaluator returned inconsistent lower and upper bounds")
        if not 0 <= self.integer_count <= self.dimension:
            raise RuntimeError(f"Invalid integer-variable count: {self.integer_count}")

    def validate(self, chromosome: Sequence[float]) -> np.ndarray:
        """Convert a chromosome to float64 and enforce the UDP's real bounds."""
        if len(chromosome) != self.dimension:
            raise ValueError(
                f"Chromosome must contain exactly {self.dimension} values; got {len(chromosome)}"
            )
        try:
            values = np.asarray(chromosome, dtype=np.float64)
        except (TypeError, ValueError) as exc:
            raise ValueError("Chromosome contains a non-numeric value") from exc
        if not np.isfinite(values).all():
            raise ValueError("Chromosome values must all be finite")

        lower = np.asarray(self.lower, dtype=np.float64)
        upper = np.asarray(self.upper, dtype=np.float64)
        outside = np.flatnonzero((values < lower) | (values > upper))
        if outside.size:
            index = int(outside[0])
            raise ValueError(
                f"Value at index {index} is outside evaluator bounds "
                f"[{lower[index]}, {upper[index]}]"
            )

        if self.integer_count:
            integer_start = self.dimension - self.integer_count
            integer_values = values[integer_start:]
            if not np.equal(integer_values, np.rint(integer_values)).all():
                raise ValueError(
                    f"The final {self.integer_count} chromosome values must be integers"
                )
        return values

    def example_and_fitness(self) -> tuple[np.ndarray, float]:
        """Load and evaluate the official ESA example chromosome."""
        chromosome = self.validate(self.udp.example())
        return chromosome, self.fitness(chromosome)

    def fitness(self, chromosome: Sequence[float]) -> float:
        values = self.validate(chromosome)
        result = self.udp.fitness(values)
        if len(result) != 1 or not math.isfinite(float(result[0])):
            raise RuntimeError(f"Evaluator returned an invalid fitness: {result!r}")
        return float(result[0])

    def save(self, name: str, chromosome: Sequence[float], fitness: float) -> Path:
        """Save a candidate and score as a compressed NumPy checkpoint."""
        if not re.fullmatch(r"[A-Za-z0-9][A-Za-z0-9_.-]{0,127}", name):
            raise ValueError("Checkpoint name may contain only letters, digits, dot, dash, and underscore")
        values = self.validate(chromosome)
        score = float(fitness)
        if not math.isfinite(score):
            raise ValueError("Fitness must be finite")

        CHECKPOINT_DIR.mkdir(parents=True, exist_ok=True)
        destination = CHECKPOINT_DIR / f"{name}.npz"
        buffer = io.BytesIO()
        np.savez_compressed(buffer, chromosome=values, fitness=np.asarray(score))
        temporary = destination.with_suffix(".npz.tmp")
        temporary.write_bytes(buffer.getvalue())
        temporary.replace(destination)
        return destination

    def load(self, name: str) -> tuple[np.ndarray, float]:
        """Load and validate a checkpoint created by this bridge."""
        if not re.fullmatch(r"[A-Za-z0-9][A-Za-z0-9_.-]{0,127}", name):
            raise ValueError("Checkpoint name may contain only letters, digits, dot, dash, and underscore")
        path = CHECKPOINT_DIR / f"{name}.npz"
        with np.load(path, allow_pickle=False) as checkpoint:
            chromosome = self.validate(checkpoint["chromosome"])
            fitness = float(checkpoint["fitness"])
        if not math.isfinite(fitness):
            raise ValueError("Checkpoint fitness is not finite")
        return chromosome, fitness


def format_chromosome(chromosome: Sequence[float]) -> str:
    """Serialize values using enough digits to round-trip float64 values."""
    return ",".join(format(float(value), ".17g") for value in chromosome)


def parse_chromosome(payload: str, expected_count: int) -> list[float]:
    """Parse one comma-separated chromosome field."""
    pieces = payload.split(",") if payload else []
    if len(pieces) != expected_count:
        raise ValueError(
            f"Chromosome field must contain {expected_count} values; got {len(pieces)}"
        )
    try:
        return [float(piece) for piece in pieces]
    except ValueError as exc:
        raise ValueError("Chromosome field contains a non-numeric value") from exc
