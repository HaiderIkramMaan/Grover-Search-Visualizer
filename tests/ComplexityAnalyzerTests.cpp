#include "algorithms/GroverAlgorithm.h"
#include "analysis/ComplexityAnalyzer.h"
#include "core/QuantumRegister.h"
#include "core/SearchSpace.h"

#include <gtest/gtest.h>

#include <stdexcept>

namespace {
constexpr double kTolerance = 1e-9;
} // namespace

TEST(ComplexityAnalyzerTests, ComputesClassicalAndGroverQueryMetricsForStandardSizes) {
    // N = 64, M = 1 -> optimal r = 6
    const auto c64 = gsv::ComplexityAnalyzer::analyze(64U, 1U, 6U);
    EXPECT_EQ(c64.classicalWorstCaseQueries, 64U);
    EXPECT_NEAR(c64.classicalAverageQueries, 32.5, kTolerance);
    EXPECT_EQ(c64.groverOracleQueries, 6U);
    EXPECT_EQ(c64.optimalGroverQueries, 6U);
    EXPECT_EQ(c64.classicalSimulatorWorkUnits, 384U); // 6 * 64
    ASSERT_TRUE(c64.queryReductionRatio.has_value());
    EXPECT_NEAR(*c64.queryReductionRatio, 64.0 / 6.0, kTolerance);
    EXPECT_EQ(c64.classicalComplexityLabel, "O(N)");
    EXPECT_EQ(c64.groverQueryComplexityLabel, "O(sqrt(N))");
    EXPECT_EQ(c64.classicalSimulatorComplexityLabel, "O(r * N) classical simulation work");

    // N = 256, M = 1 -> optimal r = 12
    EXPECT_EQ(gsv::ComplexityAnalyzer::calculateClassicalWorstCaseQueries(256U), 256U);
    EXPECT_EQ(gsv::ComplexityAnalyzer::calculateOptimalGroverQueries(256U, 1U), 12U);
    const auto c256 = gsv::ComplexityAnalyzer::analyze(256U, 1U, 12U);
    ASSERT_TRUE(c256.queryReductionRatio.has_value());
    EXPECT_NEAR(*c256.queryReductionRatio, 256.0 / 12.0, kTolerance);

    // N = 1024, M = 1 -> optimal r = 25
    const auto c1024Single = gsv::ComplexityAnalyzer::analyze(1024U, 1U, 25U);
    EXPECT_EQ(c1024Single.optimalGroverQueries, 25U);
    ASSERT_TRUE(c1024Single.queryReductionRatio.has_value());
    EXPECT_NEAR(*c1024Single.queryReductionRatio, 1024.0 / 25.0, kTolerance);

    // N = 1024, M = 4 -> optimal r = 12
    const auto c1024Multi = gsv::ComplexityAnalyzer::analyze(1024U, 4U, 12U);
    EXPECT_EQ(c1024Multi.optimalGroverQueries, 12U);
    EXPECT_EQ(c1024Multi.groverQueryComplexityLabel, "O(sqrt(N / M))");
    EXPECT_NEAR(c1024Multi.classicalAverageQueries, 1025.0 / 5.0, kTolerance);
    ASSERT_TRUE(c1024Multi.queryReductionRatio.has_value());
    EXPECT_NEAR(*c1024Multi.queryReductionRatio, 1024.0 / 12.0, kTolerance);
}

TEST(ComplexityAnalyzerTests, IntegratesWithLiveGroverAlgorithmAndSearchSpace) {
    gsv::QuantumRegister reg(4U); // N = 16
    gsv::SearchSpace space(4U);
    space.addTarget(3U);
    space.addTarget(11U); // M = 2

    const auto optimalReport = gsv::ComplexityAnalyzer::analyzeOptimal(space);
    EXPECT_EQ(optimalReport.optimalGroverQueries, 2U);
    EXPECT_EQ(optimalReport.groverOracleQueries, 2U);

    gsv::GroverAlgorithm grover(reg, space);
    grover.runIterations(2U);

    const auto liveReport = gsv::ComplexityAnalyzer::analyze(grover);
    EXPECT_EQ(liveReport.numStates, 16U);
    EXPECT_EQ(liveReport.numTargets, 2U);
    EXPECT_EQ(liveReport.groverIterations, 2U);
    EXPECT_EQ(liveReport.groverOracleQueries, 2U);
    EXPECT_EQ(liveReport.classicalSimulatorWorkUnits, 32U);
    ASSERT_TRUE(liveReport.queryReductionRatio.has_value());
    EXPECT_NEAR(*liveReport.queryReductionRatio, 8.0, kTolerance);
}

TEST(ComplexityAnalyzerTests, HandlesZeroTargetAllTargetAndZeroIterationCases) {
    // Zero targets
    const auto zeroReport = gsv::ComplexityAnalyzer::analyze(16U, 0U, 0U);
    EXPECT_EQ(zeroReport.classicalWorstCaseQueries, 16U);
    EXPECT_NEAR(zeroReport.classicalAverageQueries, 16.0, kTolerance);
    EXPECT_EQ(zeroReport.optimalGroverQueries, 0U);
    EXPECT_FALSE(zeroReport.queryReductionRatio.has_value());
    EXPECT_FALSE(zeroReport.statusNote.empty());

    // All targets
    const auto fullReport = gsv::ComplexityAnalyzer::analyze(16U, 16U, 0U);
    EXPECT_EQ(fullReport.classicalWorstCaseQueries, 16U);
    EXPECT_NEAR(fullReport.classicalAverageQueries, 1.0, kTolerance);
    EXPECT_EQ(fullReport.optimalGroverQueries, 0U);
    EXPECT_FALSE(fullReport.queryReductionRatio.has_value());

    // Valid target but zero iterations executed
    const auto zeroIterReport = gsv::ComplexityAnalyzer::analyze(16U, 1U, 0U);
    EXPECT_EQ(zeroIterReport.optimalGroverQueries, 3U);
    EXPECT_EQ(zeroIterReport.groverOracleQueries, 0U);
    EXPECT_FALSE(zeroIterReport.queryReductionRatio.has_value());
}

TEST(ComplexityAnalyzerTests, RejectsInvalidInputs) {
    EXPECT_THROW(
        gsv::ComplexityAnalyzer::calculateClassicalWorstCaseQueries(0U),
        std::invalid_argument
    );
    EXPECT_THROW(
        gsv::ComplexityAnalyzer::analyze(0U, 0U, 1U),
        std::invalid_argument
    );
    EXPECT_THROW(
        gsv::ComplexityAnalyzer::analyze(8U, 9U, 1U),
        std::invalid_argument
    );
}
