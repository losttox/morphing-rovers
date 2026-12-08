"""Run one persistent tab/CSV evaluator process for the C++ optimizer.

Requests and responses are one line each. Chromosomes are one comma-separated
field encoded with 17 significant digits, so C++ needs no JSON dependency.

Requests:
  INFO <id>
  EXAMPLE <id>
  EVALUATE <id> <count> <comma-separated chromosome>
  SAVE <id> <name> <fitness> <count> <comma-separated chromosome>
  LOAD <id> <name>
  QUIT <id>

Responses:
  BOUNDS <id> OK <count> <integer_count> <lower CSV> <upper CSV>
  CHROMOSOME <id> OK <fitness> <count> <comma-separated chromosome>
  RESULT <id> OK <fitness|BYE>
  RESULT <id> ERR <message>
"""

from __future__ import annotations

import sys

from bridge import EvaluatorBridge, format_chromosome, parse_chromosome


def clean_error(message: str) -> str:
    """Keep errors on one tab-delimited response line."""
    return " ".join(str(message).replace("\t", " ").splitlines())


def handle_line(bridge: EvaluatorBridge, line: str) -> tuple[str, bool]:
    fields = line.rstrip("\r\n").split("\t")
    command = fields[0].upper() if fields else ""
    request_id = fields[1] if len(fields) > 1 else "?"

    try:
        if command == "INFO" and len(fields) == 2:
            lower = format_chromosome(bridge.lower)
            upper = format_chromosome(bridge.upper)
            response = (
                f"BOUNDS\t{request_id}\tOK\t{bridge.dimension}\t{bridge.integer_count}\t"
                f"{lower}\t{upper}"
            )
            return response, False

        if command == "EXAMPLE" and len(fields) == 2:
            chromosome, score = bridge.example_and_fitness()
            response = (
                f"CHROMOSOME\t{request_id}\tOK\t{score:.17g}\t{bridge.dimension}\t"
                f"{format_chromosome(chromosome)}"
            )
            return response, False

        if command == "EVALUATE" and len(fields) == 4:
            count = int(fields[2])
            if count != bridge.dimension:
                raise ValueError(
                    f"Chromosome count must be {bridge.dimension}; request says {count}"
                )
            chromosome = parse_chromosome(fields[3], count)
            score = bridge.fitness(chromosome)
            return f"RESULT\t{request_id}\tOK\t{score:.17g}", False

        if command == "SAVE" and len(fields) == 6:
            name = fields[2]
            score = float(fields[3])
            count = int(fields[4])
            if count != bridge.dimension:
                raise ValueError(
                    f"Chromosome count must be {bridge.dimension}; request says {count}"
                )
            chromosome = parse_chromosome(fields[5], count)
            bridge.save(name, chromosome, score)
            return f"RESULT\t{request_id}\tOK\t{score:.17g}", False

        if command == "LOAD" and len(fields) == 3:
            chromosome, score = bridge.load(fields[2])
            response = (
                f"CHROMOSOME\t{request_id}\tOK\t{score:.17g}\t{bridge.dimension}\t"
                f"{format_chromosome(chromosome)}"
            )
            return response, False

        if command == "QUIT" and len(fields) == 2:
            return f"RESULT\t{request_id}\tOK\tBYE", True

        raise ValueError(f"Unknown command or incorrect field count: {command!r}")
    except Exception as exc:  # A malformed request must not kill the persistent process.
        return f"RESULT\t{request_id}\tERR\t{clean_error(exc)}", False


def main() -> int:
    try:
        bridge = EvaluatorBridge()
    except Exception as exc:
        print(f"Evaluator startup failed: {clean_error(exc)}", file=sys.stderr, flush=True)
        return 2

    for line in sys.stdin:
        if not line.strip():
            continue
        response, should_exit = handle_line(bridge, line)
        print(response, flush=True)
        if should_exit:
            break
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
