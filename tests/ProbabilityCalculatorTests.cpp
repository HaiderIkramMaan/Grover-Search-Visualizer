#include "algorithms/GroverAlgorithm.h"
#include "analysis/ProbabilityCalculator.h"
#include "core/QuantumRegister.h"
#include "core/SearchSpace.h"

#include <gtest/gtest.h>

#include <cstddef>
#include <limits>
#include <stdexcept>
#include <vector>

namespace {
constexpr double kTolerance = 1e-9;
} // namespace

TEST(ProbabilityCalculatorTests, ComputesInitialEqualSuperpositionProbabilities) {
    const gsv::QuantumRegister reg(3U); // N = 8
    gsv::SearchSpace space(3U);
    space.addTarget(2U);

    EXPECT_NEAR(
        gsv::ProbabilityCalculator::calculateStateProbability(reg, 2U),
        0.125,
        kTolerance
    );

    const std::vector<double> probs =
        gsv::ProbabilityCalculator::calculateAllProbabilities(reg);
    ASSERT_EQ(probs.size(), 8U);
    for (double p : probs) {
        EXPECT_NEAR(p, 0.125, kTolerance);
        EXPECT_TRUE(gsv::ProbabilityCalculator::isValidProbability(p));
    }
    EXPECT_TRUE(gsv::ProbabilityCalculator::isValidDistribution(probs));

    EXPECT_NEAR(
        gsv::ProbabilityCalculator::calculateMarkedProbability(reg, space),
        0.125,
        kTolerance
    );
    EXPECT_NEAR(
        gsv::ProbabilityCalculator::calculateUnmarkedProbability(reg, space),
        0.875,
        kTolerance
    );
    EXPECT_NEAR(
        gsv::ProbabilityCalculator::calculateTotalProbability(reg),
        1.0,
        kTolerance
    );
}

TEST(ProbabilityCalculatorTests, ComputesMarkedAndUnmarkedProbabilitiesForMultipleTargets) {
    gsv::QuantumRegister reg(4U); // N = 16
    gsv::SearchSpace space(4U);
    space.addTarget(1U);
    space.addTarget(5U);
    space.addTarget(12U); // M = 3

    gsv::GroverAlgorithm grover(reg, space);
    grover.runIterations(2U);

    const double marked =
        gsv::ProbabilityCalculator::calculateMarkedProbability(reg, space);
    const double unmarked =
        gsv::ProbabilityCalculator::calculateUnmarkedProbability(reg, space);
    const double total =
        gsv::ProbabilityCalculator::calculateTotalProbability(reg);

    EXPECT_NEAR(marked, grover.getTargetSuccessProbability(), kTolerance);
    EXPECT_NEAR(marked + unmarked, total, kTolerance);
    EXPECT_NEAR(total, 1.0, kTolerance);
    EXPECT_TRUE(gsv::ProbabilityCalculator::isValidProbability(marked));
    EXPECT_TRUE(gsv::ProbabilityCalculator::isValidProbability(unmarked));
}

TEST(ProbabilityCalculatorTests, DoesNotArtificiallyNormalizeUnnormalizedRegister) {
    gsv::QuantumRegister reg(2U); // N = 4, initial P(i) = 0.25
    gsv::SearchSpace space(2U);
    space.addTarget(0U);

    reg.setAmplitude(0U, {1.0, 0.0}); // P(0) = 1.0; unmarked sum = 0.75; total = 1.75

    EXPECT_NEAR(
        gsv::ProbabilityCalculator::calculateMarkedProbability(reg, space),
        1.0,
        kTolerance
    );
    EXPECT_NEAR(
        gsv::ProbabilityCalculator::calculateUnmarkedProbability(reg, space),
        0.75,
        kTolerance
    );
    EXPECT_NEAR(
        gsv::ProbabilityCalculator::calculateTotalProbability(reg),
        1.75,
        kTolerance
    );

    const auto probs = gsv::ProbabilityCalculator::calculateAllProbabilities(reg);
    EXPECT_FALSE(gsv::ProbabilityCalculator::isValidDistribution(probs));
}

TEST(ProbabilityCalculatorTests, ValidatesProbabilityValuesAndRejectsInvalidInputs) {
    const double nanVal = std::numeric_limits<double>::quiet_NaN();
    EXPECT_TRUE(gsv::ProbabilityCalculator::isValidProbability(0.0));
    EXPECT_TRUE(gsv::ProbabilityCalculator::isValidProbability(1.0));
    EXPECT_FALSE(gsv::ProbabilityCalculator::isValidProbability(-0.01));
    EXPECT_FALSE(gsv::ProbabilityCalculator::isValidProbability(1.01));
    EXPECT_FALSE(gsv::ProbabilityCalculator::isValidProbability(nanVal));
    EXPECT_FALSE(gsv::ProbabilityCalculator::isValidDistribution({}));
    EXPECT_FALSE(gsv::ProbabilityCalculator::isValidDistribution({0.4, 0.4}));

    const gsv::QuantumRegister reg(3U); // N = 8
    const gsv::SearchSpace incompatibleSpace(4U); // N = 16

    EXPECT_THROW(
        gsv::ProbabilityCalculator::calculateStateProbability(reg, 8U),
        std::out_of_range
    );
    EXPECT_THROW(
        gsv::ProbabilityCalculator::calculateMarkedProbability(reg, incompatibleSpace),
        std::invalid_argument
    );
    EXPECT_THROW(
        gsv::ProbabilityCalculator::calculateUnmarkedProbability(reg, incompatibleSpace),
        std::invalid_argument
    );
}
