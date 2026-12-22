# Petty, Baby, and Jacobs–Meirovitz chess draw proofs

This repo weakly solves Petty, Baby, and Jacobs–Meirovitz chess as draws under perfect play.

## Verification

All three proofs can be independently verified using the instructions for [Petty](petty/VERIFICATION.md) and [Baby + Jacobs–Meirovitz](5x5-supplement/README.md).

The Petty proof requires 41.6 GB of externally hosted proof data. The complete Baby and Jacobs–Meirovitz proof data is included in this repository.

## Methods

All three proofs were found by GPT-6.3 Astra under my direction.

This project took place over four days and consisted of eight major agent runs—one to solve Baby and Jacobs–Meirovitz, and a series of seven to solve Petty. In each one, I provided the agent with a goal that advanced the project, a set of time and resource constraints, and general instructions around high-level strategy and resource use. Details at [methodology/workflow.md](methodology/workflow.md).

Algorithmic approaches and software were autonomously generated and tested by Astra. Details at [methodology/experiments.md](methodology/experiments.md) and [methodology/algorithms.md](methodology/algorithms.md).

## Resources

Total compute use was around 16,000 CPU-hours and 5 L40S GPU hours on NVIDIA Brev and Amazon Web Services (AWS), totaling around $230 of Brev spend and $151 of AWS. Nearly all of this was for the Petty proof.

ChatGPT usage was around 170% of weekly quota for the Pro 100 plan (with a reset used in-between) and 40% of weekly quota after upgrading to the Pro 200 plan.

See [methodology/compute-and-costs.md](methodology/compute-and-costs.md) for details.

## AI authorship

This file and [methodology/workflow.md](methodology/workflow.md) are both human-written. All other files in the repo are AI-written with human review and some minor edits.

## Repo structure

| Path | Contents |
|---|---|
| [RESULTS.md](RESULTS.md) | Summary of results and their significance |
| [petty/](petty/) | Petty chess rules, proof, and verification instructions |
| [petty/solver/](petty/solver/) | Search algorithms and solver implementation |
| [petty/verifier/](petty/verifier/) | Proof verification software |
| [petty/evidence/](petty/evidence/) | Recorded verification results |
| [methodology/](methodology/) | Workflow, algorithms, experiments, and compute costs |
| [5x5-supplement/](5x5-supplement/) | Baby and Jacobs–Meirovitz proofs, solvers, and verifiers |
| [LICENSE.md](LICENSE.md) | Licensing terms for software, documentation and proof data |

## Citation

If you use these results or the accompanying software, please see [CITATION.cff](CITATION.cff).

## Contact

I welcome independent verification, corrections, and information about any prior solutions I may have overlooked.

Michael Cunningham
