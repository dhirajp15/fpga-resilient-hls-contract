# Publication, Novelty and Format Review

Review date: 12 December 2026

## Verdict

The article is technically suitable for editorial submission after the author
name, job title and company are supplied. It should not be represented as a new
fault-tolerance algorithm. Its defensible contribution is a small, reproducible
HLS integration pattern and its claim-to-test evidence: data integrity,
deployment compatibility, duplicate-state agreement, one bounded retry,
explicit validity and software-readable diagnostics at one transaction
boundary.

This is a web-based novelty screen, not a legal patent search, peer-review
decision or plagiarism-certificate service. It found related mechanisms but no
exact match for the revised title or the complete tested transaction contract.

## FPGA Horizons format audit

The audit used `docs/FPGA_Horizons_Article_Guidelines.pdf`, version 4.

| Rule | Result | Evidence or action |
|---|---|---|
| Original, useful FPGA topic | Pass with bounded claim | Tested FPGA/HLS resilience integration; no claim of a new primitive |
| Title at most about 10 words | Pass | “A Tested Failure Contract for FPGA Edge AI” is 8 words |
| Synopsis, introduction, body, conclusion | Pass | All are present and logically ordered |
| Clear subheads | Pass | The article uses short topical sections |
| Informal, active, first-person voice | Pass after revision | Experimental actions now use “I” and active verbs |
| Acronyms expanded on first use | Pass after revision | FPGA, AI, CRC, HLS, RTL, GPU, TMR, DMA and AXI are introduced |
| Technical claims referenced | Pass | Eight claim-linked primary or publisher sources remain |
| Tested code and commands | Pass | The complete script passed native, C simulation, synthesis and C/RTL co-simulation |
| 4-page target: 1,800–2,400 words, 3 graphics | Pass | About 2,215 body words excluding Mermaid source and references; 3 figures |
| Preferred DOCX submission | Pass | A formatted DOCX is generated in `submission/` |
| Images embedded and supplied separately | Pass | DOCX embeds PNGs; 1600×900 PNG and editable SVG files are supplied |
| Author name, job title, company | Pending | Placeholders remain; the author must provide truthful metadata |

## Novelty screen

### Related work found

- Selective TMR applies redundancy only to sensitive neural-network operations,
  so selective redundancy itself is not novel: [IEEE Design & Test](https://doi.org/10.1109/MDAT.2022.3174181).
- Algorithm-based checking for FPGA systolic matrix multiplication is prior
  art: [IEEE Transactions on Computers](https://doi.org/10.1109/TC.2023.3248282).
- RePAIR combines checksums, runtime self-test, checkpointing and partial
  reconfiguration, making broad detection/recovery claims inappropriate for
  this smaller experiment: [ACM TRETS](https://doi.org/10.1145/3806052).
- Emulated Integrity Replica uses processor-side behavioral and gate-level
  replicas for detection and recovery: [arXiv:2607.12298](https://arxiv.org/abs/2607.12298).
- ProWAFT uses workload-aware selection and partial reconfiguration for dynamic
  FPGA CNN protection: [arXiv:2607.01602](https://arxiv.org/abs/2607.01602).
- FPGA accelerator faults can manifest as stalls and early termination, not
  only reduced model accuracy: [IEEE ASAP 2020](https://doi.org/10.1109/ASAP49362.2020.00024).

### Distinction that remains supportable

The article does not compete with these works on radiation testing, statistical
fault coverage, reconfiguration or full neural-network protection. It offers a
teaching and integration contribution: a compact HLS interface that refuses to
commit a result unless the tested data, metadata and duplicate-state conditions
pass, then exposes the decision and bounded recovery history to software. The
article's claim-to-test matrix and explicit negative claims make that
distinction credible.

### Search limitations

Searches covered the exact title, combinations of “FPGA accelerator,” “failure
contract,” CRC, retry, safe state, fault tolerance, TMR and checksum recovery,
plus the article's named works. Search-engine coverage is incomplete, and an
editor or reviewer may identify additional work. Do not use “first,” “unique,”
“novel algorithm” or “state of the art” in the submission.

## Technical and editorial checks

- Results are explicitly limited to six deterministic cases.
- HLS estimates are separated from post-route and board measurements.
- The timing-budget miss is disclosed; the article makes no frequency claim.
- CRC-16 is described as accidental-corruption detection, not authentication.
- Safe zero is identified as experiment-specific rather than universally safe.
- Configuration memory, ECC, AXI/DMA, random campaigns, common-mode faults,
  reset behavior, board execution, power and radiation testing are excluded.
- Generated Vitis reports can expose workstation paths and must be sanitized
  before public release.

## Submission recommendation

Replace the three author placeholders, perform one final editor proof, and send
the DOCX together with the three separate SVG or PNG figures. Preserve the
source, configuration and sanitized reports in a companion repository or
supplement if the editor accepts supporting material.

