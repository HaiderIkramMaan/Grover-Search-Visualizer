# Grover Search Visualizer

**Seeing How a Quantum Search Algorithm Beats Linear Search**

---

## 1. Project Overview

**Grover Search Visualizer** is a modular C++17 desktop application and experimental benchmark suite that simulates **Grover's Quantum Search Algorithm** and compares its theoretical oracle query complexity against classical **Linear Search**.

> **Important Scientific Disclaimer:** This application is a **classical state-vector simulator** executing on standard CPU hardware. It visualizes amplitude amplification and compares *theoretical oracle query counts* ($\mathcal{O}(\sqrt{N/M})$ vs. $\mathcal{O}(N)$), while explicitly tracking its own classical simulation work ($\mathcal{O}(r \cdot N)$). It does **not** perform physical quantum computation or claim real-world wall-clock quantum speedup.

---

## 2. Problem Statement

Searching an unstructured database of $N = 2^n$ items for $M$ marked targets requires $\mathcal{O}(N)$ worst-case queries on a classical computer. Grover's quantum algorithm achieves a quadratic reduction to $\mathcal{O}(\sqrt{N/M})$ oracle queries through iterative phase inversion and amplitude amplification—a mechanism that is difficult to build intuition for from equations alone without observing how probability amplitudes evolve, peak, and oscillate across iterations.

## 3. Project Objectives

- Simulate $n$-qubit quantum state vectors accurately using C++17 `std::complex<double>` arithmetic without constructing $N \times N$ matrices.
- Visualize step-by-step probability amplification, target highlighting, and Born-rule probabilistic measurement in real time using SFML 3.x.
- Provide an honest, quantitative comparison between classical Linear Search queries, Grover oracle queries, and classical CPU simulator work.
- Run reproducible experiments (Experiments A, B, and C) and export RFC 4180 CSV datasets for external analysis.
- Enforce strict modular separation and high test coverage through GoogleTest and CTest.

---

## 4. Features

- **Core Quantum State Engine:** `QuantumState`, `QuantumRegister` (single source of truth for `std::vector<std::complex<double>>`, monotonic state revision counter, explicit normalization), and `SearchSpace` ($O(1)$ average multi-target lookup with deduplication).
- **Grover's Algorithm & Classical Baseline:** In-place phase `Oracle`, $\mathcal{O}(N)$ `DiffusionOperator` (inversion about the mean), `GroverAlgorithm` coordinator with query/iteration counters, and classical `LinearSearch` with first-match stopping and candidate check counting.
- **Analytical & Statistical Modules:** `ProbabilityCalculator`, closed-form `TheoreticalModel`, `ComplexityAnalyzer` (separating quantum query complexity from classical simulator work), and `Measurement` using $\mathcal{O}(N)$ prefix-sum construction + $\mathcal{O}(\log N)$ `std::upper_bound` binary-search sampling with automatic cache invalidation.
- **Interactive SFML 3.x Desktop GUI:**
  - Responsive 4-band dark scientific dashboard (`ProbabilityChart`, `ControlPanel`, `StatisticsPanel`, and `Algorithm Comparison` band).
  - Direct per-state bars for $N \le 64$ and lossless 64-bin exhaustive grouping for $N = 128 \dots 4096$ with live hover inspection.
  - Interactive `Next Iteration`, `Run` (timed auto-stepping), `Pause`, `Reset`, `Measure`, `Run Classical Search`, qubit stepper (`1–12`), validated multi-target text input, and keyboard shortcuts.
- **Built-in Experiments & CSV Export:** Run Experiments A, B, and C incrementally inside the GUI (without freezing the event loop) or headlessly via `GroverExperiments`, and export results to `data/results/*.csv` with RFC 4180 escaping.

---

## 5. Technologies Used

- **Language:** C++17 (`CMAKE_CXX_STANDARD 17`, `CMAKE_CXX_EXTENSIONS OFF`)
- **GUI Framework:** [SFML 3.0.1](https://github.com/SFML/SFML) (`SFML::Graphics`, `SFML::Window`, `SFML::System`)
- **Testing Framework:** [GoogleTest v1.16.0](https://github.com/google/googletest) + CTest
- **Build System:** CMake `>= 3.28` with pinned `FetchContent` dependencies
- **Verified Local Toolchain (Windows):** GCC `15.2.0` (MinGW-w64) + Ninja `1.13.2` + CMake `4.5.1`
- **CI/CD:** GitHub Actions (`.github/workflows/build.yml` on Windows and Ubuntu 24.04)

---

## 6. Architecture Overview

The repository enforces a strict 5-layer architecture where the simulation library (`gsv_engine`) has **zero SFML dependencies**:

- `include/core/`, `src/core/`: `QuantumState`, `QuantumRegister`, `SearchSpace`
- `include/algorithms/`, `src/algorithms/`: `Oracle`, `DiffusionOperator`, `GroverAlgorithm`, `LinearSearch`
- `include/analysis/`, `src/analysis/`: `ProbabilityCalculator`, `TheoreticalModel`, `ComplexityAnalyzer`, `Measurement`, `Experiment`
- `include/visualization/`, `src/visualization/`: `Application`, `MainWindow`, `ProbabilityChart`, `ControlPanel`, `StatisticsPanel`, `UIComponents`
- `include/utils/`, `src/utils/`: `Constants`, `InputValidator`, `CSVExporter`
- `experiments/`: Standalone CLI experiment runner (`run_experiments.cpp`)
- `tests/`: Unit, visualization, and end-to-end integration test suites

See [docs/architecture.md](docs/architecture.md) for the full module diagram and data-flow specification.

---

## 7. Data Structures Used

| Data Structure | Location | Purpose & Advantage |
| :--- | :--- | :--- |
| `std::vector<std::complex<double>>` | `QuantumRegister` | Contiguous $\mathcal{O}(N)$ storage of complex state amplitudes (cache-friendly, single source of truth) |
| `std::unordered_set<std::size_t>` | `SearchSpace` | $\mathcal{O}(1)$ average-time target lookup, insertion, removal, and automatic deduplication |
| `std::vector<double>` (prefix sums) | `Measurement` | Cumulative distribution $C(i) = \sum_{j \le i} P(j)$ enabling $\mathcal{O}(\log N)$ binary-search sampling via `std::upper_bound` |
| `sf::VertexArray` (`Triangles` / `Lines`) | `ProbabilityChart` | Batched GPU geometry reused across frames without per-frame shape allocations |

---

## 8. Algorithms Implemented

1. **Uniform Superposition Initialization:** Sets $a_i = 1 / \sqrt{N}$ for all $i \in [0, N)$.
2. **Grover Phase Oracle ($U_\omega$):** Flips $a_i \leftarrow -a_i$ for marked targets in $\mathcal{O}(M)$ time without altering probabilities directly.
3. **Grover Diffusion Operator ($U_s$):** Computes complex mean $\bar{a} = \frac{1}{N}\sum a_i$ first, then applies $a_i' = 2\bar{a} - a_i$ in place in $\mathcal{O}(N)$ time and $\mathcal{O}(1)$ auxiliary space.
4. **Classical Linear Search:** Sequential scan over candidate indices using a first-match stopping rule with exact candidate check counting.
5. **Prefix-Sum Binary-Search Sampling:** Builds $C(i)$ in $\mathcal{O}(N)$ once per register revision (`QuantumRegister::getVersion()`) and draws each sample in $\mathcal{O}(\log N)$.

---

## 9. Mathematical Explanation

For $n$ qubits ($N = 2^n$ states) and $M$ marked targets ($0 \le M \le N$):

$$a_i^{(0)} = \frac{1}{\sqrt{N}}, \qquad P(i) = |a_i|^2 = \operatorname{Re}(a_i)^2 + \operatorname{Im}(a_i)^2$$

$$\theta = \arcsin\left(\sqrt{\frac{M}{N}}\right), \qquad P_{\text{success}}(r) = \sin^2\big((2r + 1)\theta\big)$$

$$r_{\text{opt}} = \max\left(0,\; \operatorname{round}\left(\frac{\pi}{4}\sqrt{\frac{N}{M}} - \frac{1}{2}\right)\right) \quad (0 < M < N)$$

Boundary cases $M = 0$ (no targets to amplify, $P(r) = 0$) and $M = N$ (all states already marked, $P(r) = 1$) are handled explicitly with $r_{\text{opt}} = 0$.

See [docs/algorithm_explanation.md](docs/algorithm_explanation.md) for worked examples ($N = 8, 16, 64$).

---

## 10. Time and Space Complexity

Let $N = 2^n$, $M$ be the marked target count, $r$ be the number of Grover iterations, and $K$ be the number of repeated measurement trials:

| Operation | Time Complexity | Space Complexity |
| :--- | :--- | :--- |
| Initialize `QuantumRegister` | $\mathcal{O}(N)$ | $\mathcal{O}(N)$ (`16 * N` bytes) |
| `Oracle::apply` | $\mathcal{O}(M)$ ($\mathcal{O}(N)$ worst-case) | $\mathcal{O}(1)$ auxiliary |
| `DiffusionOperator::apply` | $\mathcal{O}(N)$ | $\mathcal{O}(1)$ auxiliary |
| One Grover iteration (`step`) | $\mathcal{O}(N)$ | $\mathcal{O}(1)$ auxiliary |
| $r$ Grover iterations (classical simulator work) | $\mathcal{O}(r \cdot N)$ | $\mathcal{O}(N)$ register |
| Theoretical quantum oracle queries (optimal) | $\mathcal{O}\left(\sqrt{N / M}\right)$ | $n$ qubits (quantum model) |
| Classical `LinearSearch` | $\mathcal{O}(1)$ best, $\mathcal{O}(N)$ avg/worst | $\mathcal{O}(1)$ auxiliary |
| Prefix-sum construction (`buildPrefixSums`) | $\mathcal{O}(N)$ | $\mathcal{O}(N)$ cache |
| Repeated measurement sampling ($K$ samples, unchanged register) | $\mathcal{O}(\log N)$ per sample ($\mathcal{O}(N + K \log N)$ total) | $\mathcal{O}(N)$ cache |

---

## 11. Installation Prerequisites

- **CMake** `3.28` or newer
- **C++17 compiler** (GCC / MinGW-w64 11+, Clang 14+, or Visual Studio 2022 MSVC)
- **Ninja** (recommended) or platform generator
- **Git** and internet access on the first CMake configure (to fetch pinned SFML `3.0.1` and GoogleTest `v1.16.0` via `FetchContent`)
- On Linux (Ubuntu/Debian): `libxrandr-dev libxcursor-dev libxi-dev libudev-dev libfreetype-dev libgl1-mesa-dev`

---

## 12. Build Instructions

### Standard Cross-Platform Build (Compiler & Ninja on `PATH`)

```bash
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build --parallel
```

### Windows PowerShell (Explicit MinGW-w64 & Ninja Paths)

If multiple MinGW installations exist on Windows `PATH`, pass the 64-bit GCC/Ninja paths explicitly:

```powershell
$env:PATH = "C:\Program Files\JetBrains\CLion 2026.2.2\bin\mingw\bin;C:\Program Files\JetBrains\CLion 2026.2.2\bin\ninja\win\x64;$env:PATH"

cmake -S . -B build -G Ninja `
  -DCMAKE_BUILD_TYPE=Release `
  -DCMAKE_C_COMPILER="C:/Program Files/JetBrains/CLion 2026.2.2/bin/mingw/bin/gcc.exe" `
  -DCMAKE_CXX_COMPILER="C:/Program Files/JetBrains/CLion 2026.2.2/bin/mingw/bin/g++.exe" `
  -DCMAKE_RC_COMPILER="C:/Program Files/JetBrains/CLion 2026.2.2/bin/mingw/bin/windres.exe" `
  -DCMAKE_MAKE_PROGRAM="C:/Program Files/JetBrains/CLion 2026.2.2/bin/ninja/win/x64/ninja.exe"

cmake --build build --parallel
```

---

## 13. Execution Instructions

### Launch the Interactive Desktop Visualizer

```powershell
.\build\GroverSearchVisualizer.exe
```

*(On Linux/macOS: `./build/GroverSearchVisualizer`)*

See [docs/user_guide.md](docs/user_guide.md) for controls, keyboard shortcuts, and custom font configuration.

### Run Standalone Experiments (CLI)

```powershell
.\build\GroverExperiments.exe
```

Generates CSV outputs in `data/results/`.

---

## 14. Testing Instructions

Run the complete test suite via **CTest**:

```bash
ctest --test-dir build --output-on-failure
```

Or run the **GoogleTest** executables directly:

```powershell
.\build\GroverSearchTests.exe
.\build\GroverVisualizationTests.exe
```

---

## 15. Experiment Descriptions

1. **Experiment A — Success Probability vs. Iterations (`N = 64, M = 1`, `r = 0..12`):** Demonstrates probability rising from `0.015625` at $r = 0$ to its peak `0.996586` at $r_{\text{opt}} = 6$, followed by oscillatory overshoot down to `0.000071` at $r = 12$. Exports `data/results/experiment_a_probability_vs_iterations.csv`.
2. **Experiment B — Query Scaling as $N$ Grows (`n = 4, 6, 8, 10`; `N = 16, 64, 256, 1024`; `M = 1`):** Compares classical worst-case queries (`16, 64, 256, 1024`) against optimal Grover oracle queries (`3, 6, 12, 25`) while recording classical simulator work (`48, 384, 3072, 25600`) separately. Exports `data/results/experiment_b_query_scaling.csv`.
3. **Experiment C — Effect of Multiple Marked Targets (`N = 256`; `M = 1, 2, 4, 8`):** Shows optimal Grover oracle queries decreasing strictly (`12 -> 8 -> 6 -> 4`) as $M$ increases, with theoretical, simulated, and empirical measurement rates agreeing closely. Exports `data/results/experiment_c_multiple_targets.csv`.

---

## 16. Screenshots

No pre-captured screenshot images are bundled in this repository yet. After building, run `.\build\GroverSearchVisualizer.exe` to capture and add screenshots under `docs/images/` (e.g., initial uniform superposition, peak probability amplification at $r_{\text{opt}}$, and multi-target grouped view at $n = 10$).

---

## 17. Limitations

- **Classical Exponential Memory & Work:** State-vector storage grows as $\mathcal{O}(2^n)$ (`16 * 2^n` bytes) and each iteration requires $\mathcal{O}(2^n)$ classical operations; therefore, the interactive GUI enforces a practical cap of **12 qubits** ($N = 4096$), while the core engine supports up to **20 qubits** ($N = 1,048,576$).
- **Idealized Noise-Free Model:** Simulates ideal noiseless unitary gates without physical decoherence or gate-error models.
- **Large-$N$ Chart Grouping:** For $N > 64$, the probability chart uses 64 lossless range bins (preserving total probability `1.0` and target indicators without omitting states) rather than per-pixel horizontal scrolling.
- **Bundled Font:** `assets/fonts/` ships empty by default and falls back cleanly to standard OS fonts; place any `.ttf`/`.otf` file in `assets/fonts/` to override.

---

## 18. Future Improvements

- Interactive zoom/pan drill-down from 64-bin grouped views into individual basis states for $N > 64$.
- 2D geometric rotation visualizer showing the state vector rotating by $2\theta$ in the $\{|s'\rangle, |\omega\rangle\}$ plane.
- Noise/depolarizing channel simulation toggle to compare ideal vs. noisy Grover amplification.
- Exporting charts directly as PNG images alongside CSV datasets.

---

## 19. References

1. L. K. Grover, *"A fast quantum mechanical algorithm for database search,"* Proceedings of the 28th Annual ACM Symposium on Theory of Computing (STOC), pp. 212–219, 1996.
2. M. A. Nielsen and I. L. Chuang, *Quantum Computation and Quantum Information*, 10th Anniversary Edition, Cambridge University Press, 2010.
3. M. Boyer, G. Brassard, P. Høyer, and A. Tapp, *"Tight bounds on quantum searching,"* Fortschritte der Physik, 46(4–5), pp. 493–505, 1998.
4. SFML 3 Documentation — https://www.sfml-dev.org/
5. GoogleTest Documentation — https://google.github.io/googletest/

---

## License

Released under the [MIT License](LICENSE).
