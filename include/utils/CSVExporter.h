#pragma once

#include <cstddef>
#include <filesystem>
#include <string>
#include <vector>

namespace gsv {

/**
 * @brief Single tabular row exported for Grover Search experiments.
 */
struct ExperimentRecord {
    std::string experimentName;
    std::size_t qubits{0};
    std::size_t searchSpaceSize{0};
    std::size_t markedTargets{0};
    std::size_t groverIteration{0};
    double theoreticalSuccessProbability{0.0};
    double simulatedSuccessProbability{0.0};
    std::size_t groverOracleQueries{0};
    std::size_t classicalQueryCount{0};
    std::size_t simulatorWorkUnits{0};
    std::size_t measurementTrials{0};
    std::size_t successfulMeasurements{0};
    double empiricalSuccessRate{0.0};
    std::string notes;
};

/**
 * @brief Exports experiment records to RFC 4180-compatible CSV files.
 *
 * Supports creating new CSV files with headers, safely appending records without
 * corrupting existing rows, RFC 4180 text escaping, and explicit I/O error reporting.
 */
class CSVExporter {
public:
    static constexpr int kDefaultPrecision = 10;

    CSVExporter() noexcept = default;
    ~CSVExporter() = default;

    /**
     * @brief Escapes a CSV text field per RFC 4180 (quotes fields with commas, quotes, or newlines).
     */
    static std::string escapeField(const std::string& field);

    /**
     * @brief Returns the canonical CSV column header row.
     */
    static std::string getHeaderRow();

    /**
     * @brief Formats a single ExperimentRecord into a CSV line (without trailing newline).
     */
    static std::string formatRecord(
        const ExperimentRecord& record,
        int precision = kDefaultPrecision
    );

    /**
     * @brief Creates (or overwrites) a CSV file with the header row and all provided records.
     *
     * Automatically creates missing parent directories when valid.
     *
     * @throws std::invalid_argument if filePath is empty, points to a directory, or precision < 0.
     * @throws std::runtime_error if creating directories or writing fails.
     */
    static void writeRecords(
        const std::filesystem::path& filePath,
        const std::vector<ExperimentRecord>& records,
        int precision = kDefaultPrecision
    );

    /**
     * @brief Appends a single ExperimentRecord to an existing or new CSV file.
     *
     * Writes the header row automatically if the file does not exist or is empty.
     *
     * @throws std::invalid_argument if filePath is empty, points to a directory, or precision < 0.
     * @throws std::runtime_error if opening or writing fails.
     */
    static void appendRecord(
        const std::filesystem::path& filePath,
        const ExperimentRecord& record,
        int precision = kDefaultPrecision
    );

private:
    static void validatePathAndPrecision(
        const std::filesystem::path& filePath,
        int precision
    );
    static void ensureParentDirectoryExists(const std::filesystem::path& filePath);
};

} // namespace gsv
