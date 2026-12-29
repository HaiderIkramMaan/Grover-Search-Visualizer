"""Builds docs/Grover_Search_Visualizer_Project_Report.docx (requires python-docx).

Usage (from repository root):
    python docs/report/build_report.py
All figures are taken from the verified experiment output in data/results/*.csv
and the actual test runs (83/83 GoogleTest cases passing).
"""
from pathlib import Path

from docx import Document
from docx.enum.table import WD_TABLE_ALIGNMENT
from docx.enum.text import WD_ALIGN_PARAGRAPH, WD_BREAK
from docx.oxml import OxmlElement
from docx.oxml.ns import qn
from docx.shared import Pt, Inches, RGBColor

doc = Document()

# ---------- base styles ----------
sec = doc.sections[0]
sec.left_margin = sec.right_margin = Inches(1)
sec.top_margin = sec.bottom_margin = Inches(1)

normal = doc.styles["Normal"]
normal.font.name = "Times New Roman"
normal.font.size = Pt(12)
normal.paragraph_format.line_spacing = 1.3
normal.paragraph_format.space_after = Pt(6)

for name, size in (("Heading 1", 16), ("Heading 2", 14), ("Heading 3", 12)):
    st = doc.styles[name]
    st.font.name = "Times New Roman"
    st.font.size = Pt(size)
    st.font.bold = True
    st.font.color.rgb = RGBColor(0, 0, 0)


def para(text, bold=False, italic=False, align=None, size=None, space_after=None):
    p = doc.add_paragraph()
    r = p.add_run(text)
    r.bold = bold
    r.italic = italic
    if size:
        r.font.size = Pt(size)
    if align is not None:
        p.alignment = align
    else:
        p.alignment = WD_ALIGN_PARAGRAPH.JUSTIFY
    if space_after is not None:
        p.paragraph_format.space_after = Pt(space_after)
    return p


def bullets(items):
    for it in items:
        p = doc.add_paragraph(style="List Bullet")
        p.add_run(it)
        p.alignment = WD_ALIGN_PARAGRAPH.JUSTIFY


def numbered(items):
    for it in items:
        p = doc.add_paragraph(style="List Number")
        p.add_run(it)


def formula(text):
    p = doc.add_paragraph()
    p.alignment = WD_ALIGN_PARAGRAPH.CENTER
    r = p.add_run(text)
    r.italic = True
    r.font.name = "Cambria Math"
    r.font.size = Pt(12)


def code(text):
    for line in text.strip("\n").split("\n"):
        p = doc.add_paragraph()
        p.paragraph_format.space_after = Pt(0)
        p.paragraph_format.left_indent = Inches(0.3)
        r = p.add_run(line)
        r.font.name = "Consolas"
        r.font.size = Pt(9.5)
    doc.add_paragraph().paragraph_format.space_after = Pt(4)


def shade(cell, hex_fill):
    tcPr = cell._tc.get_or_add_tcPr()
    shd = OxmlElement("w:shd")
    shd.set(qn("w:val"), "clear")
    shd.set(qn("w:color"), "auto")
    shd.set(qn("w:fill"), hex_fill)
    tcPr.append(shd)


def table(rows, widths=None, caption=None):
    t = doc.add_table(rows=len(rows), cols=len(rows[0]))
    t.style = "Table Grid"
    t.alignment = WD_TABLE_ALIGNMENT.CENTER
    for i, row in enumerate(rows):
        for j, val in enumerate(row):
            c = t.cell(i, j)
            c.text = ""
            run = c.paragraphs[0].add_run(str(val))
            run.font.size = Pt(10.5)
            run.font.name = "Times New Roman"
            if i == 0:
                run.bold = True
                shade(c, "D9E2F3")
            if widths:
                c.width = Inches(widths[j])
    if caption:
        cp = doc.add_paragraph()
        cp.alignment = WD_ALIGN_PARAGRAPH.CENTER
        r = cp.add_run(caption)
        r.italic = True
        r.font.size = Pt(10.5)
    else:
        doc.add_paragraph()


def page_break():
    doc.add_paragraph().add_run().add_break(WD_BREAK.PAGE)


# ---------- title page ----------
for _ in range(3):
    doc.add_paragraph()
para("PROJECT REPORT", bold=True, align=WD_ALIGN_PARAGRAPH.CENTER, size=14)
para("GROVER SEARCH VISUALIZER", bold=True, align=WD_ALIGN_PARAGRAPH.CENTER, size=26, space_after=4)
para("Seeing How a Quantum Search Algorithm Beats Linear Search",
     italic=True, align=WD_ALIGN_PARAGRAPH.CENTER, size=15)
doc.add_paragraph()
para("A classical C++17 simulation of Grover's quantum search algorithm with an interactive "
     "SFML 3 visualization and query-complexity analysis",
     align=WD_ALIGN_PARAGRAPH.CENTER, size=12)
for _ in range(4):
    doc.add_paragraph()
table([
    ["Course", "Data Structures and Algorithms (DSA)"],
    ["Submitted by", "______________________________"],
    ["Registration / Roll No.", "______________________________"],
    ["Submitted to", "______________________________"],
    ["Department / Institution", "______________________________"],
    ["Date of submission", "______________________________"],
], widths=[2.3, 4.0])
para("Repository: https://github.com/HaiderIkramMaan/Grover-Search-Visualizer",
     align=WD_ALIGN_PARAGRAPH.CENTER, size=11)
page_break()

# ---------- abstract ----------
doc.add_heading("Abstract", level=1)
para("Searching an unstructured collection of N items requires O(N) queries on a classical computer. "
     "Grover's quantum search algorithm reduces the number of oracle queries to O(sqrt(N/M)) for M marked "
     "items, a quadratic improvement. The mechanism, amplitude amplification, is difficult to grasp from "
     "equations alone. This project implements a modular C++17 simulator of Grover's algorithm together with "
     "an interactive SFML 3 desktop visualizer that displays how the probability of each basis state "
     "changes after every iteration.")
para("The simulator stores the quantum state as a std::vector<std::complex<double>>, applies the phase oracle "
     "and the inversion-about-the-mean diffusion operator in place without N x N matrices, and compares the "
     "result with a classical linear search. A measurement module samples outcomes using prefix sums and binary "
     "search. Three reproducible experiments (probability versus iterations, query scaling, and multiple "
     "marked targets) export their results to CSV. The implementation is verified by 83 GoogleTest cases, all "
     "of which pass, and the simulated probabilities agree with the closed-form theory to within 1e-9.")
para("The program is a classical simulation. It illustrates the theoretical oracle-query advantage of "
     "Grover's algorithm and explicitly reports the classical simulator work, O(r*N), separately. It does not "
     "claim real quantum hardware speedup.")
para("Keywords: Grover's algorithm, quantum search, linear search, amplitude amplification, state-vector "
     "simulation, query complexity, prefix sums, binary search, C++17, SFML.", italic=True)
page_break()

# ---------- contents ----------
doc.add_heading("Table of Contents", level=1)
toc = [
    "1. Introduction",
    "2. Problem Statement and Objectives",
    "3. Background and Theory",
    "4. System Design and Architecture",
    "5. Implementation Details",
    "6. Complexity Analysis",
    "7. Graphical User Interface",
    "8. Experiments and Results",
    "9. Testing and Verification",
    "10. Limitations",
    "11. Future Work",
    "12. Conclusion",
    "13. References",
    "Appendix A: Build and Run Instructions",
    "Appendix B: Project Directory Structure",
    "Appendix C: Sample CSV Output",
]
for line in toc:
    p = doc.add_paragraph(line)
    p.paragraph_format.space_after = Pt(2)
page_break()

# ---------- 1 intro ----------
doc.add_heading("1. Introduction", level=1)
para("Searching is one of the most fundamental problems studied in Data Structures and Algorithms. When "
     "data has no exploitable structure (it is unsorted and unindexed) the best a classical algorithm can do "
     "is to inspect items one by one. This is linear search, whose worst case grows proportionally with the "
     "number of items N.")
para("In 1996 Lov Grover showed that a quantum computer can search such an unstructured space using only "
     "about (pi/4)*sqrt(N) oracle queries, which is a quadratic speedup over the classical bound. This result "
     "is important because it is provably optimal for unstructured search and because it demonstrates "
     "concretely how quantum interference can be exploited.")
para("This project builds a software tool that makes the behaviour of Grover's algorithm visible. It "
     "simulates the quantum state on an ordinary computer, runs Grover iterations step by step, draws the "
     "probability of every candidate item, and compares the number of queries needed with classical linear "
     "search.")
doc.add_heading("1.1 Scope and Honest Positioning", level=2)
para("The application is a classical state-vector simulator. The quantum state of n qubits requires 2^n "
     "complex numbers, and every simulated iteration touches all of them. Consequently the simulator performs "
     "O(N) work per Grover iteration. What the tool demonstrates is the query complexity, that is, the number of "
     "times the oracle is consulted. It does not show, and does not claim, a real-time speedup over linear "
     "search on the same machine.")

# ---------- 2 problem ----------
doc.add_heading("2. Problem Statement and Objectives", level=1)
doc.add_heading("2.1 Problem Statement", level=2)
para("Given an unstructured database of N = 2^n items, of which M are marked as targets, find a marked "
     "item. Classically this takes O(N) queries in the worst case. The problem addressed by this project is "
     "to build an educational, correct and testable tool that shows how Grover's algorithm finds a marked item "
     "in O(sqrt(N/M)) oracle queries, and to quantify the difference against classical linear search.")
doc.add_heading("2.2 Objectives", level=2)
numbered([
    "Simulate n-qubit quantum state vectors accurately using std::complex<double> without constructing "
    "N x N matrices.",
    "Implement the phase oracle, the diffusion operator and the Grover iteration loop.",
    "Implement classical linear search with an explicit query counter as the baseline.",
    "Compute theoretical success probabilities and optimal iteration counts and check the simulator against them.",
    "Implement probabilistic measurement using prefix sums and binary search.",
    "Visualize probability amplification interactively with SFML 3.",
    "Provide three reproducible experiments with CSV export.",
    "Keep the code modular and verify it with automated tests.",
])

# ---------- 3 background ----------
doc.add_heading("3. Background and Theory", level=1)
doc.add_heading("3.1 Classical Linear Search", level=2)
para("Linear search examines candidates in order 0, 1, ..., N-1 and stops at the first marked item. If the "
     "first target is at index k, it makes k + 1 checks. The best case is 1 check, the worst case is N "
     "checks, and when a single target is uniformly placed the average is about N/2 checks. For M targets "
     "placed uniformly at random the expected number of checks to the first hit is (N + 1)/(M + 1). The "
     "auxiliary space is O(1).")
doc.add_heading("3.2 Quantum State Representation", level=2)
para("A register of n qubits has N = 2^n computational basis states |0>, |1>, ..., |N-1>. Its state is a "
     "vector of complex amplitudes:")
formula("|psi> = sum over i of a_i |i>,   a_i in C")
para("By Born's rule, measuring the register returns state i with probability")
formula("P(i) = |a_i|^2 = Re(a_i)^2 + Im(a_i)^2,   and   sum of P(i) = 1")
para("Grover's algorithm starts from the equal superposition in which every amplitude is identical:")
formula("a_i = 1 / sqrt(N),   P(i) = 1 / N")
doc.add_heading("3.3 The Phase Oracle", level=2)
para("The oracle recognizes marked states and flips the sign of their amplitudes:")
formula("a_i  ->  -a_i   if i is marked;     a_i  ->  a_i   otherwise")
para("Because |-a_i|^2 = |a_i|^2, the oracle does not change any probability by itself. It encodes the "
     "marking in the phase, which the next step converts into a change in magnitude.")
doc.add_heading("3.4 The Diffusion Operator", level=2)
para("Diffusion reflects every amplitude about the mean amplitude:")
formula("mean = (1/N) * sum of a_i ,      a_i'  =  2 * mean - a_i")
para("The mean must be computed from the original amplitudes before any entry is modified. After the oracle "
     "the marked amplitudes are negative and lower the mean slightly. Reflecting about the mean therefore "
     "pushes marked amplitudes well above the mean (constructive interference) and moves unmarked amplitudes "
     "slightly down (destructive interference). Both operators are unitary, so the total probability stays "
     "equal to 1 without any renormalization.")
doc.add_heading("3.5 Grover Iterations and Success Probability", level=2)
para("One Grover iteration is the oracle followed by diffusion and costs exactly one oracle query. "
     "Geometrically each iteration rotates the state by 2*theta toward the marked subspace, where")
formula("theta = arcsin( sqrt(M / N) )")
para("After r iterations the probability of measuring a marked state is")
formula("P(r) = sin^2( (2r + 1) * theta )")
para("Because the sine is periodic, running too many iterations makes the probability fall again "
     "(overshoot). The approximate optimal number of iterations for 0 < M < N is")
formula("r_opt = max( 0, round( (pi/4) * sqrt(N / M) - 1/2 ) )")
para("The boundary cases M = 0 (nothing to amplify, P = 0) and M = N (every state is marked, P = 1) are "
     "handled separately with r_opt = 0, and the formula is not applied blindly to them.")
doc.add_heading("3.6 Worked Numerical Examples", level=2)
table([
    ["N", "M", "r", "P(r) from theory", "Comment"],
    ["8", "1", "1", "0.78125 (25/32)", "after one iteration"],
    ["8", "1", "2", "0.9453125 (121/128)", "optimal for N = 8"],
    ["16", "1", "1", "0.47265625 (121/256)", "after one iteration"],
    ["16", "1", "3", "0.9613189697", "optimal for N = 16"],
    ["64", "1", "3", "0.591380", "mid-way"],
    ["64", "1", "6", "0.996586", "optimal for N = 64"],
], widths=[0.6, 0.6, 0.6, 2.4, 2.2], caption="Table 1: Theoretical success probabilities (all reproduced by the simulator within 1e-9)")

# ---------- 4 design ----------
doc.add_heading("4. System Design and Architecture", level=1)
para("The project follows a layered architecture in which the simulation engine has no dependency on the "
     "graphics library. This allows the algorithm to be tested headlessly and keeps responsibilities clearly "
     "separated.")
table([
    ["Module", "Classes", "Responsibility"],
    ["core", "QuantumState, QuantumRegister, SearchSpace",
     "Own the state vector and the set of marked targets"],
    ["algorithms", "Oracle, DiffusionOperator, GroverAlgorithm, LinearSearch",
     "Apply Grover's operators and the classical baseline"],
    ["analysis", "ProbabilityCalculator, TheoreticalModel, ComplexityAnalyzer, Measurement, Experiment",
     "Probabilities, theory, complexity comparison, sampling, experiments"],
    ["utils", "Constants, InputValidator, CSVExporter",
     "Configuration, input validation, CSV export"],
    ["visualization", "Application, MainWindow, ProbabilityChart, ControlPanel, StatisticsPanel, UIComponents",
     "SFML 3 user interface"],
], widths=[1.1, 2.7, 2.7], caption="Table 2: Modules and responsibilities")
doc.add_heading("4.1 Design Principles", level=2)
bullets([
    "Single source of truth: QuantumRegister owns the only amplitude vector. No other class stores a copy of "
    "the full state, including the GUI.",
    "Dependencies flow downward (visualization to analysis to algorithms to core); there are no circular "
    "dependencies.",
    "The library gsv_engine does not link SFML. The GUI library gsv_visualization depends on it.",
    "Application can be constructed without a window (headless mode) so the controller logic is unit-testable.",
    "main.cpp only creates an Application and runs it.",
])
doc.add_heading("4.2 Build Targets", level=2)
table([
    ["Target", "Type", "Purpose"],
    ["gsv_engine", "static library", "core, algorithms, analysis and utils (no SFML)"],
    ["gsv_visualization", "static library", "SFML GUI; links gsv_engine and SFML"],
    ["GroverSearchVisualizer", "executable", "desktop application"],
    ["GroverExperiments", "executable", "command-line runner for Experiments A, B and C"],
    ["GroverSearchTests", "executable", "76 engine, analysis and integration tests"],
    ["GroverVisualizationTests", "executable", "7 headless GUI/controller tests"],
], widths=[2.0, 1.3, 3.2], caption="Table 3: CMake targets")
doc.add_heading("4.3 Data Flow", level=2)
para("User input (mouse or keyboard) is turned into a ControlAction by ControlPanel. Application executes the "
     "action on the engine (for example GroverAlgorithm::step()), then pushes read-only references to the "
     "updated register into ProbabilityChart and StatisticsPanel, which obtain their numbers from "
     "ProbabilityCalculator, TheoreticalModel and ComplexityAnalyzer. The GUI therefore never reimplements "
     "any quantum mathematics.")

# ---------- 5 implementation ----------
doc.add_heading("5. Implementation Details", level=1)
doc.add_heading("5.1 Data Structures", level=2)
table([
    ["Data structure", "Used in", "Reason"],
    ["std::vector<std::complex<double>>", "QuantumRegister",
     "Contiguous storage of N amplitudes; cache-friendly; O(1) indexed access"],
    ["std::unordered_set<std::size_t>", "SearchSpace",
     "O(1) average lookup, insertion and removal; prevents duplicate targets"],
    ["std::vector<double> (prefix sums)", "Measurement",
     "Cumulative distribution enabling O(log N) sampling"],
    ["sf::VertexArray", "ProbabilityChart",
     "Batched bar geometry rebuilt only when data or layout changes"],
], widths=[2.3, 1.5, 2.7], caption="Table 4: Data structures")
doc.add_heading("5.2 Core Classes", level=2)
para("QuantumState is a small value object holding a basis index and a finite complex amplitude; its "
     "probability is std::norm(amplitude). QuantumRegister allocates 2^n amplitudes after validating that "
     "1 <= n <= 20, which prevents integer overflow and unreasonable memory use, and initializes them to "
     "1/sqrt(N). It never silently renormalizes after an update; an explicit normalize() method is provided "
     "instead. It also keeps a revision counter, version_, that increases on every modification so that "
     "cached data derived from it can be invalidated cheaply. SearchSpace stores n, N and the marked indices "
     "and validates every index against N.")
doc.add_heading("5.3 Oracle and Diffusion", level=2)
para("The oracle iterates only over the marked indices and negates those amplitudes (O(M) time, O(1) extra "
     "space), incrementing its query counter once per call. The diffusion operator first computes the complex "
     "mean in one pass and then rewrites every amplitude as 2*mean - a_i in a second pass, giving O(N) time and "
     "O(1) auxiliary space. Neither operator builds a matrix. Pseudocode for one Grover iteration:")
code("""
step():
    oracle.apply(register, searchSpace)      # flip sign of marked amplitudes, queries += 1
    mean = (1/N) * sum(register[i])          # computed BEFORE any change
    for i in 0 .. N-1:
        register[i] = 2*mean - register[i]   # inversion about the mean
    iterationCount += 1
""")
doc.add_heading("5.4 Linear Search", level=2)
para("LinearSearch scans candidates in index order, increments a counter on every check, and stops at the "
     "first marked candidate. It returns whether a target was found, the index, and the number of checks, and "
     "offers variants for a single target and for a custom candidate list.")
doc.add_heading("5.5 Measurement by Prefix Sums and Binary Search", level=2)
para("To sample a state with probability P(i), Measurement builds the cumulative distribution "
     "C(i) = P(0) + ... + P(i), draws x uniformly from [0, 1) with std::mt19937, and uses std::upper_bound to "
     "find the first C(i) greater than x. Using upper_bound ensures that states of probability zero are never "
     "chosen, even when x = 0. The last cumulative value is clamped to 1.0 after normalization is verified, to "
     "absorb floating-point rounding.")
code("""
Probabilities:  [0.10, 0.20, 0.30, 0.40]
Prefix sums C:  [0.10, 0.30, 0.60, 1.00]
x = 0.45  ->  first C(i) > 0.45 is 0.60  ->  state 2
""")
para("Building the prefix array is O(N); each sample from an already built array is O(log N). The table is "
     "cached together with the register's version number, so it is rebuilt automatically if any amplitude "
     "changes and a stale distribution can never be sampled. A fixed seed makes results reproducible.")
doc.add_heading("5.6 Analysis Classes", level=2)
bullets([
    "ProbabilityCalculator: state probability, full distribution, marked-state probability and "
    "unmarked-state probability, all computed directly from the register.",
    "TheoreticalModel: theta, P(r) and r_opt with explicit handling of M = 0 and M = N.",
    "ComplexityAnalyzer: classical worst and average queries, Grover oracle queries, the query reduction "
    "ratio, and the classical simulator work r*N, kept separate from the quantum query count.",
])
doc.add_heading("5.7 CSV Export and Input Validation", level=2)
para("CSVExporter writes a fixed header and one row per experiment record using std::ofstream, escapes "
     "fields containing commas, quotes or newlines according to RFC 4180, creates missing parent directories, "
     "and throws on I/O errors instead of failing silently. InputValidator checks that the qubit count is "
     "within 1 to 12 for the GUI and parses target lists such as \"2, 5, 7\", rejecting negative numbers, "
     "non-numeric text, overflow and out-of-range indices.")

# ---------- 6 complexity ----------
doc.add_heading("6. Complexity Analysis", level=1)
para("Let N = 2^n, M the number of marked targets, r the number of Grover iterations and K the number of "
     "measurement samples.")
table([
    ["Operation", "Time", "Space"],
    ["Initialize QuantumRegister", "O(N)", "O(N)"],
    ["Oracle", "O(M), at most O(N)", "O(1)"],
    ["Diffusion", "O(N)", "O(1)"],
    ["One Grover iteration", "O(N)", "O(1)"],
    ["r iterations (simulator work)", "O(r * N)", "O(N)"],
    ["Classical linear search", "O(1) best, O(N) average and worst", "O(1)"],
    ["Prefix-sum construction", "O(N)", "O(N)"],
    ["One sample from a built prefix array", "O(log N)", "O(1)"],
    ["K samples on an unchanged register", "O(N + K log N)", "O(N)"],
    ["Grover oracle queries (quantum model)", "O(sqrt(N / M))", "n qubits"],
], widths=[3.2, 2.2, 1.1], caption="Table 5: Complexity of the main operations")
doc.add_heading("6.1 Quantum Query Complexity versus Simulator Cost", level=2)
para("Three different quantities must not be confused. (1) Classical linear search needs O(N) queries. "
     "(2) Grover's algorithm on a quantum computer needs O(sqrt(N/M)) oracle queries. (3) Our classical "
     "simulator must update all N amplitudes for each simulated iteration, so it performs O(r*N) work, "
     "approximately O(N*sqrt(N/M)) in total. The application displays all three side by side and warns that "
     "it demonstrates query theory, not a wall-clock speedup.")

# ---------- 7 GUI ----------
doc.add_heading("7. Graphical User Interface", level=1)
para("The interface is built with SFML 3.0.1 using a dark scientific theme and runs at 60 frames per second. "
     "The window is resizable and the layout is recomputed on resize. It contains four regions.")
bullets([
    "Probability chart: one bar per basis state for N <= 64, and 64 lossless range bins for larger spaces "
    "(up to N = 4096) so that no state or target is omitted. Marked targets are green, the last measured state "
    "has an amber outline, a 0-100% scale is drawn, and hovering a bar shows its exact probability.",
    "Control panel: Next Iteration, Run, Pause, Reset, Measure and Run Classical Search buttons; a qubit "
    "stepper (1 to 12); a target-index text box with validation messages; and buttons to run Experiments A, B "
    "and C and to export CSV, with a progress bar.",
    "Statistics panel: n, N, M, current iteration, approximate optimal iterations, theoretical and simulated "
    "success probability, Grover oracle queries, classical search checks, and the last measurement.",
    "Algorithm comparison band: classical O(N), Grover O(sqrt(N/M)) and simulator work O(r*N), with the "
    "number of oracle queries used so far.",
])
table([
    ["Control", "Shortcut", "Behaviour"],
    ["Next Iteration", "N / Right", "Executes exactly one Grover iteration and refreshes all panels"],
    ["Run", "Space", "Steps automatically every 0.65 s without freezing the window"],
    ["Pause", "Space", "Stops auto-stepping and keeps the current state"],
    ["Reset", "R", "Restores equal superposition and counters; keeps qubits and targets"],
    ["Measure", "M", "Samples one state with Measurement and reports whether it is a target"],
    ["Run Classical Search", "C", "Runs LinearSearch and shows the index and number of checks"],
    ["Apply", "Enter", "Validates and atomically installs a new qubit count and target set"],
], widths=[1.6, 1.0, 3.9], caption="Table 6: Interactive controls")
para("When the user applies a new configuration it is validated first. If it is invalid, an error is shown "
     "and the existing simulation is left untouched; if valid, the search space, register and counters are "
     "recreated together so the old state never remains partially active. Experiments run one step per frame "
     "on the main thread, so the event loop stays responsive and the register is never accessed concurrently.")
para("Note: screenshots of the running application should be inserted here before submission "
     "(run build\\GroverSearchVisualizer.exe and capture the window).", italic=True)

# ---------- 8 experiments ----------
doc.add_heading("8. Experiments and Results", level=1)
para("All experiments use 2000 measurement trials per configuration and random seed 42, so they are "
     "reproducible. In every row the simulated probability equals the theoretical value to the printed "
     "precision; the empirical rate is a sampling estimate and varies slightly.")
doc.add_heading("8.1 Experiment A: Success Probability versus Iterations (N = 64, M = 1)", level=2)
table([
    ["r", "Theoretical", "Simulated", "Empirical (hits/2000)"],
    ["0", "0.015625", "0.015625", "0.0175 (35)"],
    ["1", "0.134827", "0.134827", "0.1345 (269)"],
    ["2", "0.343895", "0.343895", "0.3690 (738)"],
    ["3", "0.591380", "0.591380", "0.5790 (1158)"],
    ["4", "0.816377", "0.816377", "0.8250 (1650)"],
    ["5", "0.963515", "0.963515", "0.9635 (1927)"],
    ["6 (optimal)", "0.996586", "0.996586", "0.9975 (1995)"],
    ["7", "0.907449", "0.907449", "0.9010 (1802)"],
    ["8", "0.718042", "0.718042", "0.7370 (1474)"],
    ["9", "0.474976", "0.474976", "0.4870 (974)"],
    ["10", "0.238068", "0.238068", "0.2345 (469)"],
    ["11", "0.065620", "0.065620", "0.0580 (116)"],
    ["12", "0.000071", "0.000071", "0.0000 (0)"],
], widths=[1.3, 1.6, 1.6, 2.0], caption="Table 7: Experiment A results")
para("The probability grows from 1.6% to a maximum of 99.66% at the optimal iteration r = 6, then decreases "
     "again as the state rotates past the target, confirming the oscillation predicted by "
     "sin^2((2r + 1)*theta). It is therefore important to stop at the optimal iteration.")
doc.add_heading("8.2 Experiment B: Query Scaling as N Grows (M = 1)", level=2)
table([
    ["Qubits", "N", "Classical worst-case queries", "Grover oracle queries",
     "P(r_opt)", "Simulator work (r*N)"],
    ["4", "16", "16", "3", "0.961319", "48"],
    ["6", "64", "64", "6", "0.996586", "384"],
    ["8", "256", "256", "12", "0.999947", "3,072"],
    ["10", "1024", "1024", "25", "0.999461", "25,600"],
], widths=[0.7, 0.7, 1.5, 1.3, 1.0, 1.3], caption="Table 8: Experiment B results")
para("Classical queries grow linearly with N, while Grover's oracle queries grow with sqrt(N): quadrupling N "
     "roughly doubles r. At N = 1024 the oracle is consulted 25 times instead of up to 1024. The last column "
     "shows that the classical simulator nevertheless performs more work than linear search would, which is "
     "expected and is the reason the program does not claim a runtime speedup.")
doc.add_heading("8.3 Experiment C: Multiple Marked Targets (N = 256)", level=2)
table([
    ["M", "Optimal Grover queries", "Theoretical P", "Empirical P (2000 trials)", "Simulator work"],
    ["1", "12", "0.999947", "1.0000", "3,072"],
    ["2", "8", "0.995620", "0.9960", "2,048"],
    ["4", "6", "0.996586", "0.9965", "1,536"],
    ["8", "4", "0.999182", "0.9975", "1,024"],
], widths=[0.5, 1.6, 1.3, 1.9, 1.2], caption="Table 9: Experiment C results")
para("As the number of marked items grows, fewer iterations are needed (12, 8, 6, 4), consistent with "
     "O(sqrt(N/M)). Each configuration was run on a freshly initialized register.")
doc.add_heading("8.4 Measurement Statistical Verification", level=2)
para("A register prepared with exact probabilities [0.10, 0.20, 0.30, 0.40] was measured 20,000 times with a "
     "fixed seed, and every empirical frequency agreed with its target within 0.02 (more than five standard "
     "errors). A four-qubit register with two targets after its optimal iterations was measured 5,000 times, "
     "and the empirical hit rate matched the computed success probability within 0.025.")

# ---------- 9 testing ----------
doc.add_heading("9. Testing and Verification", level=1)
para("Automated tests use GoogleTest v1.16.0 and are run through CTest. The final run executed 83 tests, of "
     "which 83 passed and none failed (76 in GroverSearchTests and 7 in GroverVisualizationTests). The code "
     "compiles with no warnings under -Wall -Wextra -Wpedantic using GCC 15.2.0.")
table([
    ["Area", "What is checked"],
    ["QuantumState / QuantumRegister", "Constructor validation, N = 2^n, 1/sqrt(N) amplitudes, "
     "normalization, invalid qubit counts and indices"],
    ["SearchSpace", "Target add/remove/lookup, duplicates, invalid indices, empty set"],
    ["Oracle / Diffusion", "Sign flip only on targets, probabilities unchanged, correct mean and inversion, "
     "complex amplitudes, norm preserved, diffusion is an involution"],
    ["GroverAlgorithm", "Oracle-then-diffusion order, counters, reset, zero and all targets, theory match for "
     "N = 8, 16, 64 and multiple targets"],
    ["LinearSearch", "Targets at first, middle and last index, missing target, query counts, first-match rule"],
    ["ProbabilityCalculator / TheoreticalModel / ComplexityAnalyzer",
     "Marked and unmarked probabilities, closed-form values, optimal iterations, edge cases"],
    ["Measurement", "Prefix sums, binary-search intervals, fixed-seed reproducibility, statistical agreement, "
     "cache invalidation, invalid distributions"],
    ["CSVExporter / Experiment", "Header and rows, RFC 4180 escaping, append safety, experiments A, B and C, "
     "invalid parameters, temporary files only"],
    ["InputValidator", "Qubit limits, target-list parsing, overflow and range errors"],
    ["Integration / GUI logic", "Benchmark probabilities, 1-qubit and 12-qubit pipelines (50 iterations at "
     "N = 4096), peak-then-decline in Experiment A, button actions, atomic configuration, chart data "
     "consistency, responsive layout"],
], widths=[2.2, 4.3], caption="Table 10: Test coverage")
para("Mathematical verification: the simulated marked-state probability equals the theoretical value "
     "sin^2((2r+1)*theta) to within 1e-9 for N = 8, 16, 64, multiple-target cases and N = 4096 after 50 "
     "iterations, and total probability remained 1 within 1e-9 with no forced renormalization.")
para("GUI verification: the application was launched, showed the window titled \"Grover Search Visualizer\", "
     "stayed responsive, and exited cleanly with code 0 when the window was closed. Button logic, "
     "configuration changes and experiments were verified through the headless tests. Visual appearance and "
     "mouse interaction should be inspected on screen by running the executable.")

# ---------- 10-12 ----------
doc.add_heading("10. Limitations", level=1)
bullets([
    "A state vector of n qubits needs 16*2^n bytes and O(2^n) work per iteration, so the GUI is limited to "
    "12 qubits (N = 4096) and the engine to 20.",
    "The model is ideal and noise-free; there is no decoherence or gate error.",
    "For N > 64 the chart groups states into 64 lossless bins instead of showing every bar.",
    "The program reports query counts, not real quantum hardware performance, and wall-clock time is not "
    "evidence of quantum speedup.",
    "No font file or screenshots are bundled; the application falls back to system fonts.",
])
doc.add_heading("11. Future Work", level=1)
bullets([
    "Zoom and pan into grouped bins to inspect individual states for large N.",
    "A geometric view of the state rotating by 2*theta in the plane of the marked and unmarked components.",
    "A noise model to compare ideal and noisy amplification.",
    "Exporting charts as images, and bundling a font and screenshots.",
])
doc.add_heading("12. Conclusion", level=1)
para("The project delivers a complete, tested simulator of Grover's search algorithm with an interactive "
     "visualization. The simulated probabilities match the analytical formula, the experiments reproduce the "
     "expected rise, peak and overshoot of the success probability, and the query comparison shows the "
     "quadratic reduction from 1024 classical queries to 25 oracle queries at N = 1024. By reporting the "
     "O(r*N) simulation cost next to the O(sqrt(N/M)) query count, the tool teaches the algorithm without "
     "overstating what a classical simulation can show. The work also applied core DSA ideas: hash sets for "
     "constant-time membership, prefix sums with binary search for sampling, in-place linear passes, and "
     "complexity analysis.")

# ---------- 13 refs ----------
doc.add_heading("13. References", level=1)
numbered([
    "L. K. Grover, \"A fast quantum mechanical algorithm for database search,\" Proceedings of the 28th "
    "Annual ACM Symposium on Theory of Computing (STOC), pp. 212-219, 1996.",
    "M. A. Nielsen and I. L. Chuang, Quantum Computation and Quantum Information, 10th Anniversary Edition, "
    "Cambridge University Press, 2010.",
    "M. Boyer, G. Brassard, P. Hoyer and A. Tapp, \"Tight bounds on quantum searching,\" Fortschritte der "
    "Physik, vol. 46, no. 4-5, pp. 493-505, 1998.",
    "T. H. Cormen, C. E. Leiserson, R. L. Rivest and C. Stein, Introduction to Algorithms, 4th ed., MIT Press, 2022.",
    "SFML 3 documentation, https://www.sfml-dev.org/",
    "GoogleTest documentation, https://google.github.io/googletest/",
    "CMake documentation, https://cmake.org/documentation/",
])
page_break()

# ---------- appendices ----------
doc.add_heading("Appendix A: Build and Run Instructions", level=1)
para("Requirements: CMake 3.28 or newer, a C++17 compiler (tested with GCC 15.2.0), Ninja, Git and an internet "
     "connection on the first configuration so that SFML 3.0.1 and GoogleTest v1.16.0 can be fetched.")
para("Configure and build:", bold=True)
code("""
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build --parallel
""")
para("If several MinGW installations exist on Windows, pass the 64-bit compiler, resource compiler and "
     "Ninja paths explicitly (see README.md).")
para("Run:", bold=True)
code("""
.\\build\\GroverSearchVisualizer.exe      # interactive desktop application
.\\build\\GroverExperiments.exe           # experiments A, B, C -> data/results/*.csv
ctest --test-dir build --output-on-failure   # all 83 tests
""")

doc.add_heading("Appendix B: Project Directory Structure", level=1)
code("""
Grover-Search-Visualizer/
  .github/workflows/build.yml      CI build and test
  include/  core/ algorithms/ analysis/ visualization/ utils/    headers
  src/      core/ algorithms/ analysis/ visualization/ utils/    sources, main.cpp
  tests/                           GoogleTest suites
  experiments/run_experiments.cpp  command-line experiment runner
  data/results/                    generated CSV files
  assets/fonts, assets/icons       optional resources
  docs/                            architecture, algorithm, user guide, report, presentation
  CMakeLists.txt  README.md  LICENSE  .gitignore
""")

doc.add_heading("Appendix C: Sample CSV Output", level=1)
para("Columns of experiment_b_query_scaling.csv: experiment_name, qubits, search_space_size, "
     "marked_targets, grover_iteration, theoretical_success_probability, simulated_success_probability, "
     "grover_oracle_queries, classical_query_count, simulator_work_units, measurement_trials, "
     "successful_measurements, empirical_success_rate, notes.")
code("""
Experiment_B_Query_Scaling,6,64,1,6,0.9965856808,0.9965856808,6,64,384,2000,1995,0.9975000000,...
Experiment_B_Query_Scaling,10,1024,1,25,0.9994612447,0.9994612447,25,1024,25600,2000,1996,0.9980000000,...
""")

# ---------- page numbers in footer ----------
footer_p = sec.footer.paragraphs[0]
footer_p.alignment = WD_ALIGN_PARAGRAPH.CENTER
run = footer_p.add_run()
for tag, text in (("begin", None), (None, "PAGE"), ("end", None)):
    if tag:
        el = OxmlElement("w:fldChar")
        el.set(qn("w:fldCharType"), tag)
    else:
        el = OxmlElement("w:instrText")
        el.set(qn("xml:space"), "preserve")
        el.text = text
    run._r.append(el)

out = Path(__file__).resolve().parent.parent / "Grover_Search_Visualizer_Project_Report.docx"
doc.save(out)
print(f"Saved {out}")
