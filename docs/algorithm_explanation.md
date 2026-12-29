# Mathematical & Algorithmic Explanation

> **Simulator Notice:** Grover Search Visualizer is an educational state-vector simulator running on classical hardware. It demonstrates Grover's *theoretical oracle query advantage* over classical linear search and does **not** provide physical quantum hardware acceleration.

---

## 1. Classical Linear Search

Given an unsorted search space of $N$ candidates indexed $0, 1, \dots, N-1$ with $M$ marked targets, classical **Linear Search** inspects candidates sequentially until it hits the first marked target (first-match stopping rule):
- **Best case:** $\mathcal{O}(1)$ — target is at index `0` (`1` check).
- **Target at index $k$:** exactly $k + 1$ candidate checks.
- **Average case (uniform random placement, $M \ge 1$):** $\mathbb{E}[Q] = \frac{N+1}{M+1}$ ($\approx N/2$ for $M = 1$).
- **Worst case / Missing target:** $\mathcal{O}(N)$ — checks all $N$ items.
- **Auxiliary space:** $\mathcal{O}(1)$.

---

## 2. Quantum State Representation

An $n$-qubit register spans $N = 2^n$ computational basis states $|0\rangle, |1\rangle, \dots, |N-1\rangle$:

$$|\psi\rangle = \sum_{i=0}^{N-1} a_i |i\rangle, \qquad a_i \in \mathbb{C}$$

According to Born's rule, measuring $|\psi\rangle$ yields basis state $|i\rangle$ with probability:

$$P(i) = |a_i|^2 = \operatorname{Re}(a_i)^2 + \operatorname{Im}(a_i)^2, \qquad \sum_{i=0}^{N-1} P(i) = 1$$

Grover's algorithm starts in an **equal superposition** where every state has identical amplitude and probability:

$$a_i^{(0)} = \frac{1}{\sqrt{N}}, \qquad P^{(0)}(i) = \frac{1}{N}$$

---

## 3. Phase Oracle ($U_\omega$)

The phase oracle marks target states by inverting their amplitude sign:

$$a_i \leftarrow \begin{cases} -a_i & \text{if } i \in \text{Targets} \\ a_i & \text{if } i \notin \text{Targets} \end{cases}$$

Because $|-a_i|^2 = |a_i|^2$, applying the oracle **does not immediately change any probability**. Instead, it lowers the global mean amplitude $\bar{a}$ and distinguishes targets from non-targets by phase.

---

## 4. Diffusion Operator ($U_s$ — Inversion About the Mean)

The diffusion operator $U_s = 2|s\rangle\langle s| - I$ reflects every amplitude across the mean amplitude $\bar{a}$:

$$\bar{a} = \frac{1}{N} \sum_{i=0}^{N-1} a_i, \qquad a_i' = 2\bar{a} - a_i$$

Crucially, $\bar{a}$ is computed **before** modifying any entry. Because marked target amplitudes became negative after the oracle, reflecting them across the positive mean $\bar{a}$ pushes them far above $\bar{a}$ (constructive interference), while non-target amplitudes move closer to zero (destructive interference).

Both $U_\omega$ and $U_s$ are unitary transformations, so $\sum_{i=0}^{N-1} |a_i|^2 = 1$ is preserved naturally without artificial renormalization.

---

## 5. Grover Iterations & Probability Amplification

Each Grover iteration executes **Oracle $\rightarrow$ Diffusion** once (counting `1` oracle query). Geometrically, each iteration rotates the state vector by $2\theta$ toward the marked subspace, where:

$$\theta = \arcsin\left(\sqrt{\frac{M}{N}}\right)$$

After $r$ iterations, the exact combined probability of measuring any marked target is:

$$P_{\text{success}}(r) = \sin^2\big((2r + 1)\theta\big)$$

Because $\sin^2(\cdot)$ is periodic, running too many iterations causes **overshoot** (probability drops back down). The approximate optimal iteration count for $0 < M < N$ is:

$$r_{\text{opt}} = \max\left(0,\; \operatorname{round}\left(\frac{\pi}{4}\sqrt{\frac{N}{M}} - \frac{1}{2}\right)\right)$$

### Worked Numerical Verification Examples
- **$N = 8, M = 1, r = 1$:** $P(1) = \sin^2(3\arcsin(1/\sqrt{8})) = \frac{25}{32} = \mathbf{0.78125}$ (optimal $r = 2$ gives $0.9453125$).
- **$N = 16, M = 1, r = 1$:** $P(1) = \sin^2(3\arcsin(1/4)) = \frac{121}{256} = \mathbf{0.47265625}$ (optimal $r = 3$ gives $0.9613189697$).
- **$N = 64, M = 1, r = 3$:** $P(3) = \sin^2(7\arcsin(1/8)) \approx \mathbf{0.591380}$ (optimal $r = 6$ peaks at $\mathbf{0.996586}$, then declines to $0.000071$ by $r = 12$).

---

## 6. Probabilistic Measurement (Prefix Sums + Binary Search)

To sample a basis state according to $P(i) = |a_i|^2$:
1. Build cumulative prefix sums $C(i) = \sum_{j=0}^{i} P(j)$ in **$\mathcal{O}(N)$** time and clamp $C(N-1) = 1.0$ after validating normalization.
2. Draw $x \sim \text{Uniform}[0, 1)$ via `std::mt19937`.
3. Locate the first index $i$ with $C(i) > x$ using `std::upper_bound` in **$\mathcal{O}(\log N)$** time (skipping zero-probability bins even when $x = 0$).

For $K$ repeated measurements on an unchanged register, `Measurement` caches $C$ keyed by `QuantumRegister::getVersion()`, reducing total cost to $\mathcal{O}(N + K \log N)$ while guaranteeing stale probabilities are never sampled after any register update.

---

## 7. Complexity Comparison: Quantum Query Model vs. Classical Simulator

| Metric | Classical Linear Search | Grover's Algorithm (Quantum Query Model) | Classical State-Vector Simulator |
| :--- | :--- | :--- | :--- |
| Worst-case / optimal queries | $\mathcal{O}(N)$ | $\mathcal{O}\left(\sqrt{N/M}\right)$ | Simulates $r \approx \frac{\pi}{4}\sqrt{N/M}$ oracle calls |
| Memory footprint | $\mathcal{O}(1)$ | $n = \log_2 N$ physical qubits | $\mathcal{O}(N)$ complex amplitudes (`16 * 2^n` bytes) |
| Classical CPU work | $\mathcal{O}(N)$ | N/A (requires quantum hardware) | $\mathcal{O}(N)$ per step, $\mathcal{O}(r \cdot N)$ total |
