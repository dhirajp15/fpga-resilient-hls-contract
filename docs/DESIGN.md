# Resilient Dot-Product Experiment: Design

## Purpose and claim boundary

This is a deliberately small HLS experiment for studying protection and bounded
recovery around an accelerator-like datapath. It is not an edge-AI model and it
does not establish board performance, power, physical timing closure, radiation
tolerance, or configuration-memory recovery.

The datapath computes an eight-element signed 8-bit dot product. The experiment
adds integrity checks, duplicated runtime state, controlled fault injection, a
two-attempt recovery bound, safe output behavior, and diagnostic counters.

## Failure contract

| Asset or state | Assumed fault | Detection | Required response | Bound |
|---|---|---|---|---|
| Input samples | Data changes before processing | CRC-16 mismatch | Reject input; return zero | Before execution |
| Model weights | Stored/transferred weight changes | CRC-16 mismatch | Reject model; request fallback | Before execution |
| Model metadata | Wrong version or quantization width | Exact compatibility check | Reject invocation | Before execution |
| Accumulator state | One computation path is corrupted | Compare duplicate accumulators | Restart the pipeline once | At most two attempts |
| Persistent accumulator fault | Mismatch repeats after restart | Second duplicate mismatch | Return zero and enter safe state | Two attempts total |
| Diagnostic state | Counter saturation | Saturating increment | Preserve maximum value | No wraparound |

CRC-16 is an error-detection mechanism, not cryptographic authentication. A
production threat model that includes malicious modification needs signed and
authenticated artifacts plus protected key handling.

## Architecture

```mermaid
flowchart LR
    SW[Host or control software] --> META[Version and quantization checks]
    S[Sensor or input buffer] --> ICRC[Input CRC check]
    M[Model-weight buffer] --> MCRC[Model CRC check]
    META --> GATE{All prechecks pass?}
    ICRC --> GATE
    MCRC --> GATE
    GATE -- no --> REJECT[Reject or request fallback]
    GATE -- yes --> DP[Duplicated dot-product datapath]
    FI[Deterministic fault injector] --> DP
    DP --> CMP{Accumulator A equals B?}
    CMP -- yes --> OUT[Commit result]
    CMP -- no, first attempt --> RETRY[Pipeline restart]
    RETRY --> DP
    CMP -- no, second attempt --> SAFE[Zero result and safe state]
    REJECT --> HEALTH[Status, action and counters]
    OUT --> HEALTH
    SAFE --> HEALTH
```

## Interface behavior

The caller supplies samples, weights, their expected CRC values, model version,
quantization width, and a test-only injection mode. Outputs include the result,
status, attempts, recovery action, and cumulative health counters.

The safe output is zero because it cannot be confused with the verified result
for the supplied test vector. A real product must choose safe behavior from its
system hazard analysis; zero is not universally safe.

## Fault injection

The test hook flips accumulator-A bit 9 after element 3:

- transient mode injects on the first attempt only, so the retry can recover;
- persistent mode injects on both attempts, so the design exhausts its bound;
- corruption of a sample or weight is performed in the test bench while the
  original CRC is retained, exercising data-integrity rejection.

The hook is deterministic so native simulation, C simulation, and RTL
co-simulation receive repeatable vectors. In a production build, test-only
injection control should be removed or protected from operational access.

## Recovery policy

The implemented ladder is intentionally short:

1. Validate metadata and data integrity.
2. Execute and compare redundant runtime state.
3. On the first mismatch, restart once.
4. On a second mismatch, return the safe output and report safe state.

Model reload, partial/full FPGA reconfiguration, software fallback, and a
system-wide safe state belong to the larger platform recovery manager. They are
architectural recommendations in the article, not tested features here.

