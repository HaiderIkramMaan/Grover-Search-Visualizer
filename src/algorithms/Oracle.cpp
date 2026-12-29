#include "algorithms/Oracle.h"

#include <stdexcept>
#include <string>

namespace gsv {

void Oracle::apply(QuantumRegister& quantumRegister, const SearchSpace& searchSpace) {
    validateCompatibility(quantumRegister, searchSpace);

    // Flip only the phase of marked target indices in O(M) time, O(1) extra space.
    for (std::size_t targetIndex : searchSpace.getTargetSet()) {
        quantumRegister.setAmplitude(targetIndex, -quantumRegister.getAmplitude(targetIndex));
    }

    ++queryCount_;
}

std::size_t Oracle::getQueryCount() const noexcept {
    return queryCount_;
}

void Oracle::resetQueryCount() noexcept {
    queryCount_ = 0;
}

void Oracle::validateCompatibility(
    const QuantumRegister& quantumRegister,
    const SearchSpace& searchSpace
) {
    if (quantumRegister.getNumQubits() != searchSpace.getNumQubits() ||
        quantumRegister.getNumStates() != searchSpace.getSize()) {
        throw std::invalid_argument(
            "Oracle requires compatible QuantumRegister (qubits=" +
            std::to_string(quantumRegister.getNumQubits()) + ", N=" +
            std::to_string(quantumRegister.getNumStates()) +
            ") and SearchSpace (qubits=" +
            std::to_string(searchSpace.getNumQubits()) + ", N=" +
            std::to_string(searchSpace.getSize()) + ")."
        );
    }
}

} 
