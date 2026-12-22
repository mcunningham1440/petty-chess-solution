# Project workflow

This is a narrative of the project from my human perspective. For details of how the agent approached the problem and an accounting of its costs, see [experiments.md](experiments.md), [algorithms.md](algorithms.md), and [compute-and-costs.md](compute-and-costs.md).

## Background

This project was intended as an experiment to see if modern frontier LLMs could achieve results in chess as impressive as those they have recently achieved in other verifiable domains like [pure math](https://www.anthropic.com/research/riemann-zeta) and games like [Snaky](https://github.com/openai/math/tree/main/preprints/Snaky-in-21-Maker-moves-September-25-2026) and [Quoridor](https://github.com/Not-Ethan/barricades). I had $250 in free NVIDIA Brev credits and wanted to throw them at an appropriately interesting problem. I was also willing to spend a few hundred additional dollars out-of-pocket, but not more than that. I used GPT-6.3 Astra as the agent through a ChatGPT Pro 100 subscription, upgrading to Pro 200 when my weekly usage ran out after Experiment 4.

Gardner and Mallett chess, each played on a 5x5 board, are, as far as I know, the largest variants of chess [solved](https://membres-lig.imag.fr/prost/MiniChessResolution/) without special rules that reduce complexity, e.g. [Los Alamos chess without White's queen](https://journals.sagepub.com/doi/10.3233/ICG-240247) and [antichess](https://journals.sagepub.com/doi/abs/10.3233/ICG-170017), which forces captures. Mhalla and Prost reported in their 2013 Gardner solution that most of their work was done on consumer-grade laptops, so I reasoned that an additional 10 years of Moore's Law could have brought a solution to a 5x6 chess game within reach of my 2023 MacBook Pro and some rented cloud compute. I decided that Petty chess was a logical next step.

I also, however, had a healthy respect for how quickly increases in board size and piece count can explode game tree complexity, so success was far from guaranteed. I'm an AI/ML engineer and was on my high school's chess team, but I have no professional background in advanced math or game theory. I'm also acutely aware that frontier models are now superhuman at solving mathematical problems. Therefore, I made a conscious decision to give Astra as much flexibility as possible and to dictate only very high-level strategy and resource constraints.

## Experiment 1

I initially gave Astra and a team of four subagents six hours to attempt a solution using only my laptop and up to $60 in Brev credits, accessed via its CLI (the same was later done with AWS). By the end of the run, it had proven that neither player could force mate within 16 moves, and completed endgame tables for up to six remaining pieces. I thought the progress was enough to justify a larger experiment.

## Experiment 2

This time, I authorized $100 in Brev credits and eight hours of runtime with four subagents. Unresolved positions under Black's strategy dropped from 53,818 to 19,199, but given that the remaining positions were expected to exponentially increase in difficulty, I realized that there was a substantial chance that the problem could be out of my budget.

## Smaller variants experiment

I decided to try solving some of the common variants of minichess, from smallest to largest, to get a rough sense of how difficulty grows with board size.

I gave Astra three hours and a $40 budget to solve Silverman 4x4, Microchess (4x5), Silverman 4x5, Baby (5x5), and Jacobs–Meirovitz (5x5) chess, in that order. Since Baby and Jacobs–Meirovitz were unsolved and used the same board size as Gardner and Mallett, whose solution was a significant result, solving them could be an achievement in itself.

The first three variants fell within minutes, while Baby and Jacobs–Meirovitz took a combined total of $5 of spend on CPUs and 40 minutes. Fitting a few models predicting compute requirements from board size gave me a ballpark range of a few CPU-years for Petty. I decided to continue trying.

## Experiment 3

This time, I wanted to see if adding GPU compute could help speed up the solution. CPUs are the usual workhorses of tree search problems like chess, but there's an existing body of literature on applying GPUs to specific sub-problems. I asked Astra to rent two L40S instances on Brev, as well as two CPU instances of its choice, and review prior publications on the use of GPUs in computational chess, giving it four hours to try promising approaches.

The agent found that significant speedups did occur on some problems like endgame table calculation, and that GPUs were a useful addition to its toolkit. Interestingly, though, it only briefly used them again during Experiment 6, but found that the endgame tables they were producing weren't cost-effective.

## Experiment 4

Encouraged by the GPU results, I instructed Astra to rent a high-RAM (r8g.48xlarge) and high-storage (i8ge.24xlarge) EC2 instance for four hours. The apparent speedups were more modest than what Astra reported for the GPUs, but the large lookup tables the high-RAM instance enabled were more generalizable and the agent ended up using them in all three of the remaining experiments.

## Experiment 5

By this time, the number of White positions open after 1.b3 was down from 226 to 65, and it seemed feasible to attempt a non-loss proof for White. I gave Astra all remaining $58 of Brev compute and $20 of AWS and instructed it to attempt a solution for White for six hours. I eventually extended this deadline and the agent verified that White could force at least a draw via 1.b3 after just over six hours. Remaining unresolved Black positions also fell from 9,083 to 4,663. I decided to push forward towards fully solving the game in spend-controlled steps in case the Black non-loss proof was harder than expected.

## Experiment 6

Astra was given a $50 combined budget and eight hours to advance the Black non-loss proof. By the end of the run, it had reduced the number of open positions for Black to 166.

## Experiment 7

Astra was given another $50 and six hours to complete the proof. As it approached a solution, I extended the time indefinitely and added $50 to the budget. It finished in 9 hours 21 minutes at a spend of $83.74.

## Sample prompt

This was the prompt I used for Experiment 5 and is typical of their wording. All prompts were human-written except for the clause on token conservation, which was adapted from one proposed by Astra.

> ## Goal
>
> Complete the white non-loss proof, while continuing to advance the full solution and experiment with algorithmic improvements.
>
> ## Time limit
>
> 6 hours
>
> ## Resources
>
> - Up to $58 in Brev compute
> - Up to $20 in AWS compute
> - 15% of weekly ChatGPT usage (use the get_usage_limits API to get the starting and running values)
> - As many or as few subagents as you wish, given the ChatGPT usage constraint
>
> Rent any EC2 instances on spot if at all possible, and shop around between regions to find the cheapest ones, but if interruptions are compromising your ability to use them effectively and you think they could still be cost-effective under on-demand prices, switch to on-demand.
>
> Save any data likely to be useful in future experiments in the existing S3 bucket.
>
> ## Instructions
>
> Attempt to complete the non-loss proof for white, while ensuring that your work also advances the full solution for both sides as much as possible. As always, you should also be seeking ways to improve efficiency. Our North Star is progress towards a completed proof per dollar of compute spend. Use whatever resources you deem optimal for explore-exploit.
>
> All time and budget limits are soft--do not be afraid to go slightly over if necessary.
>
> Conserve model tokens on routine work. Automate monitoring, scheduling, transfers and verification wherever possible. Batch independent operations and retrieve only relevant changes in output. When genuinely blocked on computation, use event-driven waits or sleep for 2–5 minutes. Do not let this guidance stop you from doing deep thinking about how to approach the problem, however. Prioritize intellectual/mathematical breakthroughs over brute force. Apply this guidance to your subagents as well.
>
> Be sure to close out all resources (except long-term storage) when you wrap up.
>
> If any critical issues occur that only I can unblock or urgent questions come up, email me at [redacted] any time.
>
> Calculate, fix, and report the stop time, and begin.
