# Optimization algorithms

The objective is minimized. Each call to the original UDP evaluates the same
candidate over six maps and five scenarios per map, for 30 scenarios total.
The official example is evaluated first and retained as the incumbent for
both searches. The configured evaluation budget counts new candidates, not
the initial baseline.

## Random Search

For each evaluation, sample each continuous variable uniformly within its
actual UDP lower and upper bounds. Sample the final seven integer variables
from their integer ranges. Keep the best candidate seen, including the
official example. `std::mt19937_64` supplies reproducible samples for a fixed
seed and compiler implementation.

This is an intentionally simple reference algorithm. Uniform sampling across
roughly nineteen thousand dimensions is unlikely to be efficient; its purpose
is to establish a transparent baseline for comparison.

## Evolution Strategy

Start from the official example and keep its seven integer hyperparameters
fixed. Alternate between the 484 rover-mask values and 18,642 neural-network
values. For each block, draw a Gaussian perturbation and evaluate both
`parent + step` and `parent - step` from the same parent when the budget allows.
Clip every proposed continuous value to the corresponding UDP bounds.

The initial step size for each block is 10% of that block's root mean square
parameter magnitude in the example. After each block has ten perturbation
pairs, adapt its step size independently: multiply by 1.2 when its success
rate exceeds one fifth, otherwise multiply by 0.82. Keep each step size between
0.1% and 50% of its reference block scale. An odd final evaluation uses the
positive member of its pair.

This is a blockwise, elitist strategy, rather than a generic population
genetic algorithm. The incumbent is never replaced by a worse candidate.
Architecture search and joint mask/network refinement are future experiments;
the current implementation does not alter integer hyperparameters.

## Checkpoints and comparisons

The `--budget` value is the total candidate-evaluation limit for a run. Both
algorithms accept `--seed`, `--checkpoint-interval`, and `--resume`. Resume
loads the best chromosome plus the RNG state and algorithm progress. CSV
history records the incumbent after each evaluation; experiment summaries
record the seed, budget, final score, and elapsed search time.

Preliminary scenario subsets are not used. Candidates are evaluated by the
official full 30-scenario UDP throughout. This avoids introducing a screening
score whose correlation with the official objective has not been measured.
