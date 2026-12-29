#include "algorithms/Oracle.h"
#include "core/QuantumRegister.h"
#include "core/SearchSpace.h"

#include <gtest/gtest.h>

#include <cmath>
#include <complex>
#include <cstddef>
#include <stdexcept>
#include <vector>

namespace {
constexpr double kTolerance = 1e-9;
} // namespace

TEST(OracleTests, FlipsSingleMarkedTargetAndLeavesOthersUnchanged) {
    gsv::QuantumRegister reg(3U); // N = 8
    gsv::SearchSpace space(3U);
    space.addTarget(5U);

    const double uniformAmp = 1.0 / std::sqrt(8.0);
    gsv::Oracle oracle;
    EXPECT_EQ(oracle.getQueryCount(), 0U);

    oracle.apply(reg, space);
    EXPECT_EQ(oracle.getQueryCount(), 1U);

    for (std::size_t i = 0; i < reg.getNumStates(); ++i) {
        const double expectedReal = (i == 5U) ? -uniformAmp : uniformAmp;
        EXPECT_NEAR(reg.getAmplitude(i).real(), expectedReal, kTolerance);
        EXPECT_NEAR(reg.getAmplitude(i).imag(), 0.0, kTolerance);
        // Flipping sign must not alter individual probabilities: |-a_i|^2 == |a_i|^2
        EXPECT_NEAR(reg.getProbability(i), 0.125, kTolerance);
    }

    EXPECT_NEAR(reg.getTotalProbability(), 1.0, kTolerance);
}

TEST(OracleTests, FlipsMultipleMarkedTargetsAndHandlesComplexAmplitudes) {
    gsv::QuantumRegister reg(3U); // N = 8
    gsv::SearchSpace space(3U);
    space.addTarget(1U);
    space.addTarget(4U);
    space.addTarget(6U);

    // Assign a non-trivial complex amplitude to one target and one non-target
    reg.setAmplitude(4U, {0.3, -0.4});
    reg.setAmplitude(2U, {-0.2, 0.5});

    const std::vector<std::complex<double>> beforeAmps = reg.getAmplitudes();
    const std::vector<double> beforeProbs = reg.getProbabilityDistribution();

    gsv::Oracle oracle;
    oracle.apply(reg, space);
    EXPECT_EQ(oracle.getQueryCount(), 1U);

    for (std::size_t i = 0; i < reg.getNumStates(); ++i) {
        const std::complex<double> expected =
            space.isTarget(i) ? -beforeAmps[i] : beforeAmps[i];
        EXPECT_NEAR(reg.getAmplitude(i).real(), expected.real(), kTolerance);
        EXPECT_NEAR(reg.getAmplitude(i).imag(), expected.imag(), kTolerance);
        EXPECT_NEAR(reg.getProbability(i), beforeProbs[i], kTolerance);
    }

    // Applying oracle a second time restores original signs
    oracle.apply(reg, space);
    EXPECT_EQ(oracle.getQueryCount(), 2U);
    for (std::size_t i = 0; i < reg.getNumStates(); ++i) {
        EXPECT_NEAR(reg.getAmplitude(i).real(), beforeAmps[i].real(), kTolerance);
        EXPECT_NEAR(reg.getAmplitude(i).imag(), beforeAmps[i].imag(), kTolerance);
    }

    oracle.resetQueryCount();
    EXPECT_EQ(oracle.getQueryCount(), 0U);
}

TEST(OracleTests, HandlesZeroTargetsAndAllTargetsEdgeCases) {
    gsv::QuantumRegister reg(2U); // N = 4
    gsv::SearchSpace emptySpace(2U);
    gsv::Oracle oracle;

    const auto initialAmps = reg.getAmplitudes();
    oracle.apply(reg, emptySpace);
    EXPECT_EQ(oracle.getQueryCount(), 1U);
    for (std::size_t i = 0; i < reg.getNumStates(); ++i) {
        EXPECT_NEAR(reg.getAmplitude(i).real(), initialAmps[i].real(), kTolerance);
        EXPECT_NEAR(reg.getAmplitude(i).imag(), initialAmps[i].imag(), kTolerance);
    }

    gsv::SearchSpace fullSpace(2U);
    for (std::size_t i = 0; i < fullSpace.getSize(); ++i) {
        fullSpace.addTarget(i);
    }

    oracle.apply(reg, fullSpace);
    EXPECT_EQ(oracle.getQueryCount(), 2U);
    for (std::size_t i = 0; i < reg.getNumStates(); ++i) {
        EXPECT_NEAR(reg.getAmplitude(i).real(), -initialAmps[i].real(), kTolerance);
        EXPECT_NEAR(reg.getProbability(i), 0.25, kTolerance);
    }
}

TEST(OracleTests, RejectsIncompatibleRegisterAndSearchSpace) {
    gsv::QuantumRegister reg(3U); // N = 8
    gsv::SearchSpace space(4U);   // N = 16
    space.addTarget(2U);

    gsv::Oracle oracle;
    EXPECT_THROW(oracle.apply(reg, space), std::invalid_argument);
    EXPECT_EQ(oracle.getQueryCount(), 0U);
}
