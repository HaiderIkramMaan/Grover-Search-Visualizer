#pragma once

#include "core/QuantumRegister.h"

#include <complex>

namespace gsv {

/**
 * @brief Grover diffusion operator performing inversion about the mean amplitude.
 *
 * Implements the unitary transformation U_s = 2|s><s| - I directly in O(N) time
 * and O(1) auxiliary space without constructing an N x N matrix:
 *   a_mean = (1 / N) * sum_{i=0}^{N-1} a_i
 *   a_i'   = 2 * a_mean - a_i
 */
class DiffusionOperator {
public:
    using Complex = std::complex<double>;

    DiffusionOperator() noexcept = default;
    ~DiffusionOperator() = default;

    /**
     * @brief Computes the complex mean amplitude across all N basis states.
     */
    static Complex calculateMeanAmplitude(const QuantumRegister& quantumRegister);

    /**
     * @brief Applies inversion about the precomputed mean in place.
     *
     * Does not artificially renormalize; unitarity naturally preserves total
     * probability within floating-point precision.
     */
    void apply(QuantumRegister& quantumRegister) const;
};

} // namespace gsv
