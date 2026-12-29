#include "algorithms/GroverAlgorithm.h"
#include "analysis/Measurement.h"
#include "core/QuantumRegister.h"
#include "core/SearchSpace.h"

#include <gtest/gtest.h>

#include <cmath>
#include <cstddef>
#include <limits>
#include <stdexcept>
#include <vector>

namespace {
constexpr double kTolerance = 1e-9;
} // namespace

TEST(MeasurementTests, BuildsCorrectPrefixSumsAndSelectsExpectedBinarySearchIntervals) {
    // Specification example: [0.10, 0.20, 0.30, 0.40] -> [0.10, 0.30, 0.60, 1.00]
    const std::vector<double> probs{0.10, 0.20, 0.30, 0.40};
    const std::vector<double> prefix = gsv::Measurement::buildPrefixSums(probs);

    ASSERT_EQ(prefix.size(), 4U);
    EXPECT_NEAR(prefix[0], 0.10, kTolerance);
    EXPECT_NEAR(prefix[1], 0.30, kTolerance);
    EXPECT_NEAR(prefix[2], 0.60, kTolerance);
    EXPECT_NEAR(prefix[3], 1.00, kTolerance);

    EXPECT_EQ(gsv::Measurement::selectIndexFromPrefixSums(prefix, 0.00), 0U);
    EXPECT_EQ(gsv::Measurement::selectIndexFromPrefixSums(prefix, 0.099999), 0U);
    EXPECT_EQ(gsv::Measurement::selectIndexFromPrefixSums(prefix, prefix[0]), 1U);
    EXPECT_EQ(gsv::Measurement::selectIndexFromPrefixSums(prefix, 0.299999), 1U);
    EXPECT_EQ(gsv::Measurement::selectIndexFromPrefixSums(prefix, prefix[1]), 2U);
    EXPECT_EQ(gsv::Measurement::selectIndexFromPrefixSums(prefix, 0.599999), 2U);
    EXPECT_EQ(gsv::Measurement::selectIndexFromPrefixSums(prefix, prefix[2]), 3U);
    EXPECT_EQ(gsv::Measurement::selectIndexFromPrefixSums(prefix, 0.999999), 3U);

    // Zero-probability leading state is never selected even when randomValue == 0.0
    const std::vector<double> zeroLeading{0.0, 0.25, 0.0, 0.75};
    const std::vector<double> zeroPrefix = gsv::Measurement::buildPrefixSums(zeroLeading);
    EXPECT_EQ(gsv::Measurement::selectIndexFromPrefixSums(zeroPrefix, 0.0), 1U);
    EXPECT_EQ(gsv::Measurement::selectIndexFromPrefixSums(zeroPrefix, 0.25), 3U);
}

TEST(MeasurementTests, SingleMeasurementAndFixedSeedReproducibility) {
    const gsv::QuantumRegister reg(3U); // N = 8

    gsv::Measurement m1(12345U);
    gsv::Measurement m2(12345U);

    const std::size_t firstSample = m1.measure(reg);
    EXPECT_LT(firstSample, reg.getNumStates());
    EXPECT_EQ(firstSample, m2.measure(reg));

    const std::vector<std::size_t> seq1 = m1.measureMultiple(reg, 25U);
    const std::vector<std::size_t> seq2 = m2.measureMultiple(reg, 25U);
    EXPECT_EQ(seq1, seq2);
}

TEST(MeasurementTests, EmpiricalFrequenciesMatchExpectedDistributionStatistically) {
    // Non-uniform 2-qubit register with exact probabilities [0.10, 0.20, 0.30, 0.40]
    gsv::QuantumRegister reg(2U);
    reg.setAmplitude(0U, {std::sqrt(0.10), 0.0});
    reg.setAmplitude(1U, {std::sqrt(0.20), 0.0});
    reg.setAmplitude(2U, {std::sqrt(0.30), 0.0});
    reg.setAmplitude(3U, {std::sqrt(0.40), 0.0});

    gsv::Measurement measurement(2026U);
    constexpr std::size_t kTrials = 20000U;
    const std::vector<std::size_t> samples = measurement.measureMultiple(reg, kTrials);
    ASSERT_EQ(samples.size(), kTrials);

    std::vector<std::size_t> counts(4U, 0U);
    for (std::size_t idx : samples) {
        ASSERT_LT(idx, 4U);
        ++counts[idx];
    }

    const std::vector<double> expected{0.10, 0.20, 0.30, 0.40};
    for (std::size_t i = 0; i < 4U; ++i) {
        const double empirical =
            static_cast<double>(counts[i]) / static_cast<double>(kTrials);
        // 20,000 trials -> standard error <= 0.0035; 0.02 tolerance is > 5 sigma
        EXPECT_NEAR(empirical, expected[i], 0.02);
    }
}

TEST(MeasurementTests, CacheInvalidatesAutomaticallyWhenRegisterChanges) {
    gsv::QuantumRegister reg(2U); // N = 4
    // Put 100% probability on state 1
    reg.setAmplitude(0U, {0.0, 0.0});
    reg.setAmplitude(1U, {1.0, 0.0});
    reg.setAmplitude(2U, {0.0, 0.0});
    reg.setAmplitude(3U, {0.0, 0.0});

    gsv::Measurement measurement(77U);
    for (int i = 0; i < 10; ++i) {
        EXPECT_EQ(measurement.measure(reg), 1U);
    }

    // Mutate register so 100% probability moves to state 3
    reg.setAmplitude(1U, {0.0, 0.0});
    reg.setAmplitude(3U, {1.0, 0.0});

    // Cached prefix sums must automatically refresh via QuantumRegister::getVersion()
    for (int i = 0; i < 10; ++i) {
        EXPECT_EQ(measurement.measure(reg), 3U);
    }
}

TEST(MeasurementTests, SupportsGroverIterationsAndMultipleMarkedTargets) {
    gsv::QuantumRegister reg(4U); // N = 16
    gsv::SearchSpace space(4U);
    space.addTarget(3U);
    space.addTarget(11U); // M = 2

    gsv::GroverAlgorithm grover(reg, space);
    grover.runIterations(grover.getOptimalIterations()); // r = 2 -> P ~ 0.9453

    gsv::Measurement measurement(42U);
    const auto singleOutcome = measurement.measureWithSearchSpace(reg, space);
    EXPECT_LT(singleOutcome.measuredIndex, reg.getNumStates());
    EXPECT_EQ(singleOutcome.isTarget, space.isTarget(singleOutcome.measuredIndex));

    const auto summary = measurement.runTrials(reg, space, 5000U);
    EXPECT_EQ(summary.totalTrials, 5000U);
    EXPECT_NEAR(summary.empiricalSuccessRate, grover.getTargetSuccessProbability(), 0.025);
}

TEST(MeasurementTests, RejectsInvalidDistributionsAndParameters) {
    const double nanVal = std::numeric_limits<double>::quiet_NaN();

    EXPECT_THROW(gsv::Measurement::buildPrefixSums(std::vector<double>{}), std::invalid_argument);
    EXPECT_THROW(
        gsv::Measurement::buildPrefixSums(std::vector<double>{0.0, 0.0}),
        std::invalid_argument
    );
    EXPECT_THROW(
        gsv::Measurement::buildPrefixSums(std::vector<double>{-0.2, 1.2}),
        std::invalid_argument
    );
    EXPECT_THROW(
        gsv::Measurement::buildPrefixSums(std::vector<double>{nanVal, 1.0}),
        std::invalid_argument
    );
    EXPECT_THROW(
        gsv::Measurement::buildPrefixSums(std::vector<double>{0.3, 0.3}),
        std::invalid_argument
    );

    const std::vector<double> validPrefix{0.5, 1.0};
    EXPECT_THROW(
        gsv::Measurement::selectIndexFromPrefixSums(validPrefix, -0.01),
        std::invalid_argument
    );
    EXPECT_THROW(
        gsv::Measurement::selectIndexFromPrefixSums(validPrefix, 1.0),
        std::invalid_argument
    );

    gsv::QuantumRegister reg(3U);
    gsv::SearchSpace wrongSpace(4U);
    gsv::Measurement measurement(1U);
    EXPECT_THROW(measurement.measureWithSearchSpace(reg, wrongSpace), std::invalid_argument);
    EXPECT_THROW(measurement.measureMultiple(reg, 0U), std::invalid_argument);
    EXPECT_THROW(measurement.runTrials(reg, gsv::SearchSpace(3U), 0U), std::invalid_argument);
}
