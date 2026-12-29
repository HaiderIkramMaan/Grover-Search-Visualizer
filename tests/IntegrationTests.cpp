#include "algorithms/GroverAlgorithm.h"
#include "algorithms/LinearSearch.h"
#include "analysis/ComplexityAnalyzer.h"
#include "analysis/Experiment.h"
#include "analysis/Measurement.h"
#include "analysis/ProbabilityCalculator.h"
#include "analysis/TheoreticalModel.h"
#include "core/QuantumRegister.h"
#include "core/SearchSpace.h"

#include <gtest/gtest.h>

#include <cmath>
#include <cstddef>
#include <vector>

namespace {
constexpr double kTolerance = 1e-9;
} // namespace

TEST(IntegrationTests, VerifiesPhase7NumericalBenchmarksAcrossSimulatorAndTheory) {
    // 1. N = 8, M = 1, r = 1 -> exact 25/32 = 0.78125
    {
        gsv::QuantumRegister reg(3U);
        gsv::SearchSpace space(3U);
        space.addTarget(3U);
        gsv::GroverAlgorithm grover(reg, space);
        grover.runIterations(1U);

        const double theo = gsv::TheoreticalModel::calculateSuccessProbability(space, 1U);
        const double sim = gsv::ProbabilityCalculator::calculateMarkedProbability(reg, space);
        EXPECT_NEAR(theo, 0.78125, kTolerance);
        EXPECT_NEAR(sim, 0.78125, kTolerance);
        EXPECT_TRUE(reg.isNormalized(kTolerance));
    }

    // 2. N = 16, M = 1, r = 1 -> exact 121/256 = 0.47265625
    {
        gsv::QuantumRegister reg(4U);
        gsv::SearchSpace space(4U);
        space.addTarget(11U);
        gsv::GroverAlgorithm grover(reg, space);
        grover.runIterations(1U);

        const double theo = gsv::TheoreticalModel::calculateSuccessProbability(space, 1U);
        const double sim = gsv::ProbabilityCalculator::calculateMarkedProbability(reg, space);
        EXPECT_NEAR(theo, 0.47265625, kTolerance);
        EXPECT_NEAR(sim, 0.47265625, kTolerance);
        EXPECT_TRUE(reg.isNormalized(kTolerance));
    }

    // 3. N = 64, M = 1, r = 3 -> sin^2(7 * arcsin(1/8)) = 0.5913802863...
    {
        gsv::QuantumRegister reg(6U);
        gsv::SearchSpace space(6U);
        space.addTarget(29U);
        gsv::GroverAlgorithm grover(reg, space);
        grover.runIterations(3U);

        const double expected = std::pow(std::sin(7.0 * std::asin(1.0 / 8.0)), 2.0);
        const double theo = gsv::TheoreticalModel::calculateSuccessProbability(space, 3U);
        const double sim = gsv::ProbabilityCalculator::calculateMarkedProbability(reg, space);
        EXPECT_NEAR(theo, expected, kTolerance);
        EXPECT_NEAR(sim, expected, kTolerance);
        EXPECT_NEAR(sim, 0.5913802863, 1e-6);
        EXPECT_TRUE(reg.isNormalized(kTolerance));
    }
}

TEST(IntegrationTests, OptimalIterationFormulaMatchesAcrossGroverAndTheoreticalModel) {
    const std::vector<std::size_t> sizes{2U, 4U, 8U, 16U, 64U, 256U, 1024U, 4096U};
    for (std::size_t n : sizes) {
        const std::vector<std::size_t> targetCounts{0U, 1U, std::min<std::size_t>(2U, n), n / 2U, n};
        for (std::size_t m : targetCounts) {
            EXPECT_EQ(
                gsv::GroverAlgorithm::calculateOptimalIterations(n, m),
                gsv::TheoreticalModel::calculateOptimalIterations(n, m)
            );
        }
    }
}

TEST(IntegrationTests, FullPipelineWorksForMinimum1QubitAndMaximum12QubitGuiBounds) {
    // Minimum supported search space: 1 qubit (N = 2, M = 1)
    {
        gsv::QuantumRegister reg(1U);
        gsv::SearchSpace space(1U);
        space.addTarget(1U);

        gsv::GroverAlgorithm grover(reg, space);
        EXPECT_EQ(grover.getOptimalIterations(), 1U);
        grover.step();
        EXPECT_NEAR(
            gsv::ProbabilityCalculator::calculateMarkedProbability(reg, space),
            gsv::TheoreticalModel::calculateSuccessProbability(space, 1U),
            kTolerance
        );
        EXPECT_TRUE(reg.isNormalized(kTolerance));
    }

    // Maximum GUI search space: 12 qubits (N = 4096, M = 1, target = 2048)
    {
        gsv::QuantumRegister reg(12U);
        gsv::SearchSpace space(12U);
        space.addTarget(2048U);

        gsv::GroverAlgorithm grover(reg, space);
        const std::size_t optIter = grover.getOptimalIterations();
        EXPECT_EQ(optIter, 50U);

        grover.runIterations(optIter);

        // Verify natural unitarity preservation after 50 iterations without forced normalization
        EXPECT_TRUE(reg.isNormalized(kTolerance));
        const double theo = gsv::TheoreticalModel::calculateSuccessProbability(space, optIter);
        const double sim = gsv::ProbabilityCalculator::calculateMarkedProbability(reg, space);
        EXPECT_NEAR(sim, theo, kTolerance);
        EXPECT_GT(sim, 0.999);

        // Cached O(log N) prefix-sum measurement over 5,000 samples
        gsv::Measurement measurement(2026U);
        const auto summary = measurement.runTrials(reg, space, 5000U);
        EXPECT_GT(summary.empiricalSuccessRate, 0.99);

        // Classical linear search baseline
        gsv::LinearSearch linear;
        const auto linearRes = linear.search(space);
        EXPECT_TRUE(linearRes.found);
        ASSERT_TRUE(linearRes.foundIndex.has_value());
        EXPECT_EQ(*linearRes.foundIndex, 2048U);
        EXPECT_EQ(linearRes.queriesPerformed, 2049U);

        const auto complexity = gsv::ComplexityAnalyzer::analyze(grover);
        EXPECT_EQ(complexity.classicalWorstCaseQueries, 4096U);
        EXPECT_EQ(complexity.groverOracleQueries, 50U);
        EXPECT_EQ(complexity.classicalSimulatorWorkUnits, 50U * 4096U);
    }
}

TEST(IntegrationTests, VerifiesExperimentAPeakOscillationAndExperimentCQueryDecrease) {
    // Experiment A (N=64, M=1, r=0..12): increases to peak at r=6, then decreases
    const auto expA = gsv::Experiment::runExperimentA(6U, 1U, 12U, 500U, 42U);
    ASSERT_EQ(expA.size(), 13U);

    for (std::size_t r = 1U; r <= 6U; ++r) {
        EXPECT_GT(
            expA[r].simulatedSuccessProbability,
            expA[r - 1U].simulatedSuccessProbability
        );
    }
    EXPECT_GT(expA[6].simulatedSuccessProbability, 0.996);
    for (std::size_t r = 7U; r <= 12U; ++r) {
        EXPECT_LT(
            expA[r].simulatedSuccessProbability,
            expA[r - 1U].simulatedSuccessProbability
        );
    }

    // Experiment C (N=256, M=1,2,4,8): optimal Grover queries decrease strictly as M grows
    const auto expC = gsv::Experiment::runExperimentC(8U, {1U, 2U, 4U, 8U}, 500U, 42U);
    ASSERT_EQ(expC.size(), 4U);
    for (std::size_t i = 1U; i < expC.size(); ++i) {
        EXPECT_LT(expC[i].groverOracleQueries, expC[i - 1U].groverOracleQueries);
    }
}
