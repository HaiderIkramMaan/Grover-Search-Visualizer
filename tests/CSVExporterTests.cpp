#include "utils/CSVExporter.h"

#include <gtest/gtest.h>

#include <filesystem>
#include <fstream>
#include <stdexcept>
#include <string>
#include <vector>

namespace {

std::vector<std::string> readAllLines(const std::filesystem::path& path) {
    std::ifstream in(path);
    std::vector<std::string> lines;
    std::string line;
    while (std::getline(in, line)) {
        lines.push_back(line);
    }
    return lines;
}

} // namespace

TEST(CSVExporterTests, EscapesSpecialCharactersPerRFC4180) {
    EXPECT_EQ(gsv::CSVExporter::escapeField("plain_text"), "plain_text");
    EXPECT_EQ(gsv::CSVExporter::escapeField("a,b"), "\"a,b\"");
    EXPECT_EQ(gsv::CSVExporter::escapeField("say \"hi\""), "\"say \"\"hi\"\"\"");
    EXPECT_EQ(gsv::CSVExporter::escapeField("line1\nline2"), "\"line1\nline2\"");
}

TEST(CSVExporterTests, WritesHeaderRecordsAndAppendsWithoutCorruption) {
    const std::filesystem::path tempPath =
        std::filesystem::temp_directory_path() / "gsv_test_csv_exporter.csv";
    std::error_code ec;
    std::filesystem::remove(tempPath, ec);

    gsv::ExperimentRecord r1;
    r1.experimentName = "Exp_A";
    r1.qubits = 6U;
    r1.searchSpaceSize = 64U;
    r1.markedTargets = 1U;
    r1.groverIteration = 1U;
    r1.theoreticalSuccessProbability = 0.78125;
    r1.simulatedSuccessProbability = 0.78125;
    r1.groverOracleQueries = 1U;
    r1.classicalQueryCount = 64U;
    r1.simulatorWorkUnits = 64U;
    r1.measurementTrials = 1000U;
    r1.successfulMeasurements = 781U;
    r1.empiricalSuccessRate = 0.781;
    r1.notes = "Comma, and \"quotes\"";

    gsv::CSVExporter::writeRecords(tempPath, {r1}, 6);

    gsv::ExperimentRecord r2 = r1;
    r2.groverIteration = 2U;
    r2.notes = "Second row";
    gsv::CSVExporter::appendRecord(tempPath, r2, 6);

    const std::vector<std::string> lines = readAllLines(tempPath);
    ASSERT_EQ(lines.size(), 3U);
    EXPECT_EQ(lines[0], gsv::CSVExporter::getHeaderRow());
    EXPECT_NE(lines[1].find("0.781250"), std::string::npos);
    EXPECT_NE(lines[1].find("\"Comma, and \"\"quotes\"\"\""), std::string::npos);
    EXPECT_NE(lines[2].find("Second row"), std::string::npos);

    std::filesystem::remove(tempPath, ec);
}

TEST(CSVExporterTests, RejectsInvalidPathsAndPrecision) {
    gsv::ExperimentRecord rec;
    EXPECT_THROW(
        gsv::CSVExporter::writeRecords({}, {rec}),
        std::invalid_argument
    );
    EXPECT_THROW(
        gsv::CSVExporter::writeRecords(std::filesystem::temp_directory_path(), {rec}),
        std::invalid_argument
    );
    EXPECT_THROW(
        gsv::CSVExporter::formatRecord(rec, -1),
        std::invalid_argument
    );
}
