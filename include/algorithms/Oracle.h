#pragma once

#include "core/QuantumRegister.h"
#include "core/SearchSpace.h"

#include <cstddef>

namespace gsv {

/**
 * @brief Phase oracle operator that negates amplitudes of marked target states.
 *
 * Applies the unitary phase flip:
 *   a_i <- -a_i   for i in SearchSpace::getTargetSet()
 *   a_i <-  a_i   otherwise
 *
 * Because |-a_i|^2 == |a_i|^2, the oracle leaves individual measurement
 * probabilities unchanged until combined with the diffusion operator.
 */
class Oracle {
public:
    Oracle() noexcept = default;
    ~Oracle() = default;

    /**
     * @brief Applies the phase flip to all marked targets in quantumRegister.
     *
     * Validates that quantumRegister and searchSpace have matching dimensions
     * and increments the oracle query counter by 1 per call.
     *
     * @throws std::invalid_argument if register and search-space sizes differ.
     */
    void apply(QuantumRegister& quantumRegister, const SearchSpace& searchSpace);

    std::size_t getQueryCount() const noexcept;
    void resetQueryCount() noexcept;

private:
    static void validateCompatibility(
        const QuantumRegister& quantumRegister,
        const SearchSpace& searchSpace
    );

    std::size_t queryCount_{0};
};

} // namespace gsv
