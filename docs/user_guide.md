# User Guide — Grover Search Visualizer

## 1. Launching the Application

From the repository root after building with CMake:

```powershell
.\build\GroverSearchVisualizer.exe
```

*(On Linux/macOS: `./build/GroverSearchVisualizer`)*

The application opens a resizable desktop window (`1360x860` default, 60 FPS cap) initialized to **4 qubits ($N = 16$)** with marked target `{5}` in uniform equal superposition ($P(i) = 6.25\%$).

---

## 2. Dashboard Layout

1. **Top Header Bar:** Displays the application title, classical-simulator notice, and live mode pill (`INTERACTIVE READY` or `AUTO-RUNNING`).
2. **Probability Distribution Chart:** Displays bar heights proportional to $P(i) = |a_i|^2$:
   - **Emerald Green bars:** Marked target state(s) (or grouped bins containing a target).
   - **Blue bars:** Unmarked basis states.
   - **Amber outline:** Most recently measured basis state.
   - **Hover any bar:** Displays exact basis state index (or bin range `[start..end]`) and exact probability in the chart header.
   - For $N \le 64$, every basis state is drawn as an individual bar. For $N > 64$ ($7\text{--}12$ qubits), all $N$ states are partitioned into **64 lossless range bins** so total probability remains `100%` and no state or target is omitted.
3. **Control Panel & Configuration (Middle-Left):** Simulation execution buttons, qubit/target configuration, and Phase 5 experiment runner.
4. **Simulation Statistics (Middle-Right):** Real-time display of $n$, $N$, $M$, iteration $r$, approximate optimal $r_{\text{opt}}$, theoretical $P(r)$, simulated $P_{\text{marked}}$, Grover oracle queries, classical scan queries, and latest measurement / linear search outcomes.
5. **Algorithm Comparison (Bottom Band):** Side-by-side comparison of Classical Linear Search ($\mathcal{O}(N)$), Grover Quantum Query Model ($\mathcal{O}(\sqrt{N/M})$), and Classical Simulator Work ($\mathcal{O}(r \cdot N)$).

---

## 3. Configuring Qubits and Target States

1. Click **`-`** or **`+`** next to `Qubits` to select between **1 and 12 qubits** ($N = 2$ to $N = 4096$).
2. Click inside the **`Targets`** input box and enter one or more non-negative target indices separated by commas or spaces (for example: `5` or `2, 5, 7`).
3. Click **`Apply`** (or press `Enter` while the target box is focused).
   - If input is valid, the search space, quantum register, and counters are atomically reinitialized.
   - If input is invalid (e.g., out of range $\ge N$, negative, or non-numeric), a red validation message explains the error and your existing simulation remains untouched.

---

## 4. Running Iterations, Measurement, and Classical Search

| Control | Keyboard Shortcut | Behavior |
| :--- | :---: | :--- |
| **`Next Iteration`** | `N` or `Right Arrow` | Executes one Grover iteration (Oracle + Diffusion) and updates all charts and statistics |
| **`Run`** | `Space` | Automatically advances Grover iterations at a smooth `0.65s` interval |
| **`Pause`** | `Space` | Stops auto-stepping while preserving the current quantum state |
| **`Reset`** | `R` | Restores uniform superposition and resets iteration/query counters while keeping your configured qubits & targets |
| **`Measure`** | `M` | Draws one probabilistic sample via `Measurement` and highlights whether a target was hit |
| **`Run Classical Search`** | `C` | Executes classical `LinearSearch` on the current search space and displays exact candidate check count |
| **Close Window (`X`)** | `Esc` | Exits cleanly |

*(Keyboard shortcuts are automatically ignored while typing inside the `Targets` input box.)*

---

## 5. Running Experiments and Exporting CSV Results

Inside the **Phase 5 Experiments & CSV Export** section of the Control Panel:
- **`Exp A: Prob/Iter`**: Runs $N = 64, M = 1$ from $r = 0$ to $r = 12$ incrementally across frames without freezing the UI.
- **`Exp B: Scaling`**: Runs $n \in \{4, 6, 8, 10\}$ ($N = 16, 64, 256, 1024$) at optimal Grover iterations.
- **`Exp C: Multi-M`**: Runs $N = 256$ with $M \in \{1, 2, 4, 8\}$ marked targets.
- **`Export CSV`**: Saves the completed experiment table to `data/results/` (`experiment_a_probability_vs_iterations.csv`, `experiment_b_query_scaling.csv`, or `experiment_c_multiple_targets.csv`), ready to open in Excel, LibreOffice Calc, or Google Sheets.

You can also run all three experiments headlessly from the command line:

```powershell
.\build\GroverExperiments.exe
```

---

## 6. Custom Font Configuration (Optional)

The application automatically checks `assets/fonts/` first for any `.ttf` or `.otf` font file before falling back to standard OS system fonts (`Segoe UI` / `Arial` on Windows, `DejaVu Sans` on Linux, `Arial` on macOS). To use a custom font, copy any `.ttf` file into `assets/fonts/` and relaunch.
