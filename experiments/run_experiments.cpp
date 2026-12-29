#include "analysis/Experiment.h"

#include <exception>
#include <filesystem>
#include <iomanip>
#include <iostream>
#include <vector>

namespace {

void printSummary(
    const std::string& title,
    const std::vector<gsv::ExperimentRecord>& records,
    const std::filesystem::path& csvPath
) {
    std::cout << "\n=== " << title << " ===\n";
    std::cout << "Exported: " << csvPath.string() << "\n";
    std::cout << std::fixed << std::setprecision(6);
    for (const auto& r : records) {
        std::cout << "  N=" << std::setw(4) << r.searchSpaceSize
                  << " | M=" << std::setw(2) << r.markedTargets
                  << " | r=" << std::setw(2) << r.groverIteration
                  << " | P_theo=" << r.theoreticalSuccessProbability
                  << " | P_sim=" << r.simulatedSuccessProbability
                  << " | P_emp=" << r.empiricalSuccessRate
                  << " (" << r.successfulMeasurements << "/" << r.measurementTrials << ")"
                  << " | Q_grover=" << std::setw(2) << r.groverOracleQueries
                  << " | Q_class=" << std::setw(4) << r.classicalQueryCount
                  << " | SimWork=" << r.simulatorWorkUnits
                  << '\n';
    }
}

} // namespace

int main() {
    try {
        const std::filesystem::path resultsDir = "data/results";
        const std::filesystem::path expAPath =
            resultsDir / "experiment_a_probability_vs_iterations.csv";
        const std::filesystem::path expBPath =
            resultsDir / "experiment_b_query_scaling.csv";
        const std::filesystem::path expCPath =
            resultsDir / "experiment_c_multiple_targets.csv";

        const auto expA = gsv::Experiment::runExperimentA(
            6U, 1U, 12U, 2000U, 42U, expAPath
        );
        const auto expB = gsv::Experiment::runExperimentB(
            {4U, 6U, 8U, 10U}, 1U, 2000U, 42U, expBPath
        );
        const auto expC = gsv::Experiment::runExperimentC(
            8U, {1U, 2U, 4U, 8U}, 2000U, 42U, expCPath
        );

        printSummary("Experiment A: Success Probability vs Iterations (N=64, M=1)", expA, expAPath);
        printSummary("Experiment B: Query Scaling as N Grows (M=1)", expB, expBPath);
        printSummary("Experiment C: Effect of Multiple Marked Targets (N=256)", expC, expCPath);
        return 0;
    } catch (const std::exception& ex) {
        std::cerr << "Experiment runner error: " << ex.what() << '\n';
        return 1;
    }
}
