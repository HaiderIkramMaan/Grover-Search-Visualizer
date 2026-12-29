import { ProbabilityCalculator } from './ProbabilityCalculator.js';

/**
 * Deterministic seedable PRNG (Mulberry32) for reproducible Monte Carlo trials.
 */
function createMulberry32(seed) {
  let state = seed >>> 0;
  return () => {
    state = (state + 0x6d2b79f5) >>> 0;
    let t = Math.imul(state ^ (state >>> 15), 1 | state);
    t = (t + Math.imul(t ^ (t >>> 7), 61 | t)) ^ t;
    return ((t ^ (t >>> 14)) >>> 0) / 4294967296;
  };
}

/**
 * Born-rule measurement using O(N) prefix sums + O(log N) upper_bound binary search,
 * with QuantumRegister version-keyed caching.
 */
export class Measurement {
  constructor(seed = 42) {
    this.rng = createMulberry32(seed);
    this.cachedRegister = null;
    this.cachedVersion = -1;
    this.cachedPrefixSums = null;
  }

  setSeed(seed) {
    this.rng = createMulberry32(seed);
  }

  invalidateCache() {
    this.cachedRegister = null;
    this.cachedVersion = -1;
    this.cachedPrefixSums = null;
  }

  static buildPrefixSums(probabilities, tolerance = 1e-6) {
    if (!probabilities || probabilities.length === 0) {
      throw new Error('Cannot build prefix sums from an empty distribution.');
    }
    const prefix = new Float64Array(probabilities.length);
    let cumulative = 0.0;
    for (let i = 0; i < probabilities.length; i += 1) {
      const p = probabilities[i];
      if (!Number.isFinite(p) || p < 0.0) {
        throw new Error(`Invalid probability at index ${i}.`);
      }
      cumulative += p;
      prefix[i] = cumulative;
    }
    if (cumulative <= 0.0 || Math.abs(cumulative - 1.0) > tolerance) {
      throw new Error(`Distribution is not normalized (sum = ${cumulative}).`);
    }
    prefix[prefix.length - 1] = 1.0;
    return prefix;
  }

  static selectIndexFromPrefixSums(prefixSums, randomValue) {
    let low = 0;
    let high = prefixSums.length;
    while (low < high) {
      const mid = (low + high) >>> 1;
      if (prefixSums[mid] <= randomValue) {
        low = mid + 1;
      } else {
        high = mid;
      }
    }
    return low >= prefixSums.length ? prefixSums.length - 1 : low;
  }

  ensureCacheUpToDate(quantumRegister) {
    if (
      this.cachedRegister === quantumRegister &&
      this.cachedVersion === quantumRegister.getVersion() &&
      this.cachedPrefixSums !== null
    ) {
      return;
    }
    const probs = ProbabilityCalculator.calculateAllProbabilities(quantumRegister);
    this.cachedPrefixSums = Measurement.buildPrefixSums(probs);
    this.cachedRegister = quantumRegister;
    this.cachedVersion = quantumRegister.getVersion();
  }

  measure(quantumRegister) {
    this.ensureCacheUpToDate(quantumRegister);
    return Measurement.selectIndexFromPrefixSums(this.cachedPrefixSums, this.rng());
  }

  measureWithSearchSpace(quantumRegister, searchSpace) {
    const measuredIndex = this.measure(quantumRegister);
    return {
      measuredIndex,
      isTarget: searchSpace.isTarget(measuredIndex),
      stateProbability: quantumRegister.getProbability(measuredIndex),
    };
  }

  runTrials(quantumRegister, searchSpace, trials) {
    this.ensureCacheUpToDate(quantumRegister);
    let successfulTrials = 0;
    for (let t = 0; t < trials; t += 1) {
      const idx = Measurement.selectIndexFromPrefixSums(this.cachedPrefixSums, this.rng());
      if (searchSpace.isTarget(idx)) {
        successfulTrials += 1;
      }
    }
    return {
      totalTrials: trials,
      successfulTrials,
      empiricalSuccessRate: successfulTrials / trials,
    };
  }
}
