import { QuantumState } from './QuantumState.js';

/**
 * Owns and manages the n-qubit state vector of size N = 2^n using typed arrays
 * (single source of truth for real and imaginary amplitudes).
 */
export class QuantumRegister {
  static kMinQubits = 1;
  static kMaxQubits = 16;
  static kDefaultTolerance = 1e-9;

  constructor(numQubits) {
    QuantumRegister.validateQubitCount(numQubits);
    this.numQubits = numQubits;
    this.numStates = 1 << numQubits;
    this.real = new Float64Array(this.numStates);
    this.imag = new Float64Array(this.numStates);
    this.version = 0;
    this.initializeEqualSuperposition();
  }

  static validateQubitCount(numQubits) {
    if (
      !Number.isInteger(numQubits) ||
      numQubits < QuantumRegister.kMinQubits ||
      numQubits > QuantumRegister.kMaxQubits
    ) {
      throw new Error(
        `Qubit count must be an integer between ${QuantumRegister.kMinQubits} and ${QuantumRegister.kMaxQubits}.`
      );
    }
  }

  static calculateNumStates(numQubits) {
    QuantumRegister.validateQubitCount(numQubits);
    return 1 << numQubits;
  }

  getNumQubits() {
    return this.numQubits;
  }

  getNumStates() {
    return this.numStates;
  }

  getVersion() {
    return this.version;
  }

  initializeEqualSuperposition() {
    const uniform = 1.0 / Math.sqrt(this.numStates);
    this.real.fill(uniform);
    this.imag.fill(0.0);
    this.version += 1;
  }

  validateIndex(index) {
    if (!Number.isInteger(index) || index < 0 || index >= this.numStates) {
      throw new RangeError(
        `Basis-state index ${index} is out of range [0, ${this.numStates - 1}].`
      );
    }
  }

  getAmplitude(index) {
    this.validateIndex(index);
    return { real: this.real[index], imag: this.imag[index] };
  }

  setAmplitude(index, real, imag = 0.0) {
    this.validateIndex(index);
    if (!Number.isFinite(real) || !Number.isFinite(imag)) {
      throw new Error('Amplitude components must be finite numbers.');
    }
    this.real[index] = real;
    this.imag[index] = imag;
    this.version += 1;
  }

  getBasisState(index) {
    this.validateIndex(index);
    return new QuantumState(index, this.real[index], this.imag[index]);
  }

  getProbability(index) {
    this.validateIndex(index);
    const re = this.real[index];
    const im = this.imag[index];
    return re * re + im * im;
  }

  getTotalProbability() {
    let sum = 0.0;
    for (let i = 0; i < this.numStates; i += 1) {
      const re = this.real[i];
      const im = this.imag[i];
      sum += re * re + im * im;
    }
    return sum;
  }

  isNormalized(tolerance = QuantumRegister.kDefaultTolerance) {
    return Math.abs(this.getTotalProbability() - 1.0) <= tolerance;
  }

  normalize() {
    const total = this.getTotalProbability();
    if (total <= 0.0 || !Number.isFinite(total)) {
      throw new Error('Cannot normalize a register with zero total probability.');
    }
    const scale = 1.0 / Math.sqrt(total);
    for (let i = 0; i < this.numStates; i += 1) {
      this.real[i] *= scale;
      this.imag[i] *= scale;
    }
    this.version += 1;
  }
}
