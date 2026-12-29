import test from 'node:test';
import assert from 'node:assert/strict';

import { QuantumRegister } from '../src/core/QuantumRegister.js';
import { SearchSpace } from '../src/core/SearchSpace.js';
import { GroverAlgorithm } from '../src/algorithms/GroverAlgorithm.js';
import { LinearSearch } from '../src/algorithms/LinearSearch.js';
import { ProbabilityCalculator } from '../src/analysis/ProbabilityCalculator.js';
import { TheoreticalModel } from '../src/analysis/TheoreticalModel.js';
import { ComplexityAnalyzer } from '../src/analysis/ComplexityAnalyzer.js';
import { Measurement } from '../src/analysis/Measurement.js';
import { Experiment } from '../src/analysis/Experiment.js';
import { InputValidator } from '../src/utils/InputValidator.js';
import { CSVExporter } from '../src/utils/CSVExporter.js';

const TOL = 1e-9;

function assertNear(actual, expected, tol = TOL) {
  assert.ok(
    Math.abs(actual - expected) <= tol,
    `Expected ${actual} to be within ${tol} of ${expected}`
  );
}

test('Grover simulation matches exact theoretical probabilities (N=8, N=16, N=64, N=4096)', () => {
  // N = 8, M = 1, r = 1 -> 0.78125
  {
    const reg = new QuantumRegister(3);
    const space = new SearchSpace(3);
    space.addTarget(5);
    const grover = new GroverAlgorithm(reg, space);
    grover.runIterations(1);
    assertNear(ProbabilityCalculator.calculateMarkedProbability(reg, space), 0.78125);
    assertNear(TheoreticalModel.calculateSuccessProbability(8, 1, 1), 0.78125);
    assert.equal(reg.isNormalized(), true);
  }

  // N = 16, M = 1, r = 1 -> 0.47265625, r = 3 -> 0.9613189697265625
  {
    const reg = new QuantumRegister(4);
    const space = new SearchSpace(4);
    space.addTarget(5);
    const grover = new GroverAlgorithm(reg, space);
    grover.step();
    assertNear(ProbabilityCalculator.calculateMarkedProbability(reg, space), 0.47265625);
    grover.runIterations(2);
    assertNear(ProbabilityCalculator.calculateMarkedProbability(reg, space), 0.9613189697265625);
  }

  // N = 64, M = 1, r = 3 -> 0.5913802863, r = 6 -> 0.9965856808
  {
    const reg = new QuantumRegister(6);
    const space = new SearchSpace(6);
    space.addTarget(19);
    const grover = new GroverAlgorithm(reg, space);
    grover.runIterations(3);
    assertNear(
      ProbabilityCalculator.calculateMarkedProbability(reg, space),
      TheoreticalModel.calculateSuccessProbability(64, 1, 3)
    );
    grover.runIterations(3);
    assertNear(
      ProbabilityCalculator.calculateMarkedProbability(reg, space),
      TheoreticalModel.calculateSuccessProbability(64, 1, 6)
    );
    assert.ok(ProbabilityCalculator.calculateMarkedProbability(reg, space) > 0.996);
  }

  // N = 4096 (12 qubits), M = 1, optimal r = 50
  {
    const reg = new QuantumRegister(12);
    const space = new SearchSpace(12);
    space.addTarget(2048);
    const grover = new GroverAlgorithm(reg, space);
    assert.equal(grover.getOptimalIterations(), 50);
    grover.runIterations(50);
    assert.equal(reg.isNormalized(), true);
    assertNear(
      ProbabilityCalculator.calculateMarkedProbability(reg, space),
      TheoreticalModel.calculateSuccessProbability(4096, 1, 50)
    );
  }
});

test('LinearSearch, ComplexityAnalyzer, and InputValidator behave accurately', () => {
  const space = new SearchSpace(4);
  space.addTarget(5);
  const linear = new LinearSearch();
  const res = linear.search(space);
  assert.equal(res.found, true);
  assert.equal(res.foundIndex, 5);
  assert.equal(res.queriesPerformed, 6);

  const cmp = ComplexityAnalyzer.analyze(1024, 1, 25);
  assert.equal(cmp.classicalWorstCaseQueries, 1024);
  assert.equal(cmp.optimalGroverQueries, 25);
  assert.equal(cmp.classicalSimulatorWorkUnits, 25600);
  assertNear(cmp.queryReductionRatio, 1024 / 25);

  const valid = InputValidator.validateConfiguration(3, '7, 2, 5, 2');
  assert.equal(valid.valid, true);
  assert.deepEqual(valid.targets, [2, 5, 7]);

  assert.equal(InputValidator.validateConfiguration(3, '8').valid, false);
  assert.equal(InputValidator.validateConfiguration(13, '0').valid, false);
  assert.equal(InputValidator.validateConfiguration(3, '-1').valid, false);
});

test('Measurement prefix-sum binary search and version-keyed cache work accurately', () => {
  const reg = new QuantumRegister(2);
  reg.setAmplitude(0, 0, 0);
  reg.setAmplitude(1, 1, 0);
  reg.setAmplitude(2, 0, 0);
  reg.setAmplitude(3, 0, 0);

  const m = new Measurement(42);
  for (let i = 0; i < 10; i += 1) {
    assert.equal(m.measure(reg), 1);
  }

  // Mutate register -> version increments -> cache automatically refreshes
  reg.setAmplitude(1, 0, 0);
  reg.setAmplitude(3, 1, 0);
  for (let i = 0; i < 10; i += 1) {
    assert.equal(m.measure(reg), 3);
  }
});

test('Experiments A, B, C and RFC 4180 CSVExporter produce valid outputs', () => {
  const expA = Experiment.runExperimentA(6, 1, 12, 500, 42);
  assert.equal(expA.length, 13);
  assert.ok(expA[6].simulatedSuccessProbability > 0.996);

  const expB = Experiment.runExperimentB([4, 6, 8, 10], 1, 500, 42);
  assert.deepEqual(expB.map((r) => r.groverOracleQueries), [3, 6, 12, 25]);

  const expC = Experiment.runExperimentC(8, [1, 2, 4, 8], 500, 42);
  assert.deepEqual(expC.map((r) => r.groverOracleQueries), [12, 8, 6, 4]);

  assert.equal(CSVExporter.escapeField('a, "b"'), '"a, ""b"""');
  const csv = CSVExporter.toCSV(expB);
  assert.equal(csv.trim().split('\n').length, 5);
});
