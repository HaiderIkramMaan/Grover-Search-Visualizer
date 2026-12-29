#include "algorithms/GroverAlgorithm.h"
#include "analysis/ProbabilityCalculator.h"
#include "analysis/TheoreticalModel.h"
#include "core/QuantumRegister.h"
#include "core/SearchSpace.h"

#include <gtest/gtest.h>

#include <cmath>
#include <cstddef>
#include <stdexcept>

namespace {
constexpr double kTolerance = 1e-9;
} // namespace

TEST(TheoreticalModelTests, CalculatesInitialProbabilityAndThetaAccurately) {
    EXPECT_NEAR(
        gsv::TheoreticalModel::calculateInitialSuccessProbability(8U, 1U),
        0.125,
        kTolerance
    );
    EXPECT_NEAR(
        gsv::TheoreticalModel::calculateSuccessProbability(8U, 1U, 0U),
        0.125,
        kTolerance
    );
    EXPECT_NEAR(
        gsv::TheoreticalModel::calculateTheta(16U, 1U),
        std::asin(0.25),
        kTolerance
    );
}

TEST(TheoreticalModelTests, MatchesExactBenchmarksAndPhase3Simulator) {
    // N = 8, M = 1, r = 1 -> 0.78125
    EXPECT_NEAR(
        gsv::TheoreticalModel::calculateSuccessProbability(8U, 1U, 1U),
        0.78125,
        kTolerance
    );

    // N = 16, M = 1, r = 1 -> 0.47265625; r = 3 -> 0.9613189697265625
    EXPECT_NEAR(
        gsv::TheoreticalModel::calculateSuccessProbability(16U, 1U, 1U),
        0.47265625,
        kTolerance
    );
    EXPECT_NEAR(
        gsv::TheoreticalModel::calculateSuccessProbability(16U, 1U, 3U),
        0.9613189697265625,
        kTolerance
    );

    // N = 64, M = 1: verify exact agreement with Phase 3 GroverAlgorithm across r = 0..6
    gsv::QuantumRegister reg64(6U);
    gsv::SearchSpace space64(6U);
    space64.addTarget(19U);
    gsv::GroverAlgorithm grover64(reg64, space64);

    for (std::size_t r = 0U; r <= 6U; ++r) {
        const double theoretical =
            gsv::TheoreticalModel::calculateSuccessProbability(space64, r);
        const double simulated =
            gsv::ProbabilityCalculator::calculateMarkedProbability(reg64, space64);
        EXPECT_NEAR(simulated, theoretical, kTolerance);
        if (r < 6U) {
            grover64.step();
        }
    }

    // Verify N = 64, M = 4, r = 3 (M/N = 1/16) -> 0.9613189697265625
    EXPECT_NEAR(
        gsv::TheoreticalModel::calculateSuccessProbability(64U, 4U, 3U),
        0.9613189697265625,
        kTolerance
    );
}

TEST(TheoreticalModelTests, MatchesSimulatorForMultipleMarkedTargets) {
    gsv::QuantumRegister reg(5U); // N = 32
    gsv::SearchSpace space(5U);
    space.addTarget(2U);
    space.addTarget(9U);
    space.addTarget(18U);
    space.addTarget(27U); // M = 4

    gsv::GroverAlgorithm grover(reg, space);

    for (std::size_t r = 0U; r <= 4U; ++r) {
        const double theoretical =
            gsv::TheoreticalModel::calculateSuccessProbability(space, r);
        const double simulated = grover.getTargetSuccessProbability();
        EXPECT_NEAR(simulated, theoretical, kTolerance);
        if (r < 4U) {
            grover.step();
        }
    }
}

TEST(TheoreticalModelTests, HandlesZeroTargetAllTargetAndOptimalIterations) {
    // Zero targets
    EXPECT_NEAR(gsv::TheoreticalModel::calculateTheta(16U, 0U), 0.0, kTolerance);
    EXPECT_NEAR(gsv::TheoreticalModel::calculateSuccessProbability(16U, 0U, 0U), 0.0, kTolerance);
    EXPECT_NEAR(gsv::TheoreticalModel::calculateSuccessProbability(16U, 0U, 5U), 0.0, kTolerance);
    EXPECT_EQ(gsv::TheoreticalModel::calculateOptimalIterations(16U, 0U), 0U);

    // All targets
    EXPECT_NEAR(gsv::TheoreticalModel::calculateSuccessProbability(16U, 16U, 0U), 1.0, kTolerance);
    EXPECT_NEAR(gsv::TheoreticalModel::calculateSuccessProbability(16U, 16U, 5U), 1.0, kTolerance);
    EXPECT_EQ(gsv::TheoreticalModel::calculateOptimalIterations(16U, 16U), 0U);

    // Standard optimal iteration counts
    EXPECT_EQ(gsv::TheoreticalModel::calculateOptimalIterations(8U, 1U), 2U);
    EXPECT_EQ(gsv::TheoreticalModel::calculateOptimalIterations(16U, 1U), 3U);
    EXPECT_EQ(gsv::TheoreticalModel::calculateOptimalIterations(64U, 1U), 6U);
    EXPECT_EQ(gsv::TheoreticalModel::calculateOptimalIterations(256U, 1U), 12U);
    EXPECT_EQ(gsv::TheoreticalModel::calculateOptimalIterations(1024U, 1U), 25U);
    EXPECT_EQ(gsv::TheoreticalModel::calculateOptimalIterations(1024U, 4U), 12U);

    // Majority marked safely clamps to 0
    EXPECT_EQ(gsv::TheoreticalModel::calculateOptimalIterations(4U, 3U), 0U);
}

TEST(TheoreticalModelTests, RejectsInvalidParameters) {
    EXPECT_THROW(gsv::TheoreticalModel::calculateTheta(0U, 0U), std::invalid_argument);
    EXPECT_THROW(gsv::TheoreticalModel::calculateTheta(8U, 9U), std::invalid_argument);
    EXPECT_THROW(
        gsv::TheoreticalModel::calculateSuccessProbability(0U, 0U, 1U),
        std::invalid_argument
    );
    EXPECT_THROW(
        gsv::TheoreticalModel::calculateSuccessProbability(8U, 9U, 1U),
        std::invalid_argument
    );
    EXPECT_THROW(
        gsv::TheoreticalModel::calculateOptimalIterations(0U, 0U),
        std::invalid_argument
    );
    EXPECT_THROW(
        gsv::TheoreticalModel::calculateOptimalIterations(8U, 9U),
        std::invalid_argument
    );
}
