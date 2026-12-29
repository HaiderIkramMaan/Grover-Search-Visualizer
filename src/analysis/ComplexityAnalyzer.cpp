#include "analysis/ComplexityAnalyzer.h"
#include "analysis/TheoreticalModel.h"

#include <stdexcept>
#include <string>

namespace gsv {

std::size_t ComplexityAnalyzer::calculateClassicalWorstCaseQueries(
    std::size_t numStates
) {
    if (numStates == 0) {
        throw std::invalid_argument("ComplexityAnalyzer requires numStates > 0.");
    }
    return numStates;
}

double ComplexityAnalyzer::calculateClassicalAverageQueries(
    std::size_t numStates,
    std::size_t numTargets
) {
    validateParameters(numStates, numTargets);

    if (numTargets == 0) {
        return static_cast<double>(numStates);
    }

    // Expected checks to hit the first of M randomly placed targets in N items.
    return static_cast<double>(numStates + 1U) /
           static_cast<double>(numTargets + 1U);
}

std::size_t ComplexityAnalyzer::calculateGroverQueryCount(
    std::size_t iterations
) noexcept {
    return iterations;
}

std::size_t ComplexityAnalyzer::calculateOptimalGroverQueries(
    std::size_t numStates,
    std::size_t numTargets
) {
    return TheoreticalModel::calculateOptimalIterations(numStates, numTargets);
}

std::optional<double> ComplexityAnalyzer::calculateQueryReductionRatio(
    std::size_t classicalQueries,
    std::size_t groverQueries
) noexcept {
    if (groverQueries == 0) {
        return std::nullopt;
    }
    return static_cast<double>(classicalQueries) /
           static_cast<double>(groverQueries);
}

std::string ComplexityAnalyzer::getClassicalComplexityLabel() {
    return "O(N)";
}

std::string ComplexityAnalyzer::getGroverQueryComplexityLabel(
    std::size_t numStates,
    std::size_t numTargets
) {
    validateParameters(numStates, numTargets);

    if (numTargets == 0) {
        return "N/A (M = 0: no marked targets)";
    }
    if (numTargets == numStates) {
        return "O(1) (M = N: all states marked)";
    }
    if (numTargets == 1) {
        return "O(sqrt(N))";
    }
    return "O(sqrt(N / M))";
}

std::string ComplexityAnalyzer::getClassicalSimulatorComplexityLabel() {
    return "O(r * N) classical simulation work";
}

ComplexityComparison ComplexityAnalyzer::analyze(
    std::size_t numStates,
    std::size_t numTargets,
    std::size_t groverIterations
) {
    validateParameters(numStates, numTargets);

    ComplexityComparison report;
    report.numStates = numStates;
    report.numTargets = numTargets;
    report.classicalWorstCaseQueries = calculateClassicalWorstCaseQueries(numStates);
    report.classicalAverageQueries =
        calculateClassicalAverageQueries(numStates, numTargets);
    report.groverIterations = groverIterations;
    report.groverOracleQueries = calculateGroverQueryCount(groverIterations);
    report.optimalGroverQueries = calculateOptimalGroverQueries(numStates, numTargets);

    // Each simulated Grover iteration updates all N amplitudes in classical RAM.
    report.classicalSimulatorWorkUnits = groverIterations * numStates;

    report.classicalComplexityLabel = getClassicalComplexityLabel();
    report.groverQueryComplexityLabel =
        getGroverQueryComplexityLabel(numStates, numTargets);
    report.classicalSimulatorComplexityLabel =
        getClassicalSimulatorComplexityLabel();

    if (numTargets == 0) {
        report.queryReductionRatio = std::nullopt;
        report.statusNote =
            "Zero marked targets: Grover amplification cannot increase target probability.";
    } else if (numTargets == numStates) {
        report.queryReductionRatio = std::nullopt;
        report.statusNote =
            "All states marked: initial superposition already yields success probability 1.0.";
    } else if (report.groverOracleQueries == 0) {
        report.queryReductionRatio = std::nullopt;
        report.statusNote =
            "Zero Grover iterations executed: query reduction ratio is undefined.";
    } else {
        report.queryReductionRatio = calculateQueryReductionRatio(
            report.classicalWorstCaseQueries,
            report.groverOracleQueries
        );
        report.statusNote =
            "Query reduction compares theoretical oracle queries only; classical "
            "state-vector simulation still performs O(r * N) work.";
    }

    return report;
}

ComplexityComparison ComplexityAnalyzer::analyzeOptimal(
    const SearchSpace& searchSpace
) {
    const std::size_t optimalQueries = calculateOptimalGroverQueries(
        searchSpace.getSize(),
        searchSpace.getTargetCount()
    );
    return analyze(searchSpace.getSize(), searchSpace.getTargetCount(), optimalQueries);
}

ComplexityComparison ComplexityAnalyzer::analyze(const GroverAlgorithm& grover) {
    const SearchSpace& space = grover.getSearchSpace();
    return analyze(
        space.getSize(),
        space.getTargetCount(),
        grover.getOracleQueryCount()
    );
}

void ComplexityAnalyzer::validateParameters(
    std::size_t numStates,
    std::size_t numTargets
) {
    if (numStates == 0 || numTargets > numStates) {
        throw std::invalid_argument(
            "ComplexityAnalyzer requires N > 0 and 0 <= M <= N (received N=" +
            std::to_string(numStates) + ", M=" + std::to_string(numTargets) + ")."
        );
    }
}

} // namespace gsv
