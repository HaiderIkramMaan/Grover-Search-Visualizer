import { QuantumRegister } from './QuantumRegister.js';

/**
 * Represents the unstructured search space of size N = 2^n and marked target indices.
 * Uses a Set for O(1) average lookup and automatic deduplication.
 */
export class SearchSpace {
  constructor(numQubits) {
    QuantumRegister.validateQubitCount(numQubits);
    this.numQubits = numQubits;
    this.size = 1 << numQubits;
    this.targetIndices = new Set();
  }

  getNumQubits() {
    return this.numQubits;
  }

  getSize() {
    return this.size;
  }

  isValidIndex(index) {
    return Number.isInteger(index) && index >= 0 && index < this.size;
  }

  validateIndex(index) {
    if (!this.isValidIndex(index)) {
      throw new RangeError(
        `Target index ${index} is out of bounds for search space of size ${this.size}.`
      );
    }
  }

  addTarget(index) {
    this.validateIndex(index);
    if (this.targetIndices.has(index)) {
      return false;
    }
    this.targetIndices.add(index);
    return true;
  }

  removeTarget(index) {
    this.validateIndex(index);
    return this.targetIndices.delete(index);
  }

  clearTargets() {
    this.targetIndices.clear();
  }

  isTarget(index) {
    this.validateIndex(index);
    return this.targetIndices.has(index);
  }

  getTargetCount() {
    return this.targetIndices.size;
  }

  getTargetSet() {
    return this.targetIndices;
  }

  getTargets() {
    return Array.from(this.targetIndices).sort((a, b) => a - b);
  }
}
