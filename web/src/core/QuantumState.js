/**
 * Represents a single computational basis state |i> and its complex amplitude.
 */
export class QuantumState {
  constructor(index = 0, real = 0, imag = 0) {
    if (!Number.isFinite(real) || !Number.isFinite(imag)) {
      throw new Error('QuantumState amplitude components must be finite numbers.');
    }
    this.index = index;
    this.real = real;
    this.imag = imag;
  }

  getProbability() {
    return this.real * this.real + this.imag * this.imag;
  }
}
