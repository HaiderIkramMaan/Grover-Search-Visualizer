/**
 * Closed-form analytical model for Grover's search algorithm.
 */
export class TheoreticalModel {
  static validateParameters(numStates, numTargets) {
    if (numStates <= 0 || numTargets < 0 || numTargets > numStates) {
      throw new Error(`Invalid parameters (N=${numStates}, M=${numTargets}).`);
    }
  }

  static calculateTheta(numStates, numTargets) {
    TheoreticalModel.validateParameters(numStates, numTargets);
    if (numTargets === 0) return 0.0;
    if (numTargets === numStates) return Math.PI * 0.5;
    return Math.asin(Math.sqrt(numTargets / numStates));
  }

  static calculateSuccessProbability(numStates, numTargets, iterations) {
    TheoreticalModel.validateParameters(numStates, numTargets);
    if (numTargets === 0) return 0.0;
    if (numTargets === numStates) return 1.0;

    const theta = TheoreticalModel.calculateTheta(numStates, numTargets);
    const s = Math.sin((2 * iterations + 1) * theta);
    return s * s;
  }

  static calculateOptimalIterations(numStates, numTargets) {
    TheoreticalModel.validateParameters(numStates, numTargets);
    if (numTargets === 0 || numTargets === numStates) {
      return 0;
    }
    const raw = (Math.PI * 0.25) * Math.sqrt(numStates / numTargets) - 0.5;
    return raw <= 0 ? 0 : Math.round(raw);
  }
}
