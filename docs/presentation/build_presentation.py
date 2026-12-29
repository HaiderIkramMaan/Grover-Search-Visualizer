"""Builds docs/Grover_Search_Visualizer_Presentation.pptx (requires python-pptx).

Usage (from repository root):
    python docs/presentation/build_presentation.py
All numbers come from the verified experiment output (data/results/*.csv).
"""
from pathlib import Path

from pptx import Presentation
from pptx.chart.data import CategoryChartData
from pptx.dml.color import RGBColor
from pptx.enum.chart import XL_CHART_TYPE, XL_LEGEND_POSITION
from pptx.enum.shapes import MSO_SHAPE
from pptx.enum.text import PP_ALIGN, MSO_ANCHOR
from pptx.util import Inches, Pt

BG = RGBColor(11, 17, 32)
PANEL = RGBColor(19, 28, 49)
BORDER = RGBColor(45, 59, 85)
CYAN = RGBColor(56, 189, 248)
GREEN = RGBColor(52, 211, 153)
AMBER = RGBColor(245, 158, 11)
WHITE = RGBColor(241, 245, 249)
GREY = RGBColor(148, 163, 184)

prs = Presentation()
prs.slide_width = Inches(13.333)
prs.slide_height = Inches(7.5)
BLANK = prs.slide_layouts[6]
slide_no = [0]


def add_text(slide, text, x, y, w, h, size=18, color=WHITE, bold=False,
             align=PP_ALIGN.LEFT, anchor=MSO_ANCHOR.TOP):
    box = slide.shapes.add_textbox(Inches(x), Inches(y), Inches(w), Inches(h))
    tf = box.text_frame
    tf.word_wrap = True
    tf.vertical_anchor = anchor
    p = tf.paragraphs[0]
    p.alignment = align
    r = p.add_run()
    r.text = text
    r.font.size = Pt(size)
    r.font.bold = bold
    r.font.color.rgb = color
    r.font.name = "Segoe UI"
    return box


def add_bullets(slide, items, x, y, w, h, size=20, color=WHITE, gap=8):
    box = slide.shapes.add_textbox(Inches(x), Inches(y), Inches(w), Inches(h))
    tf = box.text_frame
    tf.word_wrap = True
    for i, item in enumerate(items):
        p = tf.paragraphs[0] if i == 0 else tf.add_paragraph()
        p.space_after = Pt(gap)
        r = p.add_run()
        r.text = "\u25B8  " + item
        r.font.size = Pt(size)
        r.font.color.rgb = color
        r.font.name = "Segoe UI"
    return box


def rect(slide, x, y, w, h, fill=PANEL, line=BORDER):
    s = slide.shapes.add_shape(MSO_SHAPE.RECTANGLE, Inches(x), Inches(y), Inches(w), Inches(h))
    s.fill.solid()
    s.fill.fore_color.rgb = fill
    s.line.color.rgb = line
    s.shadow.inherit = False
    return s


def new_slide(title, subtitle=None):
    slide = prs.slides.add_slide(BLANK)
    slide_no[0] += 1
    slide.background.fill.solid()
    slide.background.fill.fore_color.rgb = BG
    bar = slide.shapes.add_shape(MSO_SHAPE.RECTANGLE, 0, 0, Inches(0.18), prs.slide_height)
    bar.fill.solid()
    bar.fill.fore_color.rgb = CYAN
    bar.line.fill.background()
    add_text(slide, title, 0.6, 0.35, 12, 0.8, size=32, bold=True)
    if subtitle:
        add_text(slide, subtitle, 0.6, 1.05, 12, 0.5, size=16, color=GREY)
    add_text(slide, f"Grover Search Visualizer  |  {slide_no[0]}", 9.3, 7.0, 3.8, 0.35,
             size=11, color=GREY, align=PP_ALIGN.RIGHT)
    return slide


def card(slide, x, y, w, h, heading, body, accent=CYAN, body_size=15):
    rect(slide, x, y, w, h)
    add_text(slide, heading, x + 0.2, y + 0.12, w - 0.4, 0.5, size=18, color=accent, bold=True)
    add_text(slide, body, x + 0.2, y + 0.7, w - 0.4, h - 0.8, size=body_size, color=WHITE)


def table(slide, rows, x, y, w, h, col_widths=None, size=14):
    shape = slide.shapes.add_table(len(rows), len(rows[0]), Inches(x), Inches(y), Inches(w), Inches(h))
    tbl = shape.table
    if col_widths:
        for i, cw in enumerate(col_widths):
            tbl.columns[i].width = Inches(cw)
    for r, row in enumerate(rows):
        for c, val in enumerate(row):
            cell = tbl.cell(r, c)
            cell.fill.solid()
            cell.fill.fore_color.rgb = CYAN if r == 0 else (PANEL if r % 2 else BG)
            tf = cell.text_frame
            tf.text = str(val)
            para = tf.paragraphs[0]
            para.runs[0].font.size = Pt(size)
            para.runs[0].font.bold = (r == 0)
            para.runs[0].font.name = "Segoe UI"
            para.runs[0].font.color.rgb = BG if r == 0 else WHITE
    return tbl


def style_chart(chart, title):
    chart.has_title = True
    chart.chart_title.text_frame.text = title
    run = chart.chart_title.text_frame.paragraphs[0].runs[0]
    run.font.size = Pt(16)
    run.font.color.rgb = WHITE
    chart.has_legend = True
    chart.legend.position = XL_LEGEND_POSITION.BOTTOM
    chart.legend.include_in_layout = False
    chart.legend.font.color.rgb = WHITE
    chart.legend.font.size = Pt(12)
    for axis in (chart.category_axis, chart.value_axis):
        axis.tick_labels.font.color.rgb = GREY
        axis.tick_labels.font.size = Pt(11)
        axis.format.line.color.rgb = BORDER
    chart.value_axis.major_gridlines.format.line.color.rgb = BORDER


# 1 ---- Title
s = prs.slides.add_slide(BLANK)
slide_no[0] += 1
s.background.fill.solid()
s.background.fill.fore_color.rgb = BG
bar = s.shapes.add_shape(MSO_SHAPE.RECTANGLE, 0, 0, Inches(0.35), prs.slide_height)
bar.fill.solid(); bar.fill.fore_color.rgb = CYAN; bar.line.fill.background()
add_text(s, "GROVER SEARCH VISUALIZER", 0.9, 2.0, 11.5, 1.0, size=48, bold=True)
add_text(s, "Seeing How a Quantum Search Algorithm Beats Linear Search", 0.9, 3.1, 11.5, 0.7,
         size=24, color=CYAN)
add_text(s, "A classical C++17 / SFML 3 simulation of Grover's algorithm with query-complexity analysis",
         0.9, 3.9, 11.5, 0.6, size=16, color=GREY)
add_text(s, "DSA Semester Project", 0.9, 5.6, 11, 0.4, size=16, color=WHITE, bold=True)
add_text(s, "C++17  |  SFML 3.0.1  |  CMake  |  GoogleTest", 0.9, 6.05, 11, 0.4, size=14, color=GREY)

# 2 ---- Problem
s = new_slide("Problem Statement", "Searching an unstructured database")
card(s, 0.6, 1.8, 5.9, 3.0, "Classical Linear Search",
     "Search N = 2\u207F unsorted items for M marked targets.\n\nNo structure to exploit, so every item may need to be checked:\n\nWorst case: O(N) queries", AMBER, 17)
card(s, 6.8, 1.8, 5.9, 3.0, "Grover's Quantum Algorithm",
     "Uses superposition, a phase oracle and inversion about the mean.\n\nQuadratic reduction in oracle queries:\n\nO(\u221a(N/M)) queries", GREEN, 17)
add_text(s, "Equations alone make amplitude amplification hard to picture. "
            "This project lets you watch the probabilities evolve, peak and overshoot.",
         0.6, 5.2, 12, 1.0, size=18, color=GREY)

# 3 ---- Objectives
s = new_slide("Project Objectives")
add_bullets(s, [
    "Simulate n-qubit state vectors with std::complex<double> \u2014 no N\u00D7N matrices",
    "Visualize step-by-step probability amplification in real time (SFML 3)",
    "Compare classical queries, Grover oracle queries and simulator work honestly",
    "Run reproducible experiments and export RFC 4180 CSV data",
    "Keep modules decoupled and verified with GoogleTest / CTest",
], 0.8, 1.7, 11.8, 4.5, size=22, gap=16)
add_text(s, "This is a classical simulator \u2014 it makes no claim of real quantum hardware speedup.",
         0.8, 6.2, 11.8, 0.6, size=16, color=AMBER, bold=True)

# 4 ---- Quantum state
s = new_slide("Quantum State Representation", "State vector over N = 2\u207F basis states")
card(s, 0.6, 1.8, 6.0, 2.4, "State & probability",
     "|\u03C8\u27E9 = \u03A3 a\u1D62 |i\u27E9,  a\u1D62 \u2208 \u2102\n\nBorn rule:  P(i) = |a\u1D62|\u00B2\n\u03A3 P(i) = 1", CYAN, 18)
card(s, 6.9, 1.8, 5.8, 2.4, "Initial equal superposition",
     "a\u1D62 = 1/\u221AN\n\nP(i) = 1/N for every state\n\ne.g. n = 3 \u2192 N = 8 \u2192 P = 0.125", GREEN, 18)
add_bullets(s, [
    "QuantumRegister owns the only std::vector<std::complex<double>> (single source of truth)",
    "SearchSpace stores marked targets in std::unordered_set \u2192 O(1) lookup, no duplicates",
], 0.6, 4.6, 12, 2, size=18)

# 5 ---- Grover iteration
s = new_slide("Grover Iteration = Oracle + Diffusion", "Each iteration costs exactly one oracle query")
card(s, 0.6, 1.8, 5.9, 2.6, "1. Phase Oracle",
     "Flip the sign of marked states:\n\na\u1D62 \u2190 \u2212a\u1D62  (i is a target)\n\nProbabilities unchanged, since |\u2212a|\u00B2 = |a|\u00B2", AMBER, 17)
card(s, 6.8, 1.8, 5.9, 2.6, "2. Diffusion (inversion about mean)",
     "mean = (1/N) \u03A3 a\u1D62   (computed first)\n\na\u1D62' = 2\u00B7mean \u2212 a\u1D62\n\nTargets are amplified, others shrink", GREEN, 17)
add_text(s, "Both steps are unitary, so total probability stays 1 with no forced renormalization. "
            "Each runs in place in O(N) time, O(1) extra space.",
         0.6, 4.8, 12, 1.2, size=18, color=GREY)

# 6 ---- Math
s = new_slide("Success Probability & Optimal Iterations")
card(s, 0.6, 1.5, 12.1, 1.5, "Closed form",
     "\u03B8 = arcsin(\u221A(M/N))        P(r) = sin\u00B2((2r + 1)\u03B8)        r_opt = round((\u03C0/4)\u221A(N/M) \u2212 1/2)",
     CYAN, 20)
table(s, [
    ["Case", "r", "P(r)"],
    ["N = 8, M = 1", "1", "0.78125  (25/32)"],
    ["N = 16, M = 1", "1", "0.47265625  (121/256)"],
    ["N = 64, M = 1", "3", "0.591380"],
    ["N = 64, M = 1", "6 (optimal)", "0.996586"],
], 0.6, 3.3, 12.1, 2.4, [4.0, 3.0, 5.1], 18)
add_text(s, "M = 0 and M = N are handled separately (r_opt = 0). Too many iterations overshoots and probability drops again.",
         0.6, 6.0, 12, 0.8, size=16, color=GREY)

# 7 ---- Architecture
s = new_slide("Architecture", "gsv_engine has zero SFML dependency")
cols = [
    ("core", "QuantumState\nQuantumRegister\nSearchSpace", CYAN),
    ("algorithms", "Oracle\nDiffusionOperator\nGroverAlgorithm\nLinearSearch", GREEN),
    ("analysis", "ProbabilityCalculator\nTheoreticalModel\nComplexityAnalyzer\nMeasurement\nExperiment", AMBER),
    ("utils", "Constants\nInputValidator\nCSVExporter", GREY),
    ("visualization (SFML)", "Application\nMainWindow\nProbabilityChart\nControlPanel\nStatisticsPanel\nUIComponents", CYAN),
]
w = 2.35
for i, (h, b, c) in enumerate(cols):
    card(s, 0.6 + i * (w + 0.1), 1.8, w, 3.9, h, b, c, 14)
add_text(s, "Dependencies flow downward: visualization \u2192 analysis \u2192 algorithms \u2192 core. "
            "Application(false) runs headless, so GUI logic is unit-testable.",
         0.6, 6.0, 12, 0.9, size=16, color=GREY)

# 8 ---- Data structures
s = new_slide("Data Structures Used")
table(s, [
    ["Data structure", "Where", "Why"],
    ["vector<complex<double>>", "QuantumRegister", "Contiguous O(N) storage of amplitudes"],
    ["unordered_set<size_t>", "SearchSpace", "O(1) average target lookup, auto-dedup"],
    ["vector<double> prefix sums", "Measurement", "Cumulative distribution for O(log N) sampling"],
    ["sf::VertexArray", "ProbabilityChart", "Batched bar geometry reused across frames"],
], 0.6, 1.6, 12.1, 3.2, [3.6, 2.9, 5.6], 16)
add_text(s, "Chart data is pulled from ProbabilityCalculator \u2014 no amplitude vector is ever duplicated in the GUI.",
         0.6, 5.3, 12, 0.8, size=17, color=GREY)

# 9 ---- Measurement
s = new_slide("Measurement: Prefix Sums + Binary Search", "Sampling a state according to P(i)")
add_bullets(s, [
    "Build cumulative sums C(i) = P(0) + ... + P(i)  \u2192  O(N)",
    "Draw x uniformly in [0, 1) with std::mt19937 (seedable, reproducible)",
    "std::upper_bound finds the first C(i) > x  \u2192  O(log N) per sample",
    "Final entry clamped to 1.0 to absorb floating-point rounding",
    "Cache keyed by QuantumRegister::getVersion() \u2192 never samples stale data",
], 0.6, 1.7, 7.4, 4.5, size=18, gap=12)
card(s, 8.3, 1.8, 4.4, 3.0, "Example",
     "P = [0.10, 0.20, 0.30, 0.40]\nC = [0.10, 0.30, 0.60, 1.00]\n\nx = 0.45 \u2192 first C > x is 0.60\n\u2192 state 2", GREEN, 16)
add_text(s, "K samples on an unchanged register: O(N + K log N)", 8.3, 5.1, 4.4, 0.8, size=15, color=AMBER, bold=True)

# 10 ---- Complexity
s = new_slide("Complexity: Quantum Queries vs Classical Simulator")
table(s, [
    ["Operation", "Time", "Space"],
    ["Initialize register", "O(N)", "O(N)"],
    ["Oracle", "O(M)  (\u2264 O(N))", "O(1)"],
    ["Diffusion / one Grover iteration", "O(N)", "O(1)"],
    ["r iterations (simulator work)", "O(r\u00B7N)", "O(N)"],
    ["Classical linear search", "O(N) worst case", "O(1)"],
    ["Prefix-sum build / one sample", "O(N) / O(log N)", "O(N)"],
    ["Grover oracle queries (theory)", "O(\u221A(N/M))", "n qubits"],
], 0.6, 1.4, 12.1, 4.2, [5.2, 3.9, 3.0], 16)
add_text(s, "The simulator itself does NOT run in O(\u221AN). The advantage shown is in oracle queries, not wall-clock time.",
         0.6, 5.9, 12, 0.9, size=17, color=AMBER, bold=True)

# 11 ---- GUI
s = new_slide("Interactive SFML 3 Application", "Dark scientific dashboard, 60 FPS, resizable")
card(s, 0.6, 1.7, 6.0, 2.3, "Probability chart",
     "Bar per state (N \u2264 64) or 64 lossless bins (N up to 4096)\nGreen = targets, amber outline = last measured\nHover to inspect exact probability", GREEN, 15)
card(s, 6.8, 1.7, 5.9, 2.3, "Controls",
     "Next Iteration \u2022 Run \u2022 Pause \u2022 Reset\nMeasure \u2022 Run Classical Search\nQubits 1\u201312, multi-target input, shortcuts", CYAN, 15)
card(s, 0.6, 4.2, 6.0, 2.3, "Statistics panel",
     "n, N, M, iteration, optimal iterations\nTheoretical vs simulated probability\nOracle queries vs classical queries", AMBER, 15)
card(s, 6.8, 4.2, 5.9, 2.3, "Algorithm comparison",
     "Classical O(N)  vs  Grover O(\u221A(N/M))\nSimulator work O(r\u00B7N) shown separately\nInput validation never corrupts state", GREEN, 15)

# 12 ---- Experiment A chart
s = new_slide("Experiment A: Success Probability vs Iterations", "N = 64, M = 1, 2000 measurement trials per step (seed 42)")
cd = CategoryChartData()
cd.categories = [str(i) for i in range(13)]
cd.add_series("Theoretical = simulated", [0.015625, 0.134827, 0.343895, 0.591380, 0.816377, 0.963515,
                                          0.996586, 0.907449, 0.718042, 0.474976, 0.238068, 0.065620, 0.000071])
cd.add_series("Empirical (measured)", [0.0175, 0.1345, 0.369, 0.579, 0.825, 0.9635, 0.9975, 0.901,
                                      0.737, 0.487, 0.2345, 0.058, 0.0])
gf = s.shapes.add_chart(XL_CHART_TYPE.LINE_MARKERS, Inches(0.6), Inches(1.6), Inches(8.2), Inches(5.2), cd)
style_chart(gf.chart, "Marked-state probability by Grover iteration")
gf.chart.plots[0].series[0].format.line.color.rgb = CYAN
gf.chart.plots[0].series[1].format.line.color.rgb = AMBER
card(s, 9.1, 1.8, 3.6, 4.6, "Takeaways",
     "Rises from 1.6% to a peak of 99.66% at r = 6\n\nOvershoots and falls to ~0 at r = 12\n\nEmpirical sampling tracks theory within statistical noise", GREEN, 15)

# 13 ---- Experiment B chart
s = new_slide("Experiment B: Query Scaling as N Grows", "M = 1, optimal Grover iterations")
cd = CategoryChartData()
cd.categories = ["N=16", "N=64", "N=256", "N=1024"]
cd.add_series("Classical worst-case queries", [16, 64, 256, 1024])
cd.add_series("Grover oracle queries", [3, 6, 12, 25])
gf = s.shapes.add_chart(XL_CHART_TYPE.COLUMN_CLUSTERED, Inches(0.6), Inches(1.6), Inches(7.6), Inches(5.2), cd)
style_chart(gf.chart, "Queries needed")
gf.chart.plots[0].series[0].format.fill.solid()
gf.chart.plots[0].series[0].format.fill.fore_color.rgb = AMBER
gf.chart.plots[0].series[1].format.fill.solid()
gf.chart.plots[0].series[1].format.fill.fore_color.rgb = GREEN
table(s, [
    ["N", "Classical", "Grover", "Sim. work"],
    ["16", "16", "3", "48"],
    ["64", "64", "6", "384"],
    ["256", "256", "12", "3,072"],
    ["1024", "1024", "25", "25,600"],
], 8.5, 1.8, 4.2, 2.6, [0.9, 1.1, 1.0, 1.2], 14)
add_text(s, "Quadratic query reduction, but the simulator still does r\u00B7N work.", 8.5, 4.7, 4.2, 1.2,
         size=15, color=AMBER, bold=True)

# 14 ---- Experiment C
s = new_slide("Experiment C: Effect of Multiple Targets", "N = 256")
table(s, [
    ["Marked targets M", "Optimal Grover queries", "Theoretical P", "Empirical P (2000 trials)"],
    ["1", "12", "0.999947", "1.0000"],
    ["2", "8", "0.995620", "0.9960"],
    ["4", "6", "0.996586", "0.9965"],
    ["8", "4", "0.999182", "0.9975"],
], 0.6, 1.8, 12.1, 3.0, [2.8, 3.2, 2.7, 3.4], 17)
add_text(s, "More marked items \u2192 fewer iterations needed, matching O(\u221A(N/M)). "
            "Classical worst case stays at N = 256.", 0.6, 5.3, 12, 1.0, size=18, color=GREY)

# 15 ---- Testing
s = new_slide("Testing & Verification")
card(s, 0.6, 1.7, 5.9, 2.4, "83 / 83 tests passing",
     "76 engine + integration tests\n7 headless GUI / controller tests\nRun with: ctest --test-dir build", GREEN, 17)
card(s, 6.8, 1.7, 5.9, 2.4, "What is verified",
     "Oracle, diffusion, normalization (1e-9)\nTheory vs simulation across N = 2 \u2026 4096\nMeasurement statistics, CSV escaping", CYAN, 16)
add_bullets(s, [
    "Edge cases: M = 0, M = N, invalid indices, 1-qubit and 12-qubit pipelines",
    "Build: GCC 15.2 + Ninja, zero warnings with -Wall -Wextra -Wpedantic",
    "Pinned FetchContent: SFML 3.0.1, GoogleTest v1.16.0; GitHub Actions CI",
], 0.6, 4.5, 12, 2.2, size=17)

# 16 ---- Limitations
s = new_slide("Limitations & Future Work")
card(s, 0.6, 1.7, 5.9, 4.2, "Limitations",
     "Simulator memory and work grow as 2\u207F; GUI capped at 12 qubits (engine at 20)\n\nIdeal, noise-free model\n\nN > 64 shown as 64 lossless bins\n\nNo bundled font or screenshots yet", AMBER, 16)
card(s, 6.8, 1.7, 5.9, 4.2, "Future improvements",
     "Zoom / pan into grouped bins\n\nGeometric rotation view in the {|s'\u27E9, |\u03C9\u27E9} plane\n\nNoise / decoherence toggle\n\nExport charts as PNG", GREEN, 16)

# 17 ---- Conclusion
s = new_slide("Conclusion")
add_bullets(s, [
    "Built a complete, tested Grover simulator in modular C++17 with an interactive SFML 3 GUI",
    "Simulated probabilities match theory sin\u00B2((2r+1)\u03B8) to 1e-9",
    "Showed the quadratic query advantage: e.g. 25 vs 1024 queries at N = 1024",
    "Kept quantum query complexity and classical simulation cost clearly separate",
], 0.8, 1.7, 11.8, 3.8, size=22, gap=16)
add_text(s, "Thank you \u2014 Questions?", 0.8, 5.6, 11.8, 0.8, size=30, color=CYAN, bold=True)
add_text(s, "References: Grover, STOC 1996  \u2022  Nielsen & Chuang  \u2022  Boyer et al. 1998  \u2022  SFML & GoogleTest docs",
         0.8, 6.5, 11.8, 0.5, size=12, color=GREY)

out = Path(__file__).resolve().parent.parent / "Grover_Search_Visualizer_Presentation.pptx"
prs.save(out)
print(f"Saved {out}  ({len(prs.slides)} slides)")
