import { GroverAlgorithm } from '../algorithms/GroverAlgorithm.js';
import { LinearSearch } from '../algorithms/LinearSearch.js';
import { ComplexityAnalyzer } from '../analysis/ComplexityAnalyzer.js';
import { Experiment } from '../analysis/Experiment.js';
import { Measurement } from '../analysis/Measurement.js';
import { ProbabilityCalculator } from '../analysis/ProbabilityCalculator.js';
import { TheoreticalModel } from '../analysis/TheoreticalModel.js';
import { QuantumRegister } from '../core/QuantumRegister.js';
import { SearchSpace } from '../core/SearchSpace.js';
import { CSVExporter } from '../utils/CSVExporter.js';
import { InputValidator, kMaxGuiQubits, kMinGuiQubits } from '../utils/InputValidator.js';
import { ProbabilityChart } from './ProbabilityChart.js';

const AUTO_STEP_MS = 650;

class GroverWebApp {
  constructor() {
    this.pendingQubits = 4;
    this.autoTimer = null;
    this.linearSearch = new LinearSearch();
    this.measurement = new Measurement(42);
    this.lastMeasurement = null;
    this.lastClassicalSearch = null;

    this.experimentRunning = false;
    this.lastExperimentRecords = [];
    this.lastExperimentFilename = 'grover_experiment.csv';

    this.cacheDom();
    this.chart = new ProbabilityChart(this.el.canvas, (bar, grouped, n) => {
      this.renderHoverReadout(bar, grouped, n);
    });

    this.initializeEngine(4, [5]);
    this.bindEvents();
    this.refreshAll();
  }

  cacheDom() {
    const byId = (id) => document.getElementById(id);
    this.el = {
      statusPill: byId('status-pill'),
      markedBadge: byId('marked-prob-badge'),
      hoverReadout: byId('chart-hover-readout'),
      canvas: byId('probability-canvas'),

      btnNext: byId('btn-next'),
      btnRun: byId('btn-run'),
      btnPause: byId('btn-pause'),
      btnReset: byId('btn-reset'),
      btnMeasure: byId('btn-measure'),
      btnClassical: byId('btn-classical'),

      qubitReadout: byId('qubit-readout'),
      btnDecQubits: byId('btn-dec-qubits'),
      btnIncQubits: byId('btn-inc-qubits'),
      configForm: byId('config-form'),
      inputTargets: byId('input-targets'),
      validationFeedback: byId('validation-feedback'),

      btnExpA: byId('btn-exp-a'),
      btnExpB: byId('btn-exp-b'),
      btnExpC: byId('btn-exp-c'),
      btnExportCsv: byId('btn-export-csv'),
      expProgressFill: byId('exp-progress-fill'),
      expStatus: byId('exp-status'),

      statQubits: byId('stat-qubits'),
      statTargets: byId('stat-targets'),
      statIteration: byId('stat-iteration'),
      statTheoProb: byId('stat-theo-prob'),
      statSimProb: byId('stat-sim-prob'),
      statGroverQueries: byId('stat-grover-queries'),
      statClassicalQueries: byId('stat-classical-queries'),
      statMeasurement: byId('stat-measurement'),
      statClassicalScan: byId('stat-classical-scan'),

      cmpClassicalTitle: byId('cmp-classical-title'),
      cmpClassicalWorst: byId('cmp-classical-worst'),
      cmpClassicalAvg: byId('cmp-classical-avg'),
      cmpGroverTitle: byId('cmp-grover-title'),
      cmpGroverQueries: byId('cmp-grover-queries'),
      cmpGroverRatio: byId('cmp-grover-ratio'),
      cmpSimWork: byId('cmp-sim-work'),

      expResultsPanel: byId('exp-results-panel'),
      expResultsTbody: byId('exp-results-tbody'),
      btnCloseExpTable: byId('btn-close-exp-table'),
    };
  }

  initializeEngine(qubits, targets) {
    this.searchSpace = new SearchSpace(qubits);
    for (const idx of targets) {
      this.searchSpace.addTarget(idx);
    }
    this.quantumRegister = new QuantumRegister(qubits);
    this.grover = new GroverAlgorithm(this.quantumRegister, this.searchSpace);
    this.linearSearch.resetQueryCount();
    this.measurement.invalidateCache();
    this.lastMeasurement = null;
    this.lastClassicalSearch = null;
  }

  bindEvents() {
    this.el.btnNext.addEventListener('click', () => this.stepOnce());
    this.el.btnRun.addEventListener('click', () => this.startAutoRun());
    this.el.btnPause.addEventListener('click', () => this.stopAutoRun());
    this.el.btnReset.addEventListener('click', () => this.resetSimulation());
    this.el.btnMeasure.addEventListener('click', () => this.performMeasurement());
    this.el.btnClassical.addEventListener('click', () => this.runClassicalSearch());

    this.el.btnDecQubits.addEventListener('click', () => this.adjustPendingQubits(-1));
    this.el.btnIncQubits.addEventListener('click', () => this.adjustPendingQubits(1));
    this.el.configForm.addEventListener('submit', (event) => {
      event.preventDefault();
      this.applyConfiguration();
    });

    this.el.btnExpA.addEventListener('click', () => this.runIncrementalExperiment('A'));
    this.el.btnExpB.addEventListener('click', () => this.runIncrementalExperiment('B'));
    this.el.btnExpC.addEventListener('click', () => this.runIncrementalExperiment('C'));
    this.el.btnExportCsv.addEventListener('click', () => this.exportCSV());
    this.el.btnCloseExpTable.addEventListener('click', () => {
      this.el.expResultsPanel.hidden = true;
    });

    window.addEventListener('keydown', (event) => {
      if (document.activeElement === this.el.inputTargets) return;
      if (event.code === 'Space') {
        event.preventDefault();
        if (this.autoTimer !== null) this.stopAutoRun();
        else this.startAutoRun();
      } else if (event.key === 'n' || event.key === 'N' || event.key === 'ArrowRight') {
        this.stepOnce();
      } else if (event.key === 'r' || event.key === 'R') {
        this.resetSimulation();
      } else if (event.key === 'm' || event.key === 'M') {
        this.performMeasurement();
      } else if (event.key === 'c' || event.key === 'C') {
        this.runClassicalSearch();
      }
    });
  }

  stepOnce() {
    this.stopAutoRun();
    this.grover.step();
    this.refreshAll();
  }

  startAutoRun() {
    if (this.autoTimer !== null) return;
    this.autoTimer = window.setInterval(() => {
      this.grover.step();
      this.refreshAll();
    }, AUTO_STEP_MS);
    this.updateRunButtons(true);
  }

  stopAutoRun() {
    if (this.autoTimer !== null) {
      window.clearInterval(this.autoTimer);
      this.autoTimer = null;
    }
    this.updateRunButtons(false);
  }

  updateRunButtons(running) {
    this.el.btnRun.disabled = running;
    this.el.btnPause.disabled = !running;
    this.el.btnNext.disabled = running;
    this.el.statusPill.textContent = running ? 'Auto-Running' : 'Interactive Ready';
    this.el.statusPill.classList.toggle('is-running', running);
  }

  resetSimulation() {
    this.stopAutoRun();
    this.grover.reset();
    this.linearSearch.resetQueryCount();
    this.measurement.invalidateCache();
    this.lastMeasurement = null;
    this.lastClassicalSearch = null;
    this.refreshAll();
  }

  performMeasurement() {
    this.lastMeasurement = this.measurement.measureWithSearchSpace(
      this.quantumRegister,
      this.searchSpace
    );
    this.refreshAll();
  }

  runClassicalSearch() {
    this.linearSearch.resetQueryCount();
    this.lastClassicalSearch = this.linearSearch.search(this.searchSpace);
    this.refreshAll();
  }

  adjustPendingQubits(delta) {
    const next = Math.max(kMinGuiQubits, Math.min(kMaxGuiQubits, this.pendingQubits + delta));
    if (next === this.pendingQubits) return;
    this.pendingQubits = next;
    const n = 1 << next;
    this.updateQubitStepperUI();
    this.setValidationFeedback(true, `Qubits set to ${next} (N=${n}). Click Apply to reinitialize.`);
  }

  updateQubitStepperUI() {
    const n = 1 << this.pendingQubits;
    this.el.qubitReadout.textContent = `Qubits: ${this.pendingQubits} (N=${n})`;
    this.el.btnDecQubits.disabled = this.pendingQubits <= kMinGuiQubits;
    this.el.btnIncQubits.disabled = this.pendingQubits >= kMaxGuiQubits;
  }

  setValidationFeedback(ok, message) {
    this.el.validationFeedback.textContent = message;
    this.el.validationFeedback.className = `feedback-line ${ok ? 'feedback-ok' : 'feedback-error'}`;
    this.el.inputTargets.classList.toggle('is-invalid', !ok);
  }

  applyConfiguration() {
    const parsed = InputValidator.validateConfiguration(
      this.pendingQubits,
      this.el.inputTargets.value
    );
    if (!parsed.valid) {
      this.setValidationFeedback(false, parsed.message);
      return;
    }

    this.stopAutoRun();
    this.initializeEngine(this.pendingQubits, parsed.targets);
    const n = this.searchSpace.getSize();
    this.setValidationFeedback(
      true,
      `Applied: ${this.pendingQubits} qubits (N=${n}), ${parsed.targets.length} target(s).`
    );
    this.refreshAll();
  }

  renderHoverReadout(bar, grouped, n) {
    const el = this.el.hoverReadout;
    if (!bar) {
      el.className = 'hover-readout';
      el.textContent = grouped
        ? `Grouped: 64 lossless bins covering all ${n} states (hover bar to inspect)`
        : `Showing all ${n} basis states (hover any bar to inspect)`;
      return;
    }

    const pct = (bar.probability * 100).toFixed(2);
    const dec = bar.probability.toFixed(5);
    const label =
      bar.startIndex === bar.endIndex
        ? `Inspect |${bar.startIndex}> : P = ${dec} (${pct}%)`
        : `Bin [${bar.startIndex}..${bar.endIndex}] : Sum P = ${dec} (${pct}%)`;

    el.textContent = bar.containsTarget ? `${label} [Target]` : label;
    el.className = `hover-readout ${bar.containsTarget ? 'is-target' : 'is-active'}`;
  }

  refreshAll() {
    const n = this.searchSpace.getSize();
    const qubits = this.searchSpace.getNumQubits();
    const m = this.searchSpace.getTargetCount();
    const r = this.grover.getIterationCount();
    const optimal = TheoreticalModel.calculateOptimalIterations(n, m);
    const pTheo = TheoreticalModel.calculateSuccessProbability(n, m, r);
    const pSim = ProbabilityCalculator.calculateMarkedProbability(
      this.quantumRegister,
      this.searchSpace
    );
    const cmp = ComplexityAnalyzer.analyze(n, m, r);

    const measuredIdx = this.lastMeasurement ? this.lastMeasurement.measuredIndex : null;
    this.chart.syncFromEngine(this.quantumRegister, this.searchSpace, measuredIdx);

    this.el.markedBadge.textContent =
      `Total Marked P(success): ${(pSim * 100).toFixed(2)}% (${pSim.toFixed(4)})`;

    this.el.statQubits.textContent = `${qubits} qubits | N = ${n}`;
    this.el.statTargets.textContent = String(m);
    this.el.statIteration.textContent = `${r} / ${optimal}`;
    this.el.statTheoProb.textContent = `${(pTheo * 100).toFixed(2)}% (${pTheo.toFixed(5)})`;
    this.el.statSimProb.textContent = `${(pSim * 100).toFixed(2)}% (${pSim.toFixed(5)})`;
    this.el.statGroverQueries.textContent = String(this.grover.getOracleQueryCount());

    if (this.lastClassicalSearch) {
      this.el.statClassicalQueries.textContent =
        `${this.lastClassicalSearch.queriesPerformed} checks (worst-case ${cmp.classicalWorstCaseQueries})`;
    } else {
      this.el.statClassicalQueries.textContent =
        `Worst: ${cmp.classicalWorstCaseQueries} | Avg: ${cmp.classicalAverageQueries.toFixed(1)}`;
    }

    if (this.lastMeasurement) {
      const mOut = this.lastMeasurement;
      this.el.statMeasurement.textContent =
        `State |${mOut.measuredIndex}> ${mOut.isTarget ? '[Target Hit]' : '[Non-Target]'} (P=${(mOut.stateProbability * 100).toFixed(2)}%)`;
      this.el.statMeasurement.className = mOut.isTarget ? 'accent-flame' : 'accent-copper';
    } else {
      this.el.statMeasurement.textContent = "Click 'Measure' to sample register";
      this.el.statMeasurement.className = 'muted';
    }

    if (this.lastClassicalSearch) {
      const cOut = this.lastClassicalSearch;
      this.el.statClassicalScan.textContent = cOut.found
        ? `Found |${cOut.foundIndex}> in ${cOut.queriesPerformed} checks`
        : `Not found after ${cOut.queriesPerformed} checks`;
      this.el.statClassicalScan.className = cOut.found ? 'accent-soft' : 'feedback-error';
    } else {
      this.el.statClassicalScan.textContent = "Click 'Run Classical Search'";
      this.el.statClassicalScan.className = 'muted';
    }

    // Bottom Comparison Band
    this.el.cmpClassicalTitle.textContent = `Classical Linear Search [${cmp.classicalComplexityLabel}]`;
    this.el.cmpClassicalWorst.textContent = `Worst-case queries: N = ${cmp.classicalWorstCaseQueries}`;
    this.el.cmpClassicalAvg.textContent =
      `Average-case queries: ~${cmp.classicalAverageQueries.toFixed(1)} (N/2 for M=1)`;

    this.el.cmpGroverTitle.textContent = `Grover Search [${cmp.groverQueryComplexityLabel}]`;
    this.el.cmpGroverQueries.textContent =
      `Optimal oracle queries: ${cmp.optimalGroverQueries} | Current simulation: ${cmp.groverOracleQueries}`;
    this.el.cmpGroverRatio.textContent =
      cmp.queryReductionRatio !== null
        ? `Query reduction vs worst-case: ${cmp.queryReductionRatio.toFixed(2)}x`
        : 'Query reduction: N/A at r = 0 (or M = 0 / M = N)';

    this.el.cmpSimWork.textContent =
      `Amplitude updates performed: ${cmp.classicalSimulatorWorkUnits} (${r} x ${n})`;

    this.updateQubitStepperUI();
  }

  runIncrementalExperiment(kind) {
    if (this.experimentRunning) return;
    this.experimentRunning = true;
    this.setExperimentButtonsDisabled(true, false);
    this.el.expProgressFill.style.width = '10%';

    const tasks = [];
    if (kind === 'A') {
      this.lastExperimentFilename = 'experiment_a_probability_vs_iterations.csv';
      const reg = new QuantumRegister(6);
      const space = new SearchSpace(6);
      space.addTarget(0);
      const grover = new GroverAlgorithm(reg, space);
      const meas = new Measurement(42);
      const n = 64;
      for (let r = 0; r <= 12; r += 1) {
        tasks.push(() => {
          const pTheo = TheoreticalModel.calculateSuccessProbability(n, 1, r);
          const pSim = ProbabilityCalculator.calculateMarkedProbability(reg, space);
          const summary = meas.runTrials(reg, space, 1000);
          const rec = {
            experimentName: 'Experiment_A_Probability_vs_Iterations',
            qubits: 6,
            searchSpaceSize: n,
            markedTargets: 1,
            groverIteration: r,
            theoreticalSuccessProbability: pTheo,
            simulatedSuccessProbability: pSim,
            groverOracleQueries: grover.getOracleQueryCount(),
            classicalQueryCount: n,
            simulatorWorkUnits: r * n,
            measurementTrials: summary.totalTrials,
            successfulMeasurements: summary.successfulTrials,
            empiricalSuccessRate: summary.empiricalSuccessRate,
            notes: 'Incremental web run: theoretical & simulated vs empirical sampling',
          };
          if (r < 12) grover.step();
          return [rec];
        });
      }
    } else if (kind === 'B') {
      this.lastExperimentFilename = 'experiment_b_query_scaling.csv';
      [4, 6, 8, 10].forEach((q, idx) => {
        tasks.push(() => Experiment.runExperimentB([q], 1, 1000, 42 + idx));
      });
    } else {
      this.lastExperimentFilename = 'experiment_c_multiple_targets.csv';
      [1, 2, 4, 8].forEach((m, idx) => {
        tasks.push(() => Experiment.runExperimentC(8, [m], 1000, 42 + idx));
      });
    }

    const collected = [];
    let step = 0;

    const tick = () => {
      const batch = tasks[step]();
      collected.push(...batch);
      step += 1;

      const pct = Math.round((step / tasks.length) * 100);
      this.el.expProgressFill.style.width = `${pct}%`;

      if (step < tasks.length) {
        this.el.expStatus.textContent = `Running Experiment ${kind} (step ${step} / ${tasks.length})...`;
        window.requestAnimationFrame(tick);
      } else {
        this.experimentRunning = false;
        this.lastExperimentRecords = collected;
        this.setExperimentButtonsDisabled(false, true);
        this.el.expStatus.textContent =
          `Completed Experiment ${kind} (${collected.length} rows). Click 'Export CSV' to download.`;
        this.renderExperimentTable(collected);
      }
    };

    window.requestAnimationFrame(tick);
  }

  setExperimentButtonsDisabled(running, canExport) {
    this.el.btnExpA.disabled = running;
    this.el.btnExpB.disabled = running;
    this.el.btnExpC.disabled = running;
    this.el.btnExportCsv.disabled = running || !canExport;
  }

  renderExperimentTable(records) {
    this.el.expResultsTbody.innerHTML = '';
    for (const r of records) {
      const tr = document.createElement('tr');
      const cells = [
        r.searchSpaceSize,
        r.markedTargets,
        r.groverIteration,
        r.theoreticalSuccessProbability.toFixed(6),
        r.simulatedSuccessProbability.toFixed(6),
        `${(r.empiricalSuccessRate * 100).toFixed(2)}%`,
        r.groverOracleQueries,
        r.classicalQueryCount,
        r.simulatorWorkUnits,
      ];
      for (const value of cells) {
        const td = document.createElement('td');
        td.textContent = String(value);
        tr.appendChild(td);
      }
      this.el.expResultsTbody.appendChild(tr);
    }
    this.el.expResultsPanel.hidden = false;
  }

  exportCSV() {
    if (this.lastExperimentRecords.length === 0) return;
    CSVExporter.downloadCSV(this.lastExperimentFilename, this.lastExperimentRecords);
    this.el.expStatus.textContent =
      `Downloaded ${this.lastExperimentRecords.length} rows -> ${this.lastExperimentFilename}`;
  }
}

document.addEventListener('DOMContentLoaded', () => {
  new GroverWebApp();
});
