#include "analysis/Experiment.h"

#include "algorithms/GroverAlgorithm.h"
#include "analysis/ComplexityAnalyzer.h"
#include "analysis/Measurement.h"
#include "analysis/ProbabilityCalculator.h"
#include "analysis/TheoreticalModel.h"
#include "core/QuantumRegister.h"
#include "core/SearchSpace.h"

#include <stdexcept>
#include <string>

namespace gsv {

namespace {

void populateMarkedTargets(SearchSpace& space, std::size_t markedTargets) {
    if (markedTargets > space.getSize()) {
        throw std::invalid_argument(
            "Marked target count (" + std::to_string(markedTargets) +
            ") exceeds search-space size (" + std::to_string(space.getSize()) + ")."
        );
    }

    for (std::size_t i = 0; i < markedTargets; ++i) {
        space.addTarget(i);
    }
}

} // namespace

std::vector<ExperimentRecord> Experiment::runExperimentA(
    std::size_t qubits,
    std::size_t markedTargets,
    std::size_t maxIterations,
    std::size_t measurementTrials,
    std::uint32_t seed,
    const std::filesystem::path& outputCsvPath
) {
    if (measurementTrials == 0) {
        throw std::invalid_argument("Experiment A requires measurementTrials > 0.");
    }

    QuantumRegister quantumRegister(qubits);
    SearchSpace searchSpace(qubits);
    populateMarkedTargets(searchSpace, markedTargets);

    GroverAlgorithm grover(quantumRegister, searchSpace);
    Measurement measurement(seed);

    const std::size_t numStates = searchSpace.getSize();
    const std::size_t classicalWorstCase =
        ComplexityAnalyzer::calculateClassicalWorstCaseQueries(numStates);

    std::vector<ExperimentRecord> records;
    records.reserve(maxIterations + 1U);

    for (std::size_t iteration = 0; iteration <= maxIterations; ++iteration) {
        const double theoreticalProb =
            TheoreticalModel::calculateSuccessProbability(searchSpace, iteration);
        const double simulatedProb =
            ProbabilityCalculator::calculateMarkedProbability(quantumRegister, searchSpace);
        const MeasurementSummary summary =
            measurement.runTrials(quantumRegister, searchSpace, measurementTrials);

        ExperimentRecord record;
        record.experimentName = "Experiment_A_Probability_vs_Iterations";
        record.qubits = qubits;
        record.searchSpaceSize = numStates;
        record.markedTargets = markedTargets;
        record.groverIteration = iteration;
        record.theoreticalSuccessProbability = theoreticalProb;
        record.simulatedSuccessProbability = simulatedProb;
        record.groverOracleQueries = grover.getOracleQueryCount();
        record.classicalQueryCount = classicalWorstCase;
        record.simulatorWorkUnits = iteration * numStates;
        record.measurementTrials = summary.totalTrials;
        record.successfulMeasurements = summary.successfulTrials;
        record.empiricalSuccessRate = summary.empiricalSuccessRate;
        record.notes = "Theoretical and simulated probabilities vs empirical sampling";
        records.push_back(record);

        if (iteration < maxIterations) {
            grover.step();
        }
    }

    if (!outputCsvPath.empty()) {
        CSVExporter::writeRecords(outputCsvPath, records);
    }

    return records;
}

std::vector<ExperimentRecord> Experiment::runExperimentB(
    const std::vector<std::size_t>& qubitList,
    std::size_t markedTargets,
    std::size_t measurementTrials,
    std::uint32_t seed,
    const std::filesystem::path& outputCsvPath
) {
    if (qubitList.empty()) {
        throw std::invalid_argument("Experiment B requires a non-empty qubitList.");
    }
    if (measurementTrials == 0) {
        throw std::invalid_argument("Experiment B requires measurementTrials > 0.");
    }

    Measurement measurement(seed);
    std::vector<ExperimentRecord> records;
    records.reserve(qubitList.size());

    for (std::size_t qubits : qubitList) {
        QuantumRegister quantumRegister(qubits);
        SearchSpace searchSpace(qubits);
        populateMarkedTargets(searchSpace, markedTargets);

        const ComplexityComparison optimalComplexity =
            ComplexityAnalyzer::analyzeOptimal(searchSpace);
        const std::size_t optimalIterations = optimalComplexity.optimalGroverQueries;

        GroverAlgorithm grover(quantumRegister, searchSpace);
        grover.runIterations(optimalIterations);

        const double theoreticalProb =
            TheoreticalModel::calculateSuccessProbability(searchSpace, optimalIterations);
        const double simulatedProb =
            ProbabilityCalculator::calculateMarkedProbability(quantumRegister, searchSpace);
        const MeasurementSummary summary =
            measurement.runTrials(quantumRegister, searchSpace, measurementTrials);

        ExperimentRecord record;
        record.experimentName = "Experiment_B_Query_Scaling";
        record.qubits = qubits;
        record.searchSpaceSize = searchSpace.getSize();
        record.markedTargets = markedTargets;
        record.groverIteration = optimalIterations;
        record.theoreticalSuccessProbability = theoreticalProb;
        record.simulatedSuccessProbability = simulatedProb;
        record.groverOracleQueries = grover.getOracleQueryCount();
        record.classicalQueryCount = optimalComplexity.classicalWorstCaseQueries;
        record.simulatorWorkUnits = optimalComplexity.classicalSimulatorWorkUnits;
        record.measurementTrials = summary.totalTrials;
        record.successfulMeasurements = summary.successfulTrials;
        record.empiricalSuccessRate = summary.empiricalSuccessRate;
        record.notes =
            "Theoretical query comparison: O(N) classical vs O(sqrt(N/M)) Grover; "
            "classical simulator work is O(r*N)";
        records.push_back(record);
    }

    if (!outputCsvPath.empty()) {
        CSVExporter::writeRecords(outputCsvPath, records);
    }

    return records;
}

std::vector<ExperimentRecord> Experiment::runExperimentC(
    std::size_t qubits,
    const std::vector<std::size_t>& targetCounts,
    std::size_t measurementTrials,
    std::uint32_t seed,
    const std::filesystem::path& outputCsvPath
) {
    if (targetCounts.empty()) {
        throw std::invalid_argument("Experiment C requires a non-empty targetCounts list.");
    }
    if (measurementTrials == 0) {
        throw std::invalid_argument("Experiment C requires measurementTrials > 0.");
    }

    // Validate qubit count upfront before iterating target configurations.
    const std::size_t numStates = QuantumRegister::calculateNumStates(qubits);
    Measurement measurement(seed);
    std::vector<ExperimentRecord> records;
    records.reserve(targetCounts.size());

    for (std::size_t markedTargets : targetCounts) {
        if (markedTargets > numStates) {
            throw std::invalid_argument(
                "Experiment C target count (" + std::to_string(markedTargets) +
                ") exceeds search-space size (" + std::to_string(numStates) + ")."
            );
        }

        QuantumRegister quantumRegister(qubits);
        SearchSpace searchSpace(qubits);
        populateMarkedTargets(searchSpace, markedTargets);

        const ComplexityComparison optimalComplexity =
            ComplexityAnalyzer::analyzeOptimal(searchSpace);
        const std::size_t optimalIterations = optimalComplexity.optimalGroverQueries;

        GroverAlgorithm grover(quantumRegister, searchSpace);
        grover.runIterations(optimalIterations);

        const double theoreticalProb =
            TheoreticalModel::calculateSuccessProbability(searchSpace, optimalIterations);
        const double simulatedProb =
            ProbabilityCalculator::calculateMarkedProbability(quantumRegister, searchSpace);
        const MeasurementSummary summary =
            measurement.runTrials(quantumRegister, searchSpace, measurementTrials);

        ExperimentRecord record;
        record.experimentName = "Experiment_C_Multiple_Targets";
        record.qubits = qubits;
        record.searchSpaceSize = numStates;
        record.markedTargets = markedTargets;
        record.groverIteration = optimalIterations;
        record.theoreticalSuccessProbability = theoreticalProb;
        record.simulatedSuccessProbability = simulatedProb;
        record.groverOracleQueries = grover.getOracleQueryCount();
        record.classicalQueryCount = optimalComplexity.classicalWorstCaseQueries;
        record.simulatorWorkUnits = optimalComplexity.classicalSimulatorWorkUnits;
        record.measurementTrials = summary.totalTrials;
        record.successfulMeasurements = summary.successfulTrials;
        record.empiricalSuccessRate = summary.empiricalSuccessRate;
        record.notes = "Fresh uniform register per target count M on fixed N=" +
                       std::to_string(numStates);
        records.push_back(record);
    }

    if (!outputCsvPath.empty()) {
        CSVExporter::writeRecords(outputCsvPath, records);
    }

    return records;
}

} // namespace gsv
