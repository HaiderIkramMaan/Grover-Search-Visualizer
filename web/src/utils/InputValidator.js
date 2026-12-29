import { QuantumRegister } from '../core/QuantumRegister.js';

export const kMinGuiQubits = 1;
export const kMaxGuiQubits = 12;

/**
 * Validates qubit bounds (1..12) and parses comma/space-separated target lists safely.
 */
export class InputValidator {
  static validateQubitCount(qubits, maxQubits = kMaxGuiQubits) {
    if (!Number.isInteger(qubits) || qubits < kMinGuiQubits || qubits > maxQubits) {
      return {
        valid: false,
        message: `Qubits must be between ${kMinGuiQubits} and ${maxQubits}.`,
      };
    }
    return { valid: true, message: 'Valid qubit count.' };
  }

  static parseTargetIndices(rawInput, searchSpaceSize) {
    const tokens = String(rawInput)
      .replace(/[,;]/g, ' ')
      .trim()
      .split(/\s+/)
      .filter(Boolean);

    if (tokens.length === 0) {
      return {
        valid: false,
        targets: [],
        message: `Enter at least one target index in [0, ${searchSpaceSize - 1}].`,
      };
    }

    const unique = new Set();
    for (const token of tokens) {
      if (!/^\d+$/.test(token)) {
        return {
          valid: false,
          targets: [],
          message: `Invalid target index '${token}': expected non-negative integers.`,
        };
      }
      const value = Number(token);
      if (!Number.isSafeInteger(value) || value >= searchSpaceSize) {
        return {
          valid: false,
          targets: [],
          message: `Target index ${token} is out of range [0, ${searchSpaceSize - 1}].`,
        };
      }
      unique.add(value);
    }

    const targets = Array.from(unique).sort((a, b) => a - b);
    return {
      valid: true,
      targets,
      message: `Parsed ${targets.length} target(s).`,
    };
  }

  static validateConfiguration(qubits, rawTargets) {
    const qCheck = InputValidator.validateQubitCount(qubits);
    if (!qCheck.valid) return { valid: false, targets: [], message: qCheck.message };

    const size = QuantumRegister.calculateNumStates(qubits);
    return InputValidator.parseTargetIndices(rawTargets, size);
  }
}
