#pragma once

#include <cstddef>
#include <cstdint>

namespace gsv {
namespace constants {

inline constexpr const char* kApplicationTitle = "Grover Search Visualizer";
inline constexpr const char* kApplicationSubtitle =
    "Classical Simulation of Grover's Quantum Search Algorithm vs. Linear Search";

inline constexpr std::uint32_t kDefaultWindowWidth = 1360U;
inline constexpr std::uint32_t kDefaultWindowHeight = 860U;
inline constexpr std::uint32_t kMinWindowWidth = 960U;
inline constexpr std::uint32_t kMinWindowHeight = 680U;
inline constexpr std::uint32_t kTargetFrameRate = 60U;

inline constexpr std::size_t kMinGuiQubits = 1U;
inline constexpr std::size_t kMaxGuiQubits = 12U;
inline constexpr std::size_t kDefaultQubits = 4U;
inline constexpr std::size_t kDefaultTargetIndex = 5U;

inline constexpr float kAutoStepIntervalSeconds = 0.65F;

} // namespace constants
} // namespace gsv
