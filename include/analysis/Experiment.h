#pragma once

#include "utils/CSVExporter.h"

#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <vector>

namespace gsv {

/**
 * @brief Coordinates reproducible Grover Search Experiments A, B, and C.
 *
 * Independent of SFML; combines QuantumRegister, SearchSpace, GroverAlgorithm,
 * ProbabilityCalculator, TheoreticalModel, ComplexityAnalyzer, Measurement,
 * and CSVExporter.
 */
class Experiment {
public:
    static constexpr std::uint32_t kDefaultSeed = 42U;
    static constexpr std::size_t kDefaultMeasurementTrials = 1000U;

    Experiment() noexcept = default;
    ~Experiment() = default;

    /**
     * @brief Experiment A: Success probability vs. Grover iterations.
     *
     * Default parameters: qubits = 6 (N = 64), markedTargets = 1,
     * maxIterations = 12, measurementTrials = 1000.
     *
     * If outputCsvPath is non-empty, exports all collected records to CSV.
     */
    static std::vector<ExperimentRecord> runExperimentA(
        std::size_t qubits = 6U,
        std::size_t markedTargets = 1U,
        std::size_t maxIterations = 12U,
        std::size_t measurementTrials = kDefaultMeasurementTrials,
        std::uint32_t seed = kDefaultSeed,
        const std::filesystem::path& outputCsvPath = {}
    );

    /**
     * @brief Experiment B: Theoretical query scaling as search-space size N grows.
     *
     * Default qubit list: {4, 6, 8, 10} (N = 16, 64, 256, 1024), markedTargets = 1.
     * Records classical worst-case queries O(N), optimal Grover oracle queries
     * O(sqrt(N/M)), theoretical & simulated success probabilities, and classical
     * state-vector simulator work O(r * N) separately.
     */
    static std::vector<ExperimentRecord> runExperimentB(
        const std::vector<std::size_t>& qubitList = {4U, 6U, 8U, 10U},
        std::size_t markedTargets = 1U,
        std::size_t measurementTrials = kDefaultMeasurementTrials,
        std::uint32_t seed = kDefaultSeed,
        const std::filesystem::path& outputCsvPath = {}
    );

    /**
     * @brief Experiment C: Effect of multiple marked targets on fixed N = 2^qubits.
     *
     * Default parameters: qubits = 8 (N = 256), targetCounts = {1, 2, 4, 8}.
     */
    static std::vector<ExperimentRecord> runExperimentC(
        std::size_t qubits = 8U,
        const std::vector<std::size_t>& targetCounts = {1U, 2U, 4U, 8U},
        std::size_t measurementTrials = kDefaultMeasurementTrials,
        std::uint32_t seed = kDefaultSeed,
        const std::filesystem::path& outputCsvPath = {}
    );
};

} // namespace gsv
