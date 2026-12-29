#include "utils/CSVExporter.h"

#include <fstream>
#include <iomanip>
#include <sstream>
#include <stdexcept>

namespace gsv {

std::string CSVExporter::escapeField(const std::string& field) {
    bool needsQuotes = false;
    for (char ch : field) {
        if (ch == ',' || ch == '"' || ch == '\n' || ch == '\r') {
            needsQuotes = true;
            break;
        }
    }

    if (!needsQuotes) {
        return field;
    }

    std::string escaped;
    escaped.reserve(field.size() + 4U);
    escaped.push_back('"');
    for (char ch : field) {
        if (ch == '"') {
            escaped.push_back('"');
        }
        escaped.push_back(ch);
    }
    escaped.push_back('"');
    return escaped;
}

std::string CSVExporter::getHeaderRow() {
    return "experiment_name,"
           "qubits,"
           "search_space_size,"
           "marked_targets,"
           "grover_iteration,"
           "theoretical_success_probability,"
           "simulated_success_probability,"
           "grover_oracle_queries,"
           "classical_query_count,"
           "simulator_work_units,"
           "measurement_trials,"
           "successful_measurements,"
           "empirical_success_rate,"
           "notes";
}

std::string CSVExporter::formatRecord(
    const ExperimentRecord& record,
    int precision
) {
    if (precision < 0) {
        throw std::invalid_argument("CSV numeric precision must be non-negative.");
    }

    std::ostringstream oss;
    oss << std::fixed << std::setprecision(precision);
    oss << escapeField(record.experimentName) << ','
        << record.qubits << ','
        << record.searchSpaceSize << ','
        << record.markedTargets << ','
        << record.groverIteration << ','
        << record.theoreticalSuccessProbability << ','
        << record.simulatedSuccessProbability << ','
        << record.groverOracleQueries << ','
        << record.classicalQueryCount << ','
        << record.simulatorWorkUnits << ','
        << record.measurementTrials << ','
        << record.successfulMeasurements << ','
        << record.empiricalSuccessRate << ','
        << escapeField(record.notes);

    return oss.str();
}

void CSVExporter::writeRecords(
    const std::filesystem::path& filePath,
    const std::vector<ExperimentRecord>& records,
    int precision
) {
    validatePathAndPrecision(filePath, precision);
    ensureParentDirectoryExists(filePath);

    std::ofstream out(filePath, std::ios::out | std::ios::trunc);
    if (!out.is_open()) {
        throw std::runtime_error(
            "Failed to open CSV file for writing: " + filePath.string()
        );
    }

    out << getHeaderRow() << '\n';
    for (const ExperimentRecord& record : records) {
        out << formatRecord(record, precision) << '\n';
    }

    out.flush();
    if (!out.good()) {
        throw std::runtime_error(
            "I/O write error while writing CSV file: " + filePath.string()
        );
    }
}

void CSVExporter::appendRecord(
    const std::filesystem::path& filePath,
    const ExperimentRecord& record,
    int precision
) {
    validatePathAndPrecision(filePath, precision);
    ensureParentDirectoryExists(filePath);

    std::error_code ec;
    const bool fileExists = std::filesystem::exists(filePath, ec) && !ec;
    const bool writeHeader = !fileExists || (std::filesystem::file_size(filePath, ec) == 0U && !ec);

    std::ofstream out(filePath, std::ios::out | std::ios::app);
    if (!out.is_open()) {
        throw std::runtime_error(
            "Failed to open CSV file for appending: " + filePath.string()
        );
    }

    if (writeHeader) {
        out << getHeaderRow() << '\n';
    }
    out << formatRecord(record, precision) << '\n';

    out.flush();
    if (!out.good()) {
        throw std::runtime_error(
            "I/O write error while appending to CSV file: " + filePath.string()
        );
    }
}

void CSVExporter::validatePathAndPrecision(
    const std::filesystem::path& filePath,
    int precision
) {
    if (filePath.empty()) {
        throw std::invalid_argument("CSV output file path cannot be empty.");
    }
    if (precision < 0) {
        throw std::invalid_argument("CSV numeric precision must be non-negative.");
    }

    std::error_code ec;
    if (std::filesystem::exists(filePath, ec) &&
        std::filesystem::is_directory(filePath, ec)) {
        throw std::invalid_argument(
            "CSV output path points to an existing directory: " + filePath.string()
        );
    }
}

void CSVExporter::ensureParentDirectoryExists(const std::filesystem::path& filePath) {
    const std::filesystem::path parent = filePath.parent_path();
    if (parent.empty()) {
        return;
    }

    std::error_code ec;
    if (std::filesystem::exists(parent, ec)) {
        if (!std::filesystem::is_directory(parent, ec)) {
            throw std::runtime_error(
                "Parent path exists and is not a directory: " + parent.string()
            );
        }
        return;
    }

    if (!std::filesystem::create_directories(parent, ec) && ec) {
        throw std::runtime_error(
            "Failed to create parent directory for CSV export: " + parent.string()
        );
    }
}

} // namespace gsv
