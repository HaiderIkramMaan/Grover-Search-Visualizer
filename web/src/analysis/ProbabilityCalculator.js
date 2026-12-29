/**
 * Computes basis-state, marked-target, and unmarked probabilities directly from QuantumRegister.
 */
export class ProbabilityCalculator {
  static calculateStateProbability(quantumRegister, index) {
    return quantumRegister.getProbability(index);
  }

  static calculateAllProbabilities(quantumRegister) {
    const n = quantumRegister.getNumStates();
    const probs = new Float64Array(n);
    for (let i = 0; i < n; i += 1) {
      const re = quantumRegister.real[i];
      const im = quantumRegister.imag[i];
      probs[i] = re * re + im * im;
    }
    return probs;
  }

  static calculateMarkedProbability(quantumRegister, searchSpace) {
    let sum = 0.0;
    for (const targetIndex of searchSpace.getTargetSet()) {
      sum += quantumRegister.getProbability(targetIndex);
    }
    return sum;
  }

  static calculateUnmarkedProbability(quantumRegister, searchSpace) {
    const targetSet = searchSpace.getTargetSet();
    const n = quantumRegister.getNumStates();
    let sum = 0.0;
    for (let i = 0; i < n; i += 1) {
      if (!targetSet.has(i)) {
        sum += quantumRegister.getProbability(i);
      }
    }
    return sum;
  }
}
