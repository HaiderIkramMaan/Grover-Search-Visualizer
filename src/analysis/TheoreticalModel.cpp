#include "analysis/TheoreticalModel.h"

#include <cmath>
#include <stdexcept>
#include <string>

namespace gsv {

namespace {
constexpr double kPi = 3.14159265358979323846;
} // namespace

double TheoreticalModel::calculateTheta(
    std::size_t numStates,
    std::size_t numTargets
) {
    validateParameters(numStates, numTargets);

    if (numTargets == 0) {
        return 0.0;
    }
    if (numTargets == numStates) {
        return kPi * 0.5;
    }

    const double fraction =
        static_cast<double>(numTargets) / static_cast<double>(numStates);
    return std::asin(std::sqrt(fraction));
}

double TheoreticalModel::calculateInitialSuccessProbability(
    std::size_t numStates,
    std::size_t numTargets
) {
    validateParameters(numStates, numTargets);
    return static_cast<double>(numTargets) / static_cast<double>(numStates);
}

double TheoreticalModel::calculateSuccessProbability(
    std::size_t numStates,
    std::size_t numTargets,
    std::size_t iterations
) {
    validateParameters(numStates, numTargets);

    if (numTargets == 0) {
        return 0.0;
    }
    if (numTargets == numStates) {
        return 1.0;
    }

    const double theta = calculateTheta(numStates, numTargets);
    const double angle = (2.0 * static_cast<double>(iterations) + 1.0) * theta;
    const double sinValue = std::sin(angle);
    return sinValue * sinValue;
}

double TheoreticalModel::calculateSuccessProbability(
    const SearchSpace& searchSpace,
    std::size_t iterations
) {
    return calculateSuccessProbability(
        searchSpace.getSize(),
        searchSpace.getTargetCount(),
        iterations
    );
}

std::size_t TheoreticalModel::calculateOptimalIterations(
    std::size_t numStates,
    std::size_t numTargets
) {
    validateParameters(numStates, numTargets);

    // Zero targets cannot be amplified; all targets already have P(0) = 1.0.
    if (numTargets == 0 || numTargets == numStates) {
        return 0;
    }

    const double ratio =
        static_cast<double>(numStates) / static_cast<double>(numTargets);
    const double rawEstimate = (kPi * 0.25) * std::sqrt(ratio) - 0.5;

    if (rawEstimate <= 0.0) {
        return 0;
    }

    return static_cast<std::size_t>(std::llround(rawEstimate));
}

std::size_t TheoreticalModel::calculateOptimalIterations(
    const SearchSpace& searchSpace
) {
    return calculateOptimalIterations(
        searchSpace.getSize(),
        searchSpace.getTargetCount()
    );
}

void TheoreticalModel::validateParameters(
    std::size_t numStates,
    std::size_t numTargets
) {
    if (numStates == 0 || numTargets > numStates) {
        throw std::invalid_argument(
            "TheoreticalModel requires N > 0 and 0 <= M <= N (received N=" +
            std::to_string(numStates) + ", M=" + std::to_string(numTargets) + ")."
        );
    }
}

} // namespace gsv
