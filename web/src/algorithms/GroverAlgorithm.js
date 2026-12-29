import { DiffusionOperator } from './DiffusionOperator.js';
import { Oracle } from './Oracle.js';

/**
 * Coordinates Oracle and DiffusionOperator iterations on an external register & search space.
 */
export class GroverAlgorithm {
  constructor(quantumRegister, searchSpace) {
    if (
      quantumRegister.getNumQubits() !== searchSpace.getNumQubits() ||
      quantumRegister.getNumStates() !== searchSpace.getSize()
    ) {
      throw new Error('GroverAlgorithm requires compatible QuantumRegister and SearchSpace.');
    }
    this.quantumRegister = quantumRegister;
    this.searchSpace = searchSpace;
    this.oracle = new Oracle();
    this.diffusion = new DiffusionOperator();
    this.iterationCount = 0;
  }

  step() {
    this.oracle.apply(this.quantumRegister, this.searchSpace);
    this.diffusion.apply(this.quantumRegister);
    this.iterationCount += 1;
  }

  runIterations(count) {
    for (let i = 0; i < count; i += 1) {
      this.step();
    }
  }

  reset() {
    this.quantumRegister.initializeEqualSuperposition();
    this.oracle.resetQueryCount();
    this.iterationCount = 0;
  }

  getIterationCount() {
    return this.iterationCount;
  }

  getOracleQueryCount() {
    return this.oracle.getQueryCount();
  }

  getOptimalIterations() {
    return GroverAlgorithm.calculateOptimalIterations(
      this.searchSpace.getSize(),
      this.searchSpace.getTargetCount()
    );
  }

  static calculateOptimalIterations(numStates, numTargets) {
    if (numStates <= 0 || numTargets < 0 || numTargets > numStates) {
      throw new Error(`Invalid parameters for optimal iterations (N=${numStates}, M=${numTargets}).`);
    }
    if (numTargets === 0 || numTargets === numStates) {
      return 0;
    }
    const raw = (Math.PI * 0.25) * Math.sqrt(numStates / numTargets) - 0.5;
    return raw <= 0 ? 0 : Math.round(raw);
  }
}
