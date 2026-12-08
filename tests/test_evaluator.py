"""Focused checks for the Python-to-ESA evaluator bridge."""

from __future__ import annotations

import unittest

import numpy as np

from evaluator.bridge import CHECKPOINT_DIR, EXPECTED_VARIABLES, EvaluatorBridge


class EvaluatorBridgeTests(unittest.TestCase):
    @classmethod
    def setUpClass(cls) -> None:
        cls.bridge = EvaluatorBridge()

    def test_udp_dimensions_and_integer_count(self) -> None:
        self.assertEqual(self.bridge.dimension, EXPECTED_VARIABLES)
        self.assertEqual(self.bridge.integer_count, 7)

    def test_rejects_wrong_length_and_fractional_integer(self) -> None:
        with self.assertRaisesRegex(ValueError, "exactly 19133"):
            self.bridge.validate([0.0])

        chromosome = self.bridge.validate(self.bridge.udp.example()).copy()
        chromosome[-1] = 0.5
        with self.assertRaisesRegex(ValueError, "must be integers"):
            self.bridge.validate(chromosome)

    def test_checkpoint_round_trip(self) -> None:
        chromosome = self.bridge.validate(self.bridge.udp.example())
        name = "bridge-round-trip-test"
        try:
            path = self.bridge.save(name, chromosome, 7.5)
            loaded, fitness = self.bridge.load(name)
            self.assertTrue(np.array_equal(chromosome, loaded))
            self.assertEqual(fitness, 7.5)
        finally:
            (CHECKPOINT_DIR / f"{name}.npz").unlink(missing_ok=True)

    def test_official_example_baseline(self) -> None:
        chromosome = self.bridge.validate(self.bridge.udp.example())
        fitness = self.bridge.fitness(chromosome)
        self.assertEqual(len(chromosome), EXPECTED_VARIABLES)
        self.assertAlmostEqual(fitness, 7.984453201293945, places=5)


if __name__ == "__main__":
    unittest.main()
