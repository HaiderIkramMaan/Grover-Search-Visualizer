#include "core/QuantumState.h"

#include <gtest/gtest.h>

#include <cmath>
#include <complex>
#include <limits>
#include <stdexcept>

namespace {
constexpr double kTolerance = 1e-9;
} // namespace

TEST(QuantumStateTests, DefaultConstructorInitializesZeroState) {
    const gsv::QuantumState state;

    EXPECT_EQ(state.getIndex(), 0U);
    EXPECT_NEAR(state.getAmplitude().real(), 0.0, kTolerance);
    EXPECT_NEAR(state.getAmplitude().imag(), 0.0, kTolerance);
    EXPECT_NEAR(state.getProbability(), 0.0, kTolerance);
}

TEST(QuantumStateTests, ParameterizedConstructorStoresIndexAndAmplitude) {
    const std::complex<double> amplitude{0.6, -0.8};
    const gsv::QuantumState state(5U, amplitude);

    EXPECT_EQ(state.getIndex(), 5U);
    EXPECT_NEAR(state.getAmplitude().real(), 0.6, kTolerance);
    EXPECT_NEAR(state.getAmplitude().imag(), -0.8, kTolerance);
}

TEST(QuantumStateTests, CalculatesProbabilityFromComplexMagnitudeSquared) {
    // |0.6 - 0.8i|^2 = 0.36 + 0.64 = 1.0
    const gsv::QuantumState normalizedState(2U, {0.6, -0.8});
    EXPECT_NEAR(normalizedState.getProbability(), 1.0, kTolerance);

    // |0.5 + 0.5i|^2 = 0.25 + 0.25 = 0.5
    const gsv::QuantumState halfProbState(3U, {0.5, 0.5});
    EXPECT_NEAR(halfProbState.getProbability(), 0.5, kTolerance);

    // |-1 / sqrt(8)|^2 = 0.125
    const double invSqrt8 = -1.0 / std::sqrt(8.0);
    const gsv::QuantumState negativeRealState(7U, {invSqrt8, 0.0});
    EXPECT_NEAR(negativeRealState.getProbability(), 0.125, kTolerance);
}

TEST(QuantumStateTests, SetAmplitudeUpdatesValueAndProbability) {
    gsv::QuantumState state(4U, {0.5, 0.0});
    EXPECT_NEAR(state.getProbability(), 0.25, kTolerance);

    state.setAmplitude({-0.5, 0.5});
    EXPECT_EQ(state.getIndex(), 4U);
    EXPECT_NEAR(state.getAmplitude().real(), -0.5, kTolerance);
    EXPECT_NEAR(state.getAmplitude().imag(), 0.5, kTolerance);
    EXPECT_NEAR(state.getProbability(), 0.5, kTolerance);
}

TEST(QuantumStateTests, RejectsNonFiniteAmplitudesOnConstructionAndUpdate) {
    const double nanVal = std::numeric_limits<double>::quiet_NaN();
    const double infVal = std::numeric_limits<double>::infinity();

    EXPECT_THROW(gsv::QuantumState(0U, {nanVal, 0.0}), std::invalid_argument);
    EXPECT_THROW(gsv::QuantumState(0U, {0.0, nanVal}), std::invalid_argument);
    EXPECT_THROW(gsv::QuantumState(1U, {infVal, 0.0}), std::invalid_argument);
    EXPECT_THROW(gsv::QuantumState(1U, {0.0, -infVal}), std::invalid_argument);

    gsv::QuantumState validState(2U, {0.5, -0.5});
    EXPECT_THROW(validState.setAmplitude({nanVal, 0.0}), std::invalid_argument);
    EXPECT_THROW(validState.setAmplitude({0.0, infVal}), std::invalid_argument);

    // Strong exception guarantee: prior valid amplitude remains intact.
    EXPECT_NEAR(validState.getAmplitude().real(), 0.5, kTolerance);
    EXPECT_NEAR(validState.getAmplitude().imag(), -0.5, kTolerance);
}
