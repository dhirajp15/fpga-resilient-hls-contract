# Resilient Dot-Product HLS Experiment

[![License](https://img.shields.io/badge/License-Apache%202.0-blue.svg)](LICENSE)

Public repository:
<https://github.com/dhirajp15/fpga-resilient-hls-contract>

This experiment adds genuine simulator evidence for a small resilience pattern
without modifying the validated Hello World adder.

The 8-element signed 8-bit dot product includes:

- CRC-16 checks for input data and model weights;
- model-version and quantization-format compatibility checks;
- duplicated accumulators for runtime-state error detection;
- deterministic transient and persistent fault injection;
- a bounded two-attempt recovery policy;
- a safe zero result when recovery is exhausted; and
- persistent diagnostic counters for transactions, detections, recoveries, and
  safe-state entries.

## Failure contract exercised

| Fault domain | Detection | Response |
|---|---|---|
| Model weights | CRC-16 mismatch | Reject model and request fallback |
| Input samples | CRC-16 mismatch | Reject input |
| Model/quantization metadata | Version/schema comparison | Compatibility rejection |
| Runtime accumulator state | Duplicate-state comparison | One pipeline restart |
| Persistent runtime corruption | Mismatch on both attempts | Safe state with zero output |

Configuration-memory protection, SEM, scrubbing, physical timing, power, and
board-level recovery are outside this simulator experiment.

## Run

```bash
git clone https://github.com/dhirajp15/fpga-resilient-hls-contract.git
cd fpga-resilient-hls-contract
export VITIS_SETTINGS="<path-to-Vitis-2026.1-settings64.sh>"
source "$VITIS_SETTINGS"
bash scripts/run_all.sh
```

Results are recorded in `docs/RESULTS.md` after execution.

## Documentation

- `docs/DESIGN.md` defines the failure contract and experiment architecture.
- `docs/RESULTS.md` records the simulator and synthesis evidence and limits.
- `docs/FPGA_HORIZONS_ARTICLE.md` is the publication-oriented article draft
  with three original Mermaid diagrams and a deployment checklist.

## License

The authored source code, scripts, diagrams, and documentation in this
repository are licensed under the Apache License 2.0. See [LICENSE](LICENSE).

AMD Vitis, Vivado, generated AMD IP, and other third-party components remain
subject to their respective licenses and are not distributed here.
