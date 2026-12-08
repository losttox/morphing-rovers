# Complexity notes

Let `d = 19,133` be chromosome length, `m = 484` mask parameters, `w = 18,642`
network parameters, and `q = 7` integer hyperparameters. Let `F` be the cost
of one official fitness evaluation.

## Candidate bookkeeping

Random Search samples and validates one chromosome in `O(d)` time and stores
`O(d)` values. With budget `B`, its optimizer-side work is `O(Bd)`, in addition
to `B` calls to the evaluator.

Evolution Strategy mutates one block per antithetic pair. A mask pair uses
`O(m)` Gaussian draws and candidate writes; a network pair uses `O(w)`. Across
`B` candidate evaluations, the optimizer-side work is `O(Bd)` in the
worst-case bound. It stores the incumbent, one candidate, and the active
mutation-step vector, using `O(d)` memory.

## Evaluator cost

One official score averages 30 deterministic scenario simulations. Each
simulation runs for at most 500 time steps and can stop early when the rover
reaches its sample or leaves the map. Thus the evaluator work is bounded by
30 simulations of at most 500 controller/terrain updates each, with each
controller update including convolutional and dense-network operations.
For either algorithm the total dominant cost is `B * F`; this is why the
evaluation budget is the fairest first comparison measure.

The bridge starts one Python process per optimization run, not one per
candidate. PyTorch, image loading, and UDP construction are one-time costs for
that run. The current smoke comparison used one candidate per algorithm, so it
validates wiring and checkpointing but is not enough to claim either method
converges faster or finds better solutions.
