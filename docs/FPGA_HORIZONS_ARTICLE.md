# A Tested Failure Contract for FPGA Edge AI

## Synopsis

A field-programmable gate array (FPGA) accelerator can be fast and deterministic yet still return an unusable result. Input data may be corrupt, weights may not match the deployed model, quantization metadata may be incompatible, or runtime state may be disturbed. In this article, I present a small, reproducible failure contract for edge artificial intelligence (AI). It checks data and deployment compatibility before execution, checks duplicated runtime state before output commit, allows one retry, and otherwise returns an explicit safe-state result with diagnostic evidence.

The contribution is deliberately narrow. Cyclic redundancy checks (CRCs), duplicated computation, retries and safe states are established techniques. The useful pattern is their integration at one transaction boundary so that software receives either a validated result or a bounded, explainable rejection. I exercised every experimental claim in native C++, AMD Vitis high-level synthesis (HLS) C simulation and Verilog C/register-transfer-level (RTL) co-simulation. I identify untested features as recommendations or future work rather than implemented capabilities.

## The problem: a numeric result is not evidence of a valid transaction

Edge-AI applications combine sensors, model artifacts, quantization settings, software queues, accelerators and downstream decisions. A conventional accelerator interface usually says little more than “start,” “done,” and “result.” That interface cannot answer several operational questions:

- Were the input samples unchanged when the accelerator consumed them?
- Were the expected weights supplied?
- Did model and quantization metadata match the compiled hardware contract?
- Did two independently maintained runtime states agree before output commit?
- If an error was detected, was recovery attempted, and how many times?
- Did the transaction complete normally, recover, or terminate in safe state?

I encountered this gap while building a local heterogeneous AI service that coordinates text, vision, transcription and media jobs over bounded queues and constrained graphics-processing-unit (GPU) resources. Its software control plane owns queueing, GPU permits, model loading and unloading, durable job state, worker health and process-level restart. Those mechanisms determine *who may run* and how failed processes are handled. They don't, by themselves, prove that an individual hardware result was computed from the intended data and compatible artifacts.

The design question explored here is not “Can an FPGA run an entire language model?” It is:

> What minimum evidence should a deterministic accelerator return before software is allowed to consume its result?

## The proposed transaction contract

For this experiment, a transaction is accepted only if it satisfies four conditions:

1. The supplied sample vector matches its expected 16-bit CRC (CRC-16).
2. The supplied weight vector matches its expected CRC-16.
3. The model-version and quantization fields match the values compiled into the accelerator.
4. Two accumulator states agree before the result is committed.

If the accumulator states disagree on the first attempt, the kernel performs one retry. Agreement on the second attempt produces a recovered result. A second disagreement exhausts the attempt budget and produces a zero-valued safe output with a safe-state status. The output interface also reports the attempt count, action code and cumulative transaction, detection, recovery and safe-state counters.

```mermaid
flowchart LR
    REQ[Samples, weights, expected CRCs,<br/>model version and quantization] --> IC[Input CRC]
    IC --> MC[Weight CRC]
    MC --> CC[Compatibility]
    CC --> A1[Duplicate accumulation: attempt 1]
    A1 --> C1{States agree?}
    C1 -->|yes| OK[Commit valid result]
    C1 -->|no| A2[Count detection and retry once]
    A2 --> C2{States agree?}
    C2 -->|yes| REC[Commit recovered result]
    C2 -->|no| SAFE[Return safe output and status]
    IC -->|fail| REJ[Reject before execution]
    MC -->|fail| REJ
    CC -->|fail| REJ
```

*Figure 1 — The implemented contract terminates after no more than two computation attempts and reports the reason for acceptance or rejection.*

The zero value is only the test vehicle's defined safe output. A deployed system must derive its safe state from application hazards; zero is not a universally safe actuator or inference value.

## Why this is an integration contribution

Duplication with comparison, CRCs, fault injection and bounded retry all have substantial prior art. Selective triple modular redundancy (TMR) and algorithm-based checks can provide better area efficiency than complete duplication [6], [7]. Recent systems go further: RePAIR combines checksum detection, runtime self-test, FPGA reconfiguration and checkpoint recovery [3]; Emulated Integrity Replica uses processor-side behavioral and gate-level twins [4]; and ProWAFT dynamically selects protection modes through partial reconfiguration [5].

The claim made here is consequently limited:

> The experiment demonstrates a reproducible HLS transaction boundary that combines data integrity, deployment compatibility, execution agreement, bounded retry, explicit result validity and software-readable diagnostics.

This framing also differs from treating model accuracy as the only reliability metric. Prior FPGA accelerator studies show that direct-memory-access (DMA), instruction-memory and control faults can cause stalls or early termination rather than a simple loss of classification accuracy [8]. An operational contract must eventually cover liveness and interfaces as well as arithmetic. The current experiment covers the six conditions below; it does not cover DMA, the Arm Advanced Microcontroller Bus Architecture Advanced eXtensible Interface (AXI), deadlock or external memory.

```mermaid
flowchart TB
    CONTRACT[Transaction failure contract]
    CONTRACT --> DATA[Application data]
    CONTRACT --> DEPLOY[Deployment compatibility]
    CONTRACT --> STATE[Runtime state]
    DATA --> CRC[Sample and weight CRCs]
    DEPLOY --> META[Model version and quantization]
    STATE --> DUP[Duplicate accumulators and compare]
    CRC --> STATUS[Result validity and diagnostics]
    META --> STATUS
    DUP --> STATUS
```

*Figure 2 — The experiment assigns a specific check to each implemented fault domain and joins the evidence at one result boundary.*

## Experimental implementation

I used an eight-element signed-int8 dot product as the test vehicle. It is small enough to inspect and reproduce while still representing the multiply-accumulate operation used throughout quantized inference. The kernel includes:

- CRC-16 calculation for the sample and weight vectors;
- constants for the accepted model version and quantization width;
- two signed accumulation variables;
- test-controlled transient and persistent accumulator-bit perturbation;
- a maximum of two computation attempts;
- result, status, attempts and action outputs; and
- persistent diagnostic counters with an explicit clear input.

The injection control makes the fault cases deterministic. In transient mode, one accumulator is perturbed only on the first attempt. In persistent mode, it is perturbed on both attempts. The testbench evaluates the complete result tuple rather than checking only the dot-product value.

The authored experiment contains 300 lines of C++ and header source, plus 42 lines of HLS configuration and execution scripts. Generated RTL, simulation wrappers and reports are build evidence and are not counted as authored source.

## Claim-to-test matrix

Every affirmative result maps to a self-checking test. The same testbench was used for native execution, HLS C simulation and Verilog C/RTL co-simulation.

| Claim exercised | Injected condition | Required observation |
|---|---|---|
| Nominal arithmetic commits | Valid vectors, CRCs and metadata | Result `-20`, one attempt, status OK |
| A transient state mismatch is recoverable | Accumulator-A bit flip on attempt 1 | Mismatch detected, second attempt, result `-20`, recovered status |
| A persistent mismatch terminates safely | Same bit flipped on both attempts | Two detections, no third attempt, result `0`, safe-state status |
| Corrupt weights are rejected | One weight bit changed; old CRC supplied | No attempt, zero result, model-integrity status |
| Corrupt samples are rejected | One sample bit changed; old CRC supplied | No attempt, zero result, input-integrity status |
| Incompatible metadata is rejected | Model version incremented | No attempt, zero result, compatibility status |

The final counter assertion requires six transactions, three runtime mismatch detections, one successful recovery and four safe-state/rejection outcomes. This checks that the externally visible diagnostics agree with the transaction results.

## Verification flow and observed results

### Native reference execution

I compiled and executed the source as a normal C++ program. All six cases and the final counter assertion passed. This verifies the reference behavior and testbench but does not verify synthesis or RTL.

### Vitis HLS C simulation

I ran the same sources and assertions through Vitis HLS 2026.1 C simulation. Vitis reported zero C-simulation errors. This verifies behavior in the HLS C environment but still does not prove generated RTL behavior [1].

### Synthesis and Verilog C/RTL co-simulation

I synthesized the kernel for `xc7z020-clg400-1`. Vitis generated Verilog, then XSIM ran the self-checking testbench against that RTL. Six RTL transactions completed and C/RTL co-simulation reported PASS. In this flow, co-simulation captures C-testbench inputs, runs them through generated RTL, and returns the outputs to the testbench for checking [2].

| Case | Result | Status | Attempts | Observed outcome |
|---|---:|---|---:|---|
| Nominal | -20 | OK | 1 | Accepted |
| Transient runtime fault | -20 | Recovered | 2 | Detected and recovered |
| Persistent runtime fault | 0 | Safe state | 2 | Retry bound exhausted |
| Weight-integrity fault | 0 | Model integrity | 0 | Rejected before execution |
| Sample-integrity fault | 0 | Input integrity | 0 | Rejected before execution |
| Metadata mismatch | 0 | Compatibility | 0 | Rejected before execution |

These observations support a narrow statement: **for the six deterministic vectors, the generated RTL produced the specified acceptance, recovery and safe-termination behavior.** They do not establish a statistical detection rate or coverage against faults outside the injected model.

## Resource and timing evidence

HLS reported the following estimates for this build:

| Metric | Reported value |
|---|---:|
| Flip-flops | 620 |
| LUTs | 1,770 |
| DSPs | 0 |
| BRAMs | 0 |
| Estimated latency | 2–82 cycles |
| RTL co-simulation latency | 2/39/66 cycles min/average/max |

The synthesis estimate identified an 8.842 ns critical path against a 7.300 ns effective timing budget. The experiment therefore did **not** demonstrate timing closure and makes no validated frequency claim. The values are HLS estimates, not post-route or board measurements. No comparison with an unprotected kernel has yet been performed, so the experiment makes no protection-overhead claim.

## What was not tested

The following capabilities are outside the present evidence and must not be inferred from the successful simulations:

- FPGA configuration upset detection, SEM or configuration scrubbing;
- BRAM ECC or external-memory protection;
- AXI, DMA, stream-stall, timeout or deadlock detection;
- partial/full reconfiguration or checkpoint restoration;
- cryptographic artifact authentication;
- random, exhaustive, bit-position or cycle-position fault coverage;
- common-mode faults affecting both accumulators or the comparator;
- reset during a transaction or diagnostic persistence across reset;
- timing closure, board execution, power or radiation behavior;
- physical integration with the software service or measured GPU offload.

CRC-16 demonstrates accidental corruption detection for the fixed test vectors. It is not a cryptographic authenticity mechanism and does not defend against an adversary who can alter both data and expected CRC.

## From experiment to deployable contract

The following are engineering recommendations, not results. Each should become an article claim only after its corresponding emulator or hardware test passes.

| Proposed extension | Evidence required before claiming it |
|---|---|
| Transaction and monotonic sequence IDs | C/RTL tests for replay, duplicate, stale and out-of-order requests |
| Complete artifact manifest | Tests for model ID, ABI, tensor shape, quantization scale and image mismatch |
| Strong hash or authenticated manifest | Known-answer, altered-manifest and altered-payload tests |
| Progress watchdog | Cycle-accurate stall injection proving safe termination within a stated bound |
| AXI/DMA protection | Assertions and injection for malformed, partial, reordered and timed-out transfers |
| Random fault campaign | Seeded campaign reporting detected, recovered, rejected and silent-corruption counts |
| Common-mode analysis | Injection into both datapaths, comparator and recovery controller |
| Reset and diagnostic persistence | Reset-at-each-phase simulation with post-reset assertions |
| Software-service adapter | Tests mapping valid, recovered and rejected responses into durable job states |
| Hardware performance | Post-route timing and board latency, throughput and power versus a baseline |

The next emulator milestone should add a cycle-bounded watchdog and a seeded fault campaign. Its report should state the exact injection space, test count, detection latency, recovered count, safely rejected count and any silent corruption. The design should then be compared with an unprotected kernel to separate the cost of integrity checks, duplication and diagnostics.

## Hardware and software responsibilities

Software remains responsible for workload policy, queueing, artifact selection, durable state and operator escalation. FPGA logic can enforce deterministic transaction checks and return compact evidence.

| Software control plane | FPGA transaction boundary |
|---|---|
| Selects and schedules work | Validates supplied transaction metadata |
| Owns durable job lifecycle | Detects implemented integrity failures |
| Chooses fallback and escalation | Executes bounded local retry |
| Records fleet/operator diagnostics | Returns status, attempts, action and counters |
| Decides whether rejection may be retried | Refuses output when tested acceptance conditions fail |

The FPGA does not prove semantic correctness of an AI decision. It provides evidence that a specific operation satisfied a defined set of data, compatibility and execution checks.

```mermaid
sequenceDiagram
    participant T as Testbench
    participant C as C simulation
    participant S as HLS synthesis
    participant R as Generated RTL
    T->>C: Run six self-checking cases
    C-->>T: Reference results
    T->>S: Synthesize checked kernel
    S-->>R: Emit Verilog
    T->>R: Replay the same transactions
    R-->>T: Results, status, attempts and counters
    T->>T: Compare with the contract
```

*Figure 3 — Layered verification reuses one self-checking contract before and after synthesis.*

## Reproducing the evidence

```bash
git clone https://github.com/dhirajp15/fpga-resilient-hls-contract.git
cd fpga-resilient-hls-contract
export VITIS_SETTINGS="<path-to-Vitis-2026.1-settings64.sh>"
source "$VITIS_SETTINGS"
bash scripts/run_all.sh
```

The source code, self-checking testbench, scripts and article figures are available in the public [fpga-resilient-hls-contract repository](https://github.com/dhirajp15/fpga-resilient-hls-contract). The local evidence archive includes the C-simulation log, synthesis report, generated Verilog, C/RTL co-simulation report and packaged IP. A reproducible release should include the tool version, source revision, configuration and test output so readers can distinguish measured results from recommendations. Before publication, generated reports and logs must be inspected and sanitized because FPGA tools can embed absolute workstation paths.

## Conclusion

I haven't introduced a new CRC, redundancy scheme or recovery algorithm. Instead, the experiment demonstrates a disciplined accelerator interface: validate the data and deployment contract, check execution state before committing a result, allow only a bounded recovery attempt, and report either a valid result or an explicit reason for refusal.

That boundary is useful in real edge systems because software can make a better decision when hardware returns evidence rather than an unexplained number. Six deterministic cases establish the current RTL behavior. Broader claims—liveness, coverage, security, physical recovery and deployment performance—remain contingent on the emulator and board tests listed above.

## References

1. AMD, [Vitis HLS User Guide (UG1399): Running C Simulation](https://docs.amd.com/r/en-US/ug1399-vitis-hls/Running-C-Simulation), 2026.1.
2. AMD, [UG1399: Automatically Verifying the RTL](https://docs.amd.com/r/en-US/ug1399-vitis-hls/Automatically-Verifying-the-RTL), 2026.1.
3. G. Cora et al., [Fast SEU Detection and Recovery in FPGA-Based AI Accelerators](https://doi.org/10.1145/3806052), *ACM Transactions on Reconfigurable Technology and Systems*, 2026.
4. A. A. Malik et al., [Emulated Integrity Replica: Enabling Self-Healing on FPGA SoCs via Hierarchical Twins](https://arxiv.org/abs/2607.12298), 2026.
5. X. Chen et al., [ProWAFT: Workload-Aware and Dynamic Fault Tolerance in FPGA-Based CNN Accelerators](https://arxiv.org/abs/2607.01602), 2026.
6. T. García Bertoa et al., [Fault-Tolerant Neural Network Accelerators With Selective TMR](https://doi.org/10.1109/MDAT.2022.3174181), *IEEE Design & Test*, 2023.
7. F. Libano, P. Rech and J. Brunhaver, [Efficient Error Detection for Matrix Multiplication With Systolic Arrays on FPGAs](https://doi.org/10.1109/TC.2023.3248282), *IEEE Transactions on Computers*, 2023.
8. D. Xu et al., [Persistent Fault Analysis of Neural Networks on FPGA-Based Acceleration Systems](https://doi.org/10.1109/ASAP49362.2020.00024), IEEE ASAP, 2020.
