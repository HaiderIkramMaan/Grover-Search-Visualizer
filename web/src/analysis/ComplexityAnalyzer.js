import { TheoreticalModel } from './TheoreticalModel.js';

/**
 * Compares classical Linear Search O(N), Grover quantum oracle queries O(sqrt(N/M)),
 * and classical CPU simulator work O(r * N).
 */
export class ComplexityAnalyzer {
  static calculateClassicalAverageQueries(numStates, numTargets) {
    if (numTargets === 0) return numStates;
    return (numStates + 1) / (numTargets + 1);
  }

  static getGroverQueryComplexityLabel(numStates, numTargets) {
    if (numTargets === 0) return 'N/A (M = 0)';
    if (numTargets === numStates) return 'O(1) (M = N)';
    if (numTargets === 1) return 'O(sqrt(N))';
    return 'O(sqrt(N / M))';
  }

  static analyze(numStates, numTargets, groverIterations) {
    const optimalGroverQueries = TheoreticalModel.calculateOptimalIterations(numStates, numTargets);
    const classicalWorstCaseQueries = numStates;
    const classicalAverageQueries =
      ComplexityAnalyzer.calculateClassicalAverageQueries(numStates, numTargets);
    const groverOracleQueries = groverIterations;
    const classicalSimulatorWorkUnits = groverIterations * numStates;

    let queryReductionRatio = null;
    if (numTargets > 0 && numTargets < numStates && groverOracleQueries > 0) {
      queryReductionRatio = classicalWorstCaseQueries / groverOracleQueries;
    }

    return {
      numStates,
      numTargets,
      classicalWorstCaseQueries,
      classicalAverageQueries,
      groverIterations,
      groverOracleQueries,
      optimalGroverQueries,
      classicalSimulatorWorkUnits,
      queryReductionRatio,
      classicalComplexityLabel: 'O(N)',
      groverQueryComplexityLabel:
        ComplexityAnalyzer.getGroverQueryComplexityLabel(numStates, numTargets),
      classicalSimulatorComplexityLabel: 'O(r * N)',
    };
  }
}
