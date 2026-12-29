#include "algorithms/DiffusionOperator.h"

#include <cstddef>
#include <numeric>
#include <stdexcept>

namespace gsv {

DiffusionOperator::Complex DiffusionOperator::calculateMeanAmplitude(
    const QuantumRegister& quantumRegister
) {
    const auto& amplitudes = quantumRegister.getAmplitudes();
    if (amplitudes.empty()) {
        throw std::invalid_argument("Cannot compute mean amplitude of an empty QuantumRegister.");
    }

    const Complex sum = std::accumulate(
        amplitudes.begin(),
        amplitudes.end(),
        Complex{0.0, 0.0}
    );

    return sum / static_cast<double>(amplitudes.size());
}

void DiffusionOperator::apply(QuantumRegister& quantumRegister) const {
    // Compute the mean strictly before updating any amplitude so every basis
    // state reflects across the same original mean.
    const Complex mean = calculateMeanAmplitude(quantumRegister);
    const Complex twoMean = 2.0 * mean;
    const std::size_t numStates = quantumRegister.getNumStates();

    for (std::size_t i = 0; i < numStates; ++i) {
        quantumRegister.setAmplitude(i, twoMean - quantumRegister.getAmplitude(i));
    }
}

} // namespace gsv
