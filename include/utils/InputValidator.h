#pragma once

#include "utils/Constants.h"

#include <cstddef>
#include <string>
#include <vector>

namespace gsv {

/**
 * @brief Validation result carrying a boolean status and human-readable message.
 */
struct ValidationResult {
    bool valid{false};
    std::string message;
};

/**
 * @brief Result of parsing a comma- or whitespace-separated list of target indices.
 */
struct ParsedTargetsResult {
    bool valid{false};
    std::vector<std::size_t> targets;
    std::string message;
};

/**
 * @brief Validates user configuration inputs for the desktop GUI and simulator.
 *
 * Enforces safe qubit bounds (default 1..12 for responsive interactive GUI
 * visualization), index bounds [0, 2^n), and overflow-safe text parsing.
 */
class InputValidator {
public:
    InputValidator() noexcept = default;
    ~InputValidator() = default;

    /**
     * @brief Validates that qubits lies within [kMinGuiQubits, maxQubits].
     */
    static ValidationResult validateQubitCount(
        std::size_t qubits,
        std::size_t maxQubits = constants::kMaxGuiQubits
    );

    /**
     * @brief Validates that a candidate index is strictly less than searchSpaceSize.
     */
    static ValidationResult validateTargetIndex(
        std::size_t index,
        std::size_t searchSpaceSize
    );

    /**
     * @brief Parses comma- or space-separated non-negative target indices from text.
     *
     * Rejects non-numeric tokens, negative numbers, integer overflow, and
     * indices >= searchSpaceSize. Deduplicates and sorts valid target indices.
     */
    static ParsedTargetsResult parseTargetIndices(
        const std::string& rawInput,
        std::size_t searchSpaceSize
    );

    /**
     * @brief Validates a complete (qubits, target list) configuration atomically.
     */
    static ValidationResult validateConfiguration(
        std::size_t qubits,
        const std::vector<std::size_t>& targets,
        std::size_t maxQubits = constants::kMaxGuiQubits
    );
};

} // namespace gsv
