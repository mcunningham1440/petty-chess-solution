# Compute and costs

The cloud compute cost of finding and verifying the Petty chess draw was estimated at **$376**. Across seven runs, about **15,945 vCPU-hours** were rented on CPU-only machines and **5 GPU-hours** on NVIDIA L40S instances. Benchmarks, unsuccessful searches and proof verification were included in the estimate. The 5×5 proofs are accounted for separately below.

## Petty chess by run

| Run | Main work | vCPU-hours | EC2 Spot (USD) | Brev (USD) | Total (USD) |
|---|---|---:|---:|---:|---:|
| 01 | Initial opening search and endgame tables | 1,104.0 | — | 38.87 | 38.87 |
| 02 | Extended opening search | 3,455.6 | — | 100.19 | 100.19 |
| 03 | CPU and GPU benchmarks and endgame proofs | 622.5 | — | 25.42 | 25.42 |
| 04 | Memory and storage experiments | 1,105.5 | 25.32 | 3.01 | 28.33 |
| 05 | White non-loss proof after 1.b3 | 2,955.1 | 17.92 | 44.69 | 62.61 |
| 06 | Search for Black defenses | 1,517.0 | 36.62 | — | 36.62 |
| 07 | Completion of Black’s proof and verification of both strategies | 5,185.7 | 70.79 | 12.95 | 83.74 |
| **Total** | | **15,945.4** | **150.65** | **225.13** | **375.78** |

## How compute and costs were estimated

For each CPU-only instance, the advertised vCPU count was multiplied by the rental duration. Startup, data transfers and idle time were included, so actual CPU usage was lower than the rented capacity. Because different processors were used, equal amounts of work per vCPU-hour cannot be assumed.

Costs were grouped by rental provider. Direct AWS rentals were listed under EC2 Spot. AWS and Google Cloud machines rented through Brev were listed under Brev, along with the L40S rentals in runs 03 and 04. CPUs attached to GPU instances were excluded from the vCPU-hour totals.

Costs were estimated from recorded rental intervals, hourly quotes and Spot price histories. For some runs, shutdown times were approximate. Per-run costs were rounded before being added together. The estimates were not reconciled against invoices. Local hardware, model usage, storage, network charges and taxes were excluded.

## Petty chess verification requirements

The draw can be [fully verified](../petty/VERIFICATION.md) from 41.6 GB of proof data without repeating the search. Across [25 separate tape replays](../petty/evidence/replay/), a total of **46.4 minutes** of wall time was recorded. Downloads, compilation and the endgame table check were excluded from that figure. Peak resident memory use was measured at 100.8 GiB.

For a fresh verification, several hours should be allowed on a Linux machine with 256 GiB of RAM and 80 GB of temporary disk space.

## 5×5 supplement

One AWS `m8g.48xlarge` instance with 192 vCPUs and 768 GB of RAM was rented through Brev at $7.39 per hour. The two proofs were found and checked with that server and a local 12-core Mac with 36 GiB of RAM.

| Variant | Time to proof | Rental time | vCPU-hours | Compute (USD) |
|---|---:|---:|---:|---:|
| [Baby](../5x5-supplement/BABY.md#resources) | 18 min 37 s | 18 min 30 s | 59.2 | 2.28 |
| [Jacobs–Meirovitz](../5x5-supplement/JACOBS.md#time-and-resources) | 22 min 32 s | 23 min 47 s | 76.1 | 2.93 |
| **Shared rental** | — | 42 min 17 s | 135.3 | 5.21 |

Rental time was allocated to Baby from the initial request through verification of both sides. The remaining time through confirmed shutdown was allocated to Jacobs–Meirovitz. Startup and cleanup were included in the **$5.21** estimate. Local compute and storage were excluded.
