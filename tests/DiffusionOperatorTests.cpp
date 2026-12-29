#include "algorithms/DiffusionOperator.h"
#include "core/QuantumRegister.h"

#include <gtest/gtest.h>

#include <cmath>
#include <complex>
#include <cstddef>
#include <vector>

namespace {
constexpr double kTolerance = 1e-9;
} // namespace

TEST(DiffusionOperatorTests, CalculatesExactComplexMeanAmplitude) {
    gsv::QuantumRegister reg(2U); // N = 4
    reg.setAmplitude(0U, {0.5, 0.2});
    reg.setAmplitude(1U, {-0.1, 0.4});
    reg.setAmplitude(2U, {0.3, -0.6});
    reg.setAmplitude(3U, {0.1, 0.8});
    // Sum = (0.8, 0.8) -> Mean = (0.2, 0.2)

    const std::complex<double> mean =
        gsv::DiffusionOperator::calculateMeanAmplitude(reg);
    EXPECT_NEAR(mean.real(), 0.2, kTolerance);
    EXPECT_NEAR(mean.imag(), 0.2, kTolerance);
}

TEST(DiffusionOperatorTests, LeavesEqualSuperpositionUnchanged) {
    gsv::QuantumRegister reg(3U); // N = 8, all a_i = 1 / sqrt(8)
    const double uniformAmp = 1.0 / std::sqrt(8.0);

    const gsv::DiffusionOperator diffusion;
    diffusion.apply(reg);

    for (std::size_t i = 0; i < reg.getNumStates(); ++i) {
        EXPECT_NEAR(reg.getAmplitude(i).real(), uniformAmp, kTolerance);
        EXPECT_NEAR(reg.getAmplitude(i).imag(), 0.0, kTolerance);
    }
    EXPECT_TRUE(reg.isNormalized(kTolerance));
}

TEST(DiffusionOperatorTests, PerformsInversionAboutOriginalMeanCorrectly) {
    // 2 qubits (N = 4): after phase flip on state 0 -> [-0.5, 0.5, 0.5, 0.5]
    // Original mean = ( -0.5 + 0.5 + 0.5 + 0.5 ) / 4 = 0.25
    // 2 * mean = 0.5
    // Result: [0.5 - (-0.5), 0.5 - 0.5, 0.5 - 0.5, 0.5 - 0.5] = [1.0, 0.0, 0.0, 0.0]
    gsv::QuantumRegister reg(2U);
    reg.setAmplitude(0U, {-0.5, 0.0});

    const gsv::DiffusionOperator diffusion;
    diffusion.apply(reg);

    EXPECT_NEAR(reg.getAmplitude(0U).real(), 1.0, kTolerance);
    EXPECT_NEAR(reg.getAmplitude(1U).real(), 0.0, kTolerance);
    EXPECT_NEAR(reg.getAmplitude(2U).real(), 0.0, kTolerance);
    EXPECT_NEAR(reg.getAmplitude(3U).real(), 0.0, kTolerance);
    EXPECT_NEAR(reg.getTotalProbability(), 1.0, kTolerance);
    EXPECT_TRUE(reg.isNormalized(kTolerance));
}

TEST(DiffusionOperatorTests, PreservesNormalizationAndActsAsInvolutionOnComplexStates) {
    gsv::QuantumRegister reg(2U); // N = 4
    // Normalized complex state: |a_0|^2 + |a_1|^2 + |a_2|^2 + |a_3|^2 = 0.25 + 0.25 + 0.25 + 0.25 = 1.0
    reg.setAmplitude(0U, {0.3, 0.4});   // norm = 0.25
    reg.setAmplitude(1U, {-0.4, 0.3});  // norm = 0.25
    reg.setAmplitude(2U, {0.0, -0.5});  // norm = 0.25
    reg.setAmplitude(3U, {0.5, 0.0});   // norm = 0.25
    ASSERT_TRUE(reg.isNormalized(kTolerance));

    const std::vector<std::complex<double>> original = reg.getAmplitudes();
    const std::complex<double> originalMean =
        gsv::DiffusionOperator::calculateMeanAmplitude(reg);

    const gsv::DiffusionOperator diffusion;
    diffusion.apply(reg);

    // Check a_i' = 2 * mean - a_i for every state
    for (std::size_t i = 0; i < reg.getNumStates(); ++i) {
        const std::complex<double> expected = 2.0 * originalMean - original[i];
        EXPECT_NEAR(reg.getAmplitude(i).real(), expected.real(), kTolerance);
        EXPECT_NEAR(reg.getAmplitude(i).imag(), expected.imag(), kTolerance);
    }

    // Unitarity preserves total probability without calling normalize()
    EXPECT_NEAR(reg.getTotalProbability(), 1.0, kTolerance);
    EXPECT_TRUE(reg.isNormalized(kTolerance));

    // Diffusion operator is its own inverse: U_s * U_s = I
    diffusion.apply(reg);
    for (std::size_t i = 0; i < reg.getNumStates(); ++i) {
        EXPECT_NEAR(reg.getAmplitude(i).real(), original[i].real(), kTolerance);
        EXPECT_NEAR(reg.getAmplitude(i).imag(), original[i].imag(), kTolerance);
    }
}
