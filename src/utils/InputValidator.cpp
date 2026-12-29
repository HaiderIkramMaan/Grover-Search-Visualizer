#include "utils/InputValidator.h"

#include "core/QuantumRegister.h"

#include <algorithm>
#include <cctype>
#include <limits>
#include <sstream>
#include <unordered_set>

namespace gsv {

ValidationResult InputValidator::validateQubitCount(
    std::size_t qubits,
    std::size_t maxQubits
) {
    const std::size_t effectiveMax =
        std::min(maxQubits, QuantumRegister::kMaxQubits);

    if (qubits < constants::kMinGuiQubits || qubits > effectiveMax) {
        return {
            false,
            "Qubits must be between " + std::to_string(constants::kMinGuiQubits) +
                " and " + std::to_string(effectiveMax) + "."
        };
    }

    return {true, "Valid qubit count."};
}

ValidationResult InputValidator::validateTargetIndex(
    std::size_t index,
    std::size_t searchSpaceSize
) {
    if (searchSpaceSize == 0) {
        return {false, "Search-space size must be greater than 0."};
    }
    if (index >= searchSpaceSize) {
        return {
            false,
            "Target index " + std::to_string(index) + " must be in range [0, " +
                std::to_string(searchSpaceSize - 1U) + "]."
        };
    }
    return {true, "Valid target index."};
}

ParsedTargetsResult InputValidator::parseTargetIndices(
    const std::string& rawInput,
    std::size_t searchSpaceSize
) {
    ParsedTargetsResult result;
    if (searchSpaceSize == 0) {
        result.message = "Search-space size must be greater than 0.";
        return result;
    }

    // Normalize commas and semicolons to spaces so users can enter "2, 5, 7" or "2 5 7".
    std::string normalized = rawInput;
    for (char& ch : normalized) {
        if (ch == ',' || ch == ';') {
            ch = ' ';
        }
    }

    std::istringstream iss(normalized);
    std::string token;
    std::unordered_set<std::size_t> uniqueTargets;

    while (iss >> token) {
        if (token[0] == '-') {
            result.message = "Target indices cannot be negative: '" + token + "'.";
            return result;
        }
        if (token[0] == '+') {
            token.erase(0, 1);
        }
        if (token.empty()) {
            result.message = "Invalid empty target token.";
            return result;
        }

        for (char ch : token) {
            if (!std::isdigit(static_cast<unsigned char>(ch))) {
                result.message =
                    "Invalid target index '" + token + "': expected non-negative integers.";
                return result;
            }
        }

        unsigned long long parsedValue = 0ULL;
        try {
            parsedValue = std::stoull(token);
        } catch (...) {
            result.message = "Target index '" + token + "' overflows integer range.";
            return result;
        }

        if (parsedValue >= static_cast<unsigned long long>(searchSpaceSize) ||
            parsedValue > static_cast<unsigned long long>(std::numeric_limits<std::size_t>::max())) {
            result.message =
                "Target index " + token + " is out of range [0, " +
                std::to_string(searchSpaceSize - 1U) + "].";
            return result;
        }

        uniqueTargets.insert(static_cast<std::size_t>(parsedValue));
    }

    if (uniqueTargets.empty()) {
        result.message =
            "Enter at least one target index in [0, " +
            std::to_string(searchSpaceSize - 1U) + "].";
        return result;
    }

    result.targets.assign(uniqueTargets.begin(), uniqueTargets.end());
    std::sort(result.targets.begin(), result.targets.end());
    result.valid = true;
    result.message = "Parsed " + std::to_string(result.targets.size()) + " target(s).";
    return result;
}

ValidationResult InputValidator::validateConfiguration(
    std::size_t qubits,
    const std::vector<std::size_t>& targets,
    std::size_t maxQubits
) {
    const ValidationResult qubitCheck = validateQubitCount(qubits, maxQubits);
    if (!qubitCheck.valid) {
        return qubitCheck;
    }

    const std::size_t searchSpaceSize = QuantumRegister::calculateNumStates(qubits);
    for (std::size_t index : targets) {
        const ValidationResult targetCheck =
            validateTargetIndex(index, searchSpaceSize);
        if (!targetCheck.valid) {
            return targetCheck;
        }
    }

    return {true, "Configuration valid."};
}

} // namespace gsv
