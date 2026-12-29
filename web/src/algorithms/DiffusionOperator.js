/**
 * Grover diffusion operator performing in-place inversion about the mean in O(N) time.
 */
export class DiffusionOperator {
  static calculateMeanAmplitude(quantumRegister) {
    const n = quantumRegister.getNumStates();
    let sumRe = 0.0;
    let sumIm = 0.0;
    for (let i = 0; i < n; i += 1) {
      sumRe += quantumRegister.real[i];
      sumIm += quantumRegister.imag[i];
    }
    return { real: sumRe / n, imag: sumIm / n };
  }

  apply(quantumRegister) {
    const mean = DiffusionOperator.calculateMeanAmplitude(quantumRegister);
    const twoMeanRe = 2.0 * mean.real;
    const twoMeanIm = 2.0 * mean.imag;
    const n = quantumRegister.getNumStates();

    for (let i = 0; i < n; i += 1) {
      quantumRegister.real[i] = twoMeanRe - quantumRegister.real[i];
      quantumRegister.imag[i] = twoMeanIm - quantumRegister.imag[i];
    }
    quantumRegister.version += 1;
  }
}
