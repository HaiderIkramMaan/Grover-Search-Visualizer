#include "analysis/Experiment.h"

#include <gtest/gtest.h>

#include <cstddef>
#include <filesystem>
#include <fstream>
#include <stdexcept>
#include <string>
#include <vector>

namespace {
constexpr double kTolerance = 1e-9;
} // namespace

TEST(ExperimentTests, ExperimentAProducesExpectedRecordsAndExportsCSV) {
    const std::filesystem::path tempCsv =
        std::filesystem::temp_directory_path() / "gsv_test_exp_a.csv";
    std::error_code ec;
    std::filesystem::remove(tempCsv, ec);

    const auto records = gsv::Experiment::runExperimentA(6U, 1U, 6U, 1000U, 42U, tempCsv);
    ASSERT_EQ(records.size(), 7U); // iterations 0..6

    for (std::size_t r = 0; r <= 6U; ++r) {
        EXPECT_EQ(records[r].qubits, 6U);
        EXPECT_EQ(records[r].searchSpaceSize, 64U);
        EXPECT_EQ(records[r].markedTargets, 1U);
        EXPECT_EQ(records[r].groverIteration, r);
        EXPECT_EQ(records[r].groverOracleQueries, r);
        EXPECT_EQ(records[r].classicalQueryCount, 64U);
        EXPECT_EQ(records[r].simulatorWorkUnits, r * 64U);
        EXPECT_NEAR(
            records[r].simulatedSuccessProbability,
            records[r].theoreticalSuccessProbability,
            kTolerance
        );
    }

    // Optimal r = 6 for N = 64, M = 1 exceeds 99.6% success probability
    EXPECT_GT(records[6].simulatedSuccessProbability, 0.996);

    // Reproducibility check with identical seed
    const auto repeated = gsv::Experiment::runExperimentA(6U, 1U, 6U, 1000U, 42U);
    ASSERT_EQ(repeated.size(), records.size());
    for (std::size_t i = 0; i < records.size(); ++i) {
        EXPECT_EQ(repeated[i].successfulMeasurements, records[i].successfulMeasurements);
    }

    // Verify CSV was created with header + 7 rows
    ASSERT_TRUE(std::filesystem::exists(tempCsv));
    std::ifstream in(tempCsv);
    std::size_t lineCount = 0;
    std::string line;
    while (std::getline(in, line)) {
        ++lineCount;
    }
    EXPECT_EQ(lineCount, 8U);

    std::filesystem::remove(tempCsv, ec);
}

TEST(ExperimentTests, ExperimentBProducesExpectedQueryScaling) {
    const auto records =
        gsv::Experiment::runExperimentB({4U, 6U, 8U, 10U}, 1U, 500U, 42U);
    ASSERT_EQ(records.size(), 4U);

    const std::vector<std::size_t> expectedN{16U, 64U, 256U, 1024U};
    const std::vector<std::size_t> expectedOptQueries{3U, 6U, 12U, 25U};

    for (std::size_t i = 0; i < records.size(); ++i) {
        EXPECT_EQ(records[i].searchSpaceSize, expectedN[i]);
        EXPECT_EQ(records[i].classicalQueryCount, expectedN[i]);
        EXPECT_EQ(records[i].groverOracleQueries, expectedOptQueries[i]);
        EXPECT_EQ(
            records[i].simulatorWorkUnits,
            expectedOptQueries[i] * expectedN[i]
        );
        EXPECT_NEAR(
            records[i].simulatedSuccessProbability,
            records[i].theoreticalSuccessProbability,
            kTolerance
        );
    }
}

TEST(ExperimentTests, ExperimentCSupportsMultipleMarkedTargetCounts) {
    const auto records =
        gsv::Experiment::runExperimentC(8U, {1U, 2U, 4U, 8U}, 500U, 42U);
    ASSERT_EQ(records.size(), 4U);

    const std::vector<std::size_t> expectedM{1U, 2U, 4U, 8U};
    const std::vector<std::size_t> expectedQueries{12U, 8U, 6U, 4U};

    for (std::size_t i = 0; i < records.size(); ++i) {
        EXPECT_EQ(records[i].searchSpaceSize, 256U);
        EXPECT_EQ(records[i].markedTargets, expectedM[i]);
        EXPECT_EQ(records[i].groverOracleQueries, expectedQueries[i]);
        EXPECT_NEAR(
            records[i].simulatedSuccessProbability,
            records[i].theoreticalSuccessProbability,
            kTolerance
        );
    }
}

TEST(ExperimentTests, RejectsInvalidExperimentParameters) {
    EXPECT_THROW(gsv::Experiment::runExperimentA(0U, 1U, 5U, 100U), std::invalid_argument);
    EXPECT_THROW(gsv::Experiment::runExperimentA(3U, 9U, 5U, 100U), std::invalid_argument);
    EXPECT_THROW(gsv::Experiment::runExperimentA(3U, 1U, 5U, 0U), std::invalid_argument);
    EXPECT_THROW(gsv::Experiment::runExperimentB({}, 1U, 100U), std::invalid_argument);
    EXPECT_THROW(gsv::Experiment::runExperimentC(4U, {}, 100U), std::invalid_argument);
    EXPECT_THROW(gsv::Experiment::runExperimentC(4U, {17U}, 100U), std::invalid_argument);
}
