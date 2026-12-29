import { GroverAlgorithm } from '../algorithms/GroverAlgorithm.js';
import { QuantumRegister } from '../core/QuantumRegister.js';
import { SearchSpace } from '../core/SearchSpace.js';
import { ComplexityAnalyzer } from './ComplexityAnalyzer.js';
import { Measurement } from './Measurement.js';
import { ProbabilityCalculator } from './ProbabilityCalculator.js';
import { TheoreticalModel } from './TheoreticalModel.js';

function createPopulatedSpace(qubits, markedTargets) {
  const space = new SearchSpace(qubits);
  for (let i = 0; i < markedTargets; i += 1) {
    space.addTarget(i);
  }
  return space;
}

/**
 * Reproducible Experiment A, B, and C runners matching the C++ engine.
 */
export class Experiment {
  static runExperimentA(qubits = 6, markedTargets = 1, maxIterations = 12, trials = 1000, seed = 42) {
    const reg = new QuantumRegister(qubits);
    const space = createPopulatedSpace(qubits, markedTargets);
    const grover = new GroverAlgorithm(reg, space);
    const measurement = new Measurement(seed);
    const n = space.getSize();
    const records = [];

    for (let r = 0; r <= maxIterations; r += 1) {
      const pTheo = TheoreticalModel.calculateSuccessProbability(n, markedTargets, r);
      const pSim = ProbabilityCalculator.calculateMarkedProbability(reg, space);
      const summary = measurement.runTrials(reg, space, trials);

      records.push({
        experimentName: 'Experiment_A_Probability_vs_Iterations',
        qubits,
        searchSpaceSize: n,
        markedTargets,
        groverIteration: r,
        theoreticalSuccessProbability: pTheo,
        simulatedSuccessProbability: pSim,
        groverOracleQueries: grover.getOracleQueryCount(),
        classicalQueryCount: n,
        simulatorWorkUnits: r * n,
        measurementTrials: summary.totalTrials,
        successfulMeasurements: summary.successfulTrials,
        empiricalSuccessRate: summary.empiricalSuccessRate,
        notes: 'Theoretical & simulated probabilities vs empirical sampling',
      });

      if (r < maxIterations) grover.step();
    }
    return records;
  }

  static runExperimentB(qubitList = [4, 6, 8, 10], markedTargets = 1, trials = 1000, seed = 42) {
    const measurement = new Measurement(seed);
    const records = [];

    for (const qubits of qubitList) {
      const reg = new QuantumRegister(qubits);
      const space = createPopulatedSpace(qubits, markedTargets);
      const n = space.getSize();
      const optimal = TheoreticalModel.calculateOptimalIterations(n, markedTargets);
      const grover = new GroverAlgorithm(reg, space);
      grover.runIterations(optimal);

      const pTheo = TheoreticalModel.calculateSuccessProbability(n, markedTargets, optimal);
      const pSim = ProbabilityCalculator.calculateMarkedProbability(reg, space);
      const summary = measurement.runTrials(reg, space, trials);
      const complexity = ComplexityAnalyzer.analyze(n, markedTargets, optimal);

      records.push({
        experimentName: 'Experiment_B_Query_Scaling',
        qubits,
        searchSpaceSize: n,
        markedTargets,
        groverIteration: optimal,
        theoreticalSuccessProbability: pTheo,
        simulatedSuccessProbability: pSim,
        groverOracleQueries: grover.getOracleQueryCount(),
        classicalQueryCount: complexity.classicalWorstCaseQueries,
        simulatorWorkUnits: complexity.classicalSimulatorWorkUnits,
        measurementTrials: summary.totalTrials,
        successfulMeasurements: summary.successfulTrials,
        empiricalSuccessRate: summary.empiricalSuccessRate,
        notes: 'Theoretical query comparison: O(N) classical vs O(sqrt(N/M)) Grover; simulator work O(r*N)',
      });
    }
    return records;
  }

  static runExperimentC(qubits = 8, targetCounts = [1, 2, 4, 8], trials = 1000, seed = 42) {
    const measurement = new Measurement(seed);
    const records = [];

    for (const m of targetCounts) {
      const reg = new QuantumRegister(qubits);
      const space = createPopulatedSpace(qubits, m);
      const n = space.getSize();
      const optimal = TheoreticalModel.calculateOptimalIterations(n, m);
      const grover = new GroverAlgorithm(reg, space);
      grover.runIterations(optimal);

      const pTheo = TheoreticalModel.calculateSuccessProbability(n, m, optimal);
      const pSim = ProbabilityCalculator.calculateMarkedProbability(reg, space);
      const summary = measurement.runTrials(reg, space, trials);
      const complexity = ComplexityAnalyzer.analyze(n, m, optimal);

      records.push({
        experimentName: 'Experiment_C_Multiple_Targets',
        qubits,
        searchSpaceSize: n,
        markedTargets: m,
        groverIteration: optimal,
        theoreticalSuccessProbability: pTheo,
        simulatedSuccessProbability: pSim,
        groverOracleQueries: grover.getOracleQueryCount(),
        classicalQueryCount: complexity.classicalWorstCaseQueries,
        simulatorWorkUnits: complexity.classicalSimulatorWorkUnits,
        measurementTrials: summary.totalTrials,
        successfulMeasurements: summary.successfulTrials,
        empiricalSuccessRate: summary.empiricalSuccessRate,
        notes: `Fresh uniform register per target count M on fixed N=${n}`,
      });
    }
    return records;
  }
}
