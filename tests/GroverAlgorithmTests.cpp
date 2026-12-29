#include "algorithms/DiffusionOperator.h"
#include "algorithms/GroverAlgorithm.h"
#include "algorithms/Oracle.h"
#include "core/QuantumRegister.h"
#include "core/SearchSpace.h"

#include <gtest/gtest.h>

#include <cmath>
#include <cstddef>
#include <stdexcept>

namespace {

constexpr double kTolerance = 1e-9;

double theoreticalSuccessProbability(
    std::size_t numStates,
    std::size_t numTargets,
    std::size_t iterations
) {
    const double theta = std::asin(
        std::sqrt(static_cast<double>(numTargets) / static_cast<double>(numStates))
    );
    const double value = std::sin((2.0 * static_cast<double>(iterations) + 1.0) * theta);
    return value * value;
}

} // namespace

TEST(GroverAlgorithmTests, OneIterationAppliesOracleThenDiffusionAndTracksCounters) {
    gsv::QuantumRegister groverReg(3U);
    gsv::QuantumRegister manualReg(3U);
    gsv::SearchSpace space(3U);
    space.addTarget(3U);

    gsv::GroverAlgorithm grover(groverReg, space);
    EXPECT_EQ(grover.getIterationCount(), 0U);
    EXPECT_EQ(grover.getOracleQueryCount(), 0U);

    grover.step();
    EXPECT_EQ(grover.getIterationCount(), 1U);
    EXPECT_EQ(grover.getOracleQueryCount(), 1U);

    // Manually execute Oracle -> Diffusion in exact order
    gsv::Oracle oracle;
    gsv::DiffusionOperator diffusion;
    oracle.apply(manualReg, space);
    diffusion.apply(manualReg);

    for (std::size_t i = 0; i < groverReg.getNumStates(); ++i) {
        EXPECT_NEAR(
            groverReg.getAmplitude(i).real(),
            manualReg.getAmplitude(i).real(),
            kTolerance
        );
        EXPECT_NEAR(
            groverReg.getAmplitude(i).imag(),
            manualReg.getAmplitude(i).imag(),
            kTolerance
        );
    }
}

TEST(GroverAlgorithmTests, MatchesExactTheoreticalProbabilitiesForN8M1) {
    gsv::QuantumRegister reg(3U); // N = 8
    gsv::SearchSpace space(3U);
    space.addTarget(5U);

    gsv::GroverAlgorithm grover(reg, space);
    EXPECT_EQ(grover.getOptimalIterations(), 2U);
    EXPECT_NEAR(grover.getTargetSuccessProbability(), 0.125, kTolerance);

    // r = 1: P(1) = sin^2(3 * arcsin(1 / sqrt(8))) = 25 / 32 = 0.78125
    grover.step();
    EXPECT_EQ(grover.getIterationCount(), 1U);
    EXPECT_EQ(grover.getOracleQueryCount(), 1U);
    EXPECT_NEAR(grover.getTargetSuccessProbability(), 0.78125, kTolerance);
    EXPECT_NEAR(
        grover.getTargetSuccessProbability(),
        theoreticalSuccessProbability(8U, 1U, 1U),
        kTolerance
    );
    EXPECT_TRUE(reg.isNormalized(kTolerance));

    // r = 2 (optimal): P(2) = 121 / 128 = 0.9453125
    grover.step();
    EXPECT_EQ(grover.getIterationCount(), 2U);
    EXPECT_EQ(grover.getOracleQueryCount(), 2U);
    EXPECT_NEAR(
        grover.getTargetSuccessProbability(),
        theoreticalSuccessProbability(8U, 1U, 2U),
        kTolerance
    );
    EXPECT_TRUE(reg.isNormalized(kTolerance));

    // r = 3 (overshoot): matches theoretical oscillation
    grover.step();
    EXPECT_NEAR(
        grover.getTargetSuccessProbability(),
        theoreticalSuccessProbability(8U, 1U, 3U),
        kTolerance
    );
    EXPECT_TRUE(reg.isNormalized(kTolerance));
}

TEST(GroverAlgorithmTests, MatchesExactTheoreticalProbabilitiesForN16M1) {
    gsv::QuantumRegister reg(4U); // N = 16
    gsv::SearchSpace space(4U);
    space.addTarget(9U);

    gsv::GroverAlgorithm grover(reg, space);
    EXPECT_EQ(grover.getOptimalIterations(), 3U);

    // r = 1: P(1) = (11 / 16)^2 = 121 / 256 = 0.47265625
    grover.step();
    EXPECT_NEAR(grover.getTargetSuccessProbability(), 0.47265625, kTolerance);
    EXPECT_TRUE(reg.isNormalized(kTolerance));

    // r = 2
    grover.step();
    EXPECT_NEAR(
        grover.getTargetSuccessProbability(),
        theoreticalSuccessProbability(16U, 1U, 2U),
        kTolerance
    );
    EXPECT_TRUE(reg.isNormalized(kTolerance));

    // r = 3 (optimal): P(3) = sin^2(7 * arcsin(1/4)) = 0.9613189697265625
    grover.step();
    EXPECT_NEAR(grover.getTargetSuccessProbability(), 0.9613189697265625, kTolerance);
    EXPECT_NEAR(
        grover.getTargetSuccessProbability(),
        theoreticalSuccessProbability(16U, 1U, 3U),
        kTolerance
    );
    EXPECT_EQ(grover.getIterationCount(), 3U);
    EXPECT_EQ(grover.getOracleQueryCount(), 3U);
    EXPECT_TRUE(reg.isNormalized(kTolerance));
}

TEST(GroverAlgorithmTests, MatchesExactTheoreticalProbabilitiesForN64) {
    // Case 1: N = 64, M = 1 across iterations r = 1..6 (optimal r = 6)
    gsv::QuantumRegister regSingle(6U); // N = 64
    gsv::SearchSpace spaceSingle(6U);
    spaceSingle.addTarget(42U);

    gsv::GroverAlgorithm groverSingle(regSingle, spaceSingle);
    EXPECT_EQ(groverSingle.getOptimalIterations(), 6U);

    for (std::size_t r = 1U; r <= 6U; ++r) {
        groverSingle.step();
        EXPECT_EQ(groverSingle.getIterationCount(), r);
        EXPECT_EQ(groverSingle.getOracleQueryCount(), r);
        EXPECT_NEAR(
            groverSingle.getTargetSuccessProbability(),
            theoreticalSuccessProbability(64U, 1U, r),
            kTolerance
        );
        EXPECT_TRUE(regSingle.isNormalized(kTolerance));
    }
    EXPECT_GT(groverSingle.getTargetSuccessProbability(), 0.996);

    // Case 2: N = 64, M = 4 (M / N = 1 / 16) -> optimal r = 3 gives P(3) = 0.9613189697265625
    gsv::QuantumRegister regMulti(6U);
    gsv::SearchSpace spaceMulti(6U);
    spaceMulti.addTarget(3U);
    spaceMulti.addTarget(17U);
    spaceMulti.addTarget(44U);
    spaceMulti.addTarget(61U);

    gsv::GroverAlgorithm groverMulti(regMulti, spaceMulti);
    EXPECT_EQ(groverMulti.getOptimalIterations(), 3U);

    groverMulti.runIterations(3U);
    EXPECT_EQ(groverMulti.getIterationCount(), 3U);
    EXPECT_EQ(groverMulti.getOracleQueryCount(), 3U);
    EXPECT_NEAR(
        groverMulti.getTargetSuccessProbability(),
        0.9613189697265625,
        kTolerance
    );
    EXPECT_NEAR(
        groverMulti.getTargetSuccessProbability(),
        theoreticalSuccessProbability(64U, 4U, 3U),
        kTolerance
    );
    EXPECT_TRUE(regMulti.isNormalized(kTolerance));
}

TEST(GroverAlgorithmTests, SupportsMultipleMarkedTargetsAcrossIterations) {
    gsv::QuantumRegister reg(5U); // N = 32
    gsv::SearchSpace space(5U);
    space.addTarget(0U);
    space.addTarget(7U);
    space.addTarget(13U);
    space.addTarget(21U);
    space.addTarget(31U); // M = 5

    gsv::GroverAlgorithm grover(reg, space);
    EXPECT_NEAR(grover.getTargetSuccessProbability(), 5.0 / 32.0, kTolerance);

    for (std::size_t r = 1U; r <= 5U; ++r) {
        grover.step();
        EXPECT_NEAR(
            grover.getTargetSuccessProbability(),
            theoreticalSuccessProbability(32U, 5U, r),
            kTolerance
        );
        EXPECT_NEAR(reg.getTotalProbability(), 1.0, kTolerance);
        EXPECT_TRUE(reg.isNormalized(kTolerance));
    }
}

TEST(GroverAlgorithmTests, HandlesZeroTargetsAndAllTargetsEdgeCases) {
    // Edge case 1: Zero marked targets (M = 0)
    gsv::QuantumRegister zeroReg(3U);
    gsv::SearchSpace zeroSpace(3U);
    gsv::GroverAlgorithm zeroGrover(zeroReg, zeroSpace);

    EXPECT_EQ(zeroGrover.getOptimalIterations(), 0U);
    zeroGrover.runIterations(3U);
    EXPECT_EQ(zeroGrover.getIterationCount(), 3U);
    EXPECT_EQ(zeroGrover.getOracleQueryCount(), 3U);
    EXPECT_NEAR(zeroGrover.getTargetSuccessProbability(), 0.0, kTolerance);
    EXPECT_TRUE(zeroReg.isNormalized(kTolerance));
    for (std::size_t i = 0; i < zeroReg.getNumStates(); ++i) {
        EXPECT_NEAR(zeroReg.getProbability(i), 0.125, kTolerance);
    }

    // Edge case 2: All items marked (M = N)
    gsv::QuantumRegister fullReg(3U);
    gsv::SearchSpace fullSpace(3U);
    for (std::size_t i = 0; i < fullSpace.getSize(); ++i) {
        fullSpace.addTarget(i);
    }

    gsv::GroverAlgorithm fullGrover(fullReg, fullSpace);
    EXPECT_EQ(fullGrover.getOptimalIterations(), 0U);
    EXPECT_NEAR(fullGrover.getTargetSuccessProbability(), 1.0, kTolerance);

    fullGrover.runIterations(2U);
    EXPECT_EQ(fullGrover.getIterationCount(), 2U);
    EXPECT_EQ(fullGrover.getOracleQueryCount(), 2U);
    EXPECT_NEAR(fullGrover.getTargetSuccessProbability(), 1.0, kTolerance);
    EXPECT_TRUE(fullReg.isNormalized(kTolerance));

    // Edge case 3: Majority marked (M = 3, N = 4) safely clamps to 0 iterations
    EXPECT_EQ(gsv::GroverAlgorithm::calculateOptimalIterations(4U, 3U), 0U);
}

TEST(GroverAlgorithmTests, ResetRestoresUniformSuperpositionAndClearsCounters) {
    gsv::QuantumRegister reg(4U); // N = 16
    gsv::SearchSpace space(4U);
    space.addTarget(6U);

    gsv::GroverAlgorithm grover(reg, space);
    grover.runIterations(3U);
    ASSERT_EQ(grover.getIterationCount(), 3U);
    ASSERT_EQ(grover.getOracleQueryCount(), 3U);
    ASSERT_GT(grover.getTargetSuccessProbability(), 0.95);

    grover.reset();
    EXPECT_EQ(grover.getIterationCount(), 0U);
    EXPECT_EQ(grover.getOracleQueryCount(), 0U);
    EXPECT_NEAR(grover.getTargetSuccessProbability(), 1.0 / 16.0, kTolerance);
    EXPECT_TRUE(reg.isNormalized(kTolerance));

    const auto distribution = grover.getProbabilityDistribution();
    ASSERT_EQ(distribution.size(), 16U);
    for (double p : distribution) {
        EXPECT_NEAR(p, 1.0 / 16.0, kTolerance);
    }

    // Re-running after reset reproduces the exact same result
    grover.runIterations(3U);
    EXPECT_EQ(grover.getIterationCount(), 3U);
    EXPECT_EQ(grover.getOracleQueryCount(), 3U);
    EXPECT_NEAR(grover.getTargetSuccessProbability(), 0.9613189697265625, kTolerance);
}

TEST(GroverAlgorithmTests, RejectsIncompatibleInputsAndInvalidOptimalParameters) {
    gsv::QuantumRegister reg(3U);
    gsv::SearchSpace space(4U);

    EXPECT_THROW(gsv::GroverAlgorithm(reg, space), std::invalid_argument);
    EXPECT_THROW(gsv::GroverAlgorithm::calculateOptimalIterations(0U, 0U), std::invalid_argument);
    EXPECT_THROW(gsv::GroverAlgorithm::calculateOptimalIterations(8U, 9U), std::invalid_argument);
}
