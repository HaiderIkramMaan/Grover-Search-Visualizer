# Architecture Overview

## 1. Design Philosophy

**Grover Search Visualizer** is structured into five strictly decoupled C++17 modules so that quantum simulation, search algorithms, mathematical analysis, measurement, and experiment logic remain **100% independent of SFML**.

Key architectural invariants:
- **Single Source of Truth:** `QuantumRegister` owns the only `std::vector<std::complex<double>>` amplitude array. `QuantumState`, `GroverAlgorithm`, `ProbabilityCalculator`, `Measurement`, `ProbabilityChart`, and `StatisticsPanel` never duplicate the full state vector.
- **No Circular Dependencies:** Dependency arrows flow strictly downward: `visualization -> analysis -> algorithms -> core`, with `utils` providing leaf utilities (`Constants`, `InputValidator`, `CSVExporter`).
- **Headless Testability:** `gsv_engine` has zero GUI links, and `Application(false)` runs all controller, configuration, experiment, and chart-sync workflows headlessly in GoogleTest without creating an OS window.

---

## 2. Module Responsibilities

### `core` (`include/core/`, `src/core/`)
- **`QuantumState`**: Lightweight value object pairing a basis-state index with a validated finite `std::complex<double>` amplitude and Born-rule probability `std::norm(amplitude)`.
- **`QuantumRegister`**: Owns the $N = 2^n$ complex amplitude vector (`1 <= n <= 20`), enforces overflow-safe $2^n$ computation, provides uniform superposition initialization, non-silent amplitude updates, explicit `normalize()`, and a monotonic `version_` counter (`getVersion()`) for $\mathcal{O}(1)$ cache-staleness detection.
- **`SearchSpace`**: Stores $n$, $N = 2^n$, and unique marked target indices in `std::unordered_set<std::size_t>` ($\mathcal{O}(1)$ average lookup) with sorted vector export (`getTargets()`) and zero-copy set access (`getTargetSet()`).

### `algorithms` (`include/algorithms/`, `src/algorithms/`)
- **`Oracle`**: Validates compatibility with `QuantumRegister` and negates amplitudes of marked target states in $\mathcal{O}(M)$ time without changing individual probabilities, counting oracle queries accurately.
- **`DiffusionOperator`**: Computes complex mean amplitude $\bar{a}$ first, then performs in-place inversion $a_i' = 2\bar{a} - a_i$ in $\mathcal{O}(N)$ time and $\mathcal{O}(1)$ auxiliary space without $N \times N$ matrices.
- **`GroverAlgorithm`**: Coordinates `Oracle -> DiffusionOperator -> ++iterationCount` on external references (`QuantumRegister&`, `const SearchSpace&`), tracking iteration and oracle query counts and supporting clean resets.
- **`LinearSearch`**: Classical sequential baseline with an explicit first-match stopping rule, single-target/search-space/custom-candidate scans, and query counters.

### `analysis` (`include/analysis/`, `src/analysis/`)
- **`ProbabilityCalculator`**: Computes state, full-distribution, marked-target, and unmarked-state probabilities directly from `QuantumRegister` without artificial normalization.
- **`TheoreticalModel`**: Evaluates closed-form $\theta = \arcsin(\sqrt{M/N})$, $P(r) = \sin^2((2r+1)\theta)$, and optimal iteration count $r_{\text{opt}}$ with explicit boundary handling for $M = 0$ and $M = N$.
- **`ComplexityAnalyzer`**: Produces `ComplexityComparison` records explicitly separating classical $\mathcal{O}(N)$ worst/average queries, Grover $\mathcal{O}(\sqrt{N/M})$ oracle queries, and classical CPU simulator work $\mathcal{O}(r \cdot N)$.
- **`Measurement`**: Implements Born-rule probabilistic sampling using `std::mt19937`, $\mathcal{O}(N)$ prefix-sum construction, $\mathcal{O}(\log N)$ `std::upper_bound` lookup, and version-keyed cache invalidation.
- **`Experiment`**: Coordinates reproducible Experiments A, B, and C with optional CSV export.

### `visualization` (`include/visualization/`, `src/visualization/`)
- **`UIComponents`**: Dark scientific `UITheme`, portable font discovery (`assets/fonts/` then OS fallbacks), reusable `UIButton`, `UIPanel`, and `UITextField`, and numeric formatters.
- **`ProbabilityChart`**: Syncs directly from `ProbabilityCalculator` & `QuantumRegister`, draws direct bars ($N \le 64$) or 64 lossless range bins ($N > 64$), reuses persistent `sf::VertexArray` geometry, highlights targets and last measured states, and provides mouse-hover readouts.
- **`ControlPanel`**: Interactive buttons (`Next Iteration`, `Run`, `Pause`, `Reset`, `Measure`, `Run Classical Search`), qubit stepper, validated target input field, and incremental Experiment A/B/C + `Export CSV` controls.
- **`StatisticsPanel`**: Displays an immutable `StatisticsSnapshot` populated strictly from engine and analysis classes without duplicating math formulas.
- **`MainWindow`**: Owns the SFML 3 `sf::RenderWindow` (60 FPS), computes responsive non-overlapping `LayoutRegions` on window resize, and renders the header bar and 3-column Algorithm Comparison panel using cached shapes.
- **`Application`**: Coordinates the event loop, timed auto-stepping, atomic configuration changes, non-freezing incremental experiments, and view synchronization.

### `utils` (`include/utils/`, `src/utils/`)
- **`Constants`**: Centralized window dimensions, frame rate, default qubit/target values, and GUI qubit limits (`1–12`).
- **`InputValidator`**: Validates qubit bounds, candidate indices, and comma/whitespace-separated multi-target text input safely against overflow or invalid tokens.
- **`CSVExporter`**: Writes and appends `ExperimentRecord` rows with RFC 4180 escaping, configurable decimal precision, parent-directory creation, and strict stream error checking.

---

## 3. Data Flow Diagram

```text
User Input (Mouse / Keyboard)
        │
        ▼
  ControlPanel ──(ControlAction)──► Application (Controller)
                                        │
        ┌───────────────────────────────┼───────────────────────────────┐
        ▼                               ▼                               ▼
  InputValidator                 gsv_engine Core                 Experiment / CSVExporter
  (validate config)      QuantumRegister + SearchSpace           (incremental 1 step/frame)
                         GroverAlgorithm (Oracle + Diffusion)
                         LinearSearch + Measurement
                                        │
                                        ▼ (const references)
                         ProbabilityCalculator / TheoreticalModel / ComplexityAnalyzer
                                        │
                                        ▼
               ProbabilityChart + StatisticsPanel + MainWindow (Algorithm Comparison)
```

---

## 4. CMake Targets

- **`gsv_engine`** (`STATIC`): `core`, `algorithms`, `analysis`, `utils` — zero SFML links.
- **`gsv_visualization`** (`STATIC`): `visualization` — links `gsv_engine`, `SFML::Graphics`, `SFML::Window`, `SFML::System`.
- **`GroverSearchVisualizer`** (Executable): thin `src/main.cpp` linking `gsv_visualization`.
- **`GroverExperiments`** (Executable): `experiments/run_experiments.cpp` linking `gsv_engine`.
- **`GroverSearchTests`** (Executable): engine, analysis, validator, and integration GoogleTest suites linking `gsv_engine` + `GTest::gtest_main`.
- **`GroverVisualizationTests`** (Executable): headless GUI/controller GoogleTest suite linking `gsv_visualization` + `GTest::gtest_main`.
