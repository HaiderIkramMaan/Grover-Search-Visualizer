/**
 * Phase oracle that negates amplitudes of marked target states in O(M) time.
 */
export class Oracle {
  constructor() {
    this.queryCount = 0;
  }

  apply(quantumRegister, searchSpace) {
    if (
      quantumRegister.getNumQubits() !== searchSpace.getNumQubits() ||
      quantumRegister.getNumStates() !== searchSpace.getSize()
    ) {
      throw new Error('Oracle requires compatible QuantumRegister and SearchSpace sizes.');
    }

    for (const targetIndex of searchSpace.getTargetSet()) {
      quantumRegister.real[targetIndex] = -quantumRegister.real[targetIndex];
      quantumRegister.imag[targetIndex] = -quantumRegister.imag[targetIndex];
    }
    quantumRegister.version += 1;
    this.queryCount += 1;
  }

  getQueryCount() {
    return this.queryCount;
  }

  resetQueryCount() {
    this.queryCount = 0;
  }
}
