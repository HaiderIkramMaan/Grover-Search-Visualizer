#include "core/QuantumRegister.h"

#include <gtest/gtest.h>

#include <cmath>
#include <complex>
#include <cstddef>
#include <limits>
#include <stdexcept>
#include <vector>

namespace {
constexpr double kTolerance = 1e-9;
} // namespace

TEST(QuantumRegisterTests, ComputesCorrectStateCountsForOneToFourQubits) {
    const gsv::QuantumRegister reg1(1U);
    EXPECT_EQ(reg1.getNumQubits(), 1U);
    EXPECT_EQ(reg1.getNumStates(), 2U);

    const gsv::QuantumRegister reg2(2U);
    EXPECT_EQ(reg2.getNumQubits(), 2U);
    EXPECT_EQ(reg2.getNumStates(), 4U);

    const gsv::QuantumRegister reg3(3U);
    EXPECT_EQ(reg3.getNumQubits(), 3U);
    EXPECT_EQ(reg3.getNumStates(), 8U);

    const gsv::QuantumRegister reg4(4U);
    EXPECT_EQ(reg4.getNumQubits(), 4U);
    EXPECT_EQ(reg4.getNumStates(), 16U);

    const gsv::QuantumRegister reg12(12U);
    EXPECT_EQ(reg12.getNumQubits(), 12U);
    EXPECT_EQ(reg12.getNumStates(), 4096U);
}

TEST(QuantumRegisterTests, InitializesUniformEqualSuperposition) {
    // 3-qubit specification check: N = 8, a(i) = 1 / sqrt(8), P(i) = 0.125
    const gsv::QuantumRegister reg(3U);
    const double expectedAmp = 1.0 / std::sqrt(8.0);
    const double expectedProb = 0.125;

    ASSERT_EQ(reg.getNumStates(), 8U);
    ASSERT_EQ(reg.getAmplitudes().size(), 8U);

    for (std::size_t i = 0; i < reg.getNumStates(); ++i) {
        EXPECT_NEAR(reg.getAmplitude(i).real(), expectedAmp, kTolerance);
        EXPECT_NEAR(reg.getAmplitude(i).imag(), 0.0, kTolerance);
        EXPECT_NEAR(reg.getProbability(i), expectedProb, kTolerance);

        const gsv::QuantumState basisState = reg.getBasisState(i);
        EXPECT_EQ(basisState.getIndex(), i);
        EXPECT_NEAR(basisState.getAmplitude().real(), expectedAmp, kTolerance);
        EXPECT_NEAR(basisState.getProbability(), expectedProb, kTolerance);
    }

    EXPECT_NEAR(reg.getTotalProbability(), 1.0, kTolerance);
    EXPECT_TRUE(reg.isNormalized());
}

TEST(QuantumRegisterTests, ProbabilityDistributionAndTotalProbabilityAreAccurate) {
    for (std::size_t qubits = 1U; qubits <= 4U; ++qubits) {
        const gsv::QuantumRegister reg(qubits);
        const std::size_t numStates = reg.getNumStates();
        const double expectedProb = 1.0 / static_cast<double>(numStates);

        const std::vector<double> distribution = reg.getProbabilityDistribution();
        ASSERT_EQ(distribution.size(), numStates);

        for (double prob : distribution) {
            EXPECT_NEAR(prob, expectedProb, kTolerance);
        }

        EXPECT_NEAR(reg.getTotalProbability(), 1.0, kTolerance);
        EXPECT_TRUE(reg.isNormalized());
    }
}

TEST(QuantumRegisterTests, AmplitudeUpdatesDoNotSilentlyRenormalize) {
    gsv::QuantumRegister reg(2U); // N = 4, initial P(i) = 0.25

    reg.setAmplitude(1U, {1.0, 0.0}); // P(1) becomes 1.0; sum becomes 1.75
    EXPECT_NEAR(reg.getAmplitude(1U).real(), 1.0, kTolerance);
    EXPECT_NEAR(reg.getAmplitude(1U).imag(), 0.0, kTolerance);
    EXPECT_NEAR(reg.getProbability(1U), 1.0, kTolerance);
    EXPECT_NEAR(reg.getTotalProbability(), 1.75, kTolerance);
    EXPECT_FALSE(reg.isNormalized());

    // Resetting to equal superposition restores uniform amplitudes and norm 1.0
    reg.initializeEqualSuperposition();
    EXPECT_NEAR(reg.getTotalProbability(), 1.0, kTolerance);
    EXPECT_TRUE(reg.isNormalized());
}

TEST(QuantumRegisterTests, ExplicitNormalizeRestoresUnitTotalProbability) {
    gsv::QuantumRegister reg(2U); // N = 4
    reg.setAmplitude(0U, {1.0, 1.0});  // |a_0|^2 = 2.0
    reg.setAmplitude(1U, {0.0, -1.0}); // |a_1|^2 = 1.0
    reg.setAmplitude(2U, {1.0, 0.0});  // |a_2|^2 = 1.0
    reg.setAmplitude(3U, {0.0, 0.0});  // |a_3|^2 = 0.0
    // Unnormalized total probability = 4.0

    EXPECT_NEAR(reg.getTotalProbability(), 4.0, kTolerance);
    EXPECT_FALSE(reg.isNormalized());

    reg.normalize();

    EXPECT_TRUE(reg.isNormalized());
    EXPECT_NEAR(reg.getTotalProbability(), 1.0, kTolerance);
    EXPECT_NEAR(reg.getProbability(0U), 0.5, kTolerance);
    EXPECT_NEAR(reg.getProbability(1U), 0.25, kTolerance);
    EXPECT_NEAR(reg.getProbability(2U), 0.25, kTolerance);
    EXPECT_NEAR(reg.getProbability(3U), 0.0, kTolerance);
    EXPECT_NEAR(reg.getAmplitude(0U).real(), 0.5, kTolerance);
    EXPECT_NEAR(reg.getAmplitude(0U).imag(), 0.5, kTolerance);
}

TEST(QuantumRegisterTests, NormalizeThrowsOnAllZeroRegister) {
    gsv::QuantumRegister reg(1U);
    reg.setAmplitude(0U, {0.0, 0.0});
    reg.setAmplitude(1U, {0.0, 0.0});

    EXPECT_NEAR(reg.getTotalProbability(), 0.0, kTolerance);
    EXPECT_THROW(reg.normalize(), std::domain_error);
}

TEST(QuantumRegisterTests, RejectsInvalidQubitCounts) {
    EXPECT_THROW(gsv::QuantumRegister(0U), std::invalid_argument);
    EXPECT_THROW(
        gsv::QuantumRegister(gsv::QuantumRegister::kMaxQubits + 1U),
        std::invalid_argument
    );
    EXPECT_THROW(gsv::QuantumRegister(64U), std::invalid_argument);
    EXPECT_THROW(gsv::QuantumRegister(1000U), std::invalid_argument);
}

TEST(QuantumRegisterTests, RejectsOutOfBoundsIndicesAndNonFiniteAmplitudes) {
    gsv::QuantumRegister reg(3U); // Valid indices: 0..7

    EXPECT_THROW(reg.getAmplitude(8U), std::out_of_range);
    EXPECT_THROW(reg.getAmplitude(100U), std::out_of_range);
    EXPECT_THROW(reg.setAmplitude(8U, {0.5, 0.0}), std::out_of_range);
    EXPECT_THROW(reg.getProbability(8U), std::out_of_range);
    EXPECT_THROW(reg.getBasisState(8U), std::out_of_range);

    const double nanVal = std::numeric_limits<double>::quiet_NaN();
    const double infVal = std::numeric_limits<double>::infinity();
    EXPECT_THROW(reg.setAmplitude(0U, {nanVal, 0.0}), std::invalid_argument);
    EXPECT_THROW(reg.setAmplitude(0U, {0.0, infVal}), std::invalid_argument);
}
