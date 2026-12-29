#pragma once

#include "algorithms/GroverAlgorithm.h"
#include "algorithms/LinearSearch.h"
#include "analysis/Measurement.h"
#include "core/QuantumRegister.h"
#include "core/SearchSpace.h"
#include "utils/CSVExporter.h"
#include "visualization/ControlPanel.h"
#include "visualization/MainWindow.h"
#include "visualization/ProbabilityChart.h"
#include "visualization/StatisticsPanel.h"

#include <SFML/Graphics/Font.hpp>

#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <memory>
#include <optional>
#include <string>
#include <vector>

namespace gsv {

/**
 * @brief Top-level desktop application controller coordinating SFML 3 GUI and engine.
 *
 * Supports headless construction (createWindow = false) so controller logic,
 * input validation, button actions, incremental experiments, and view-model
 * consistency can be verified deterministically in GoogleTest without opening
 * an OS window.
 */
class Application {
public:
    explicit Application(bool createWindow = true, std::uint32_t measurementSeed = 42U);
    ~Application() = default;

    Application(const Application&) = delete;
    Application& operator=(const Application&) = delete;

    /**
     * @brief Runs the main 60 FPS SFML event/update/render loop until window close.
     */
    int run();

    /**
     * @brief Dispatches a user button action (simulation, configuration, or experiment).
     */
    void handleAction(ControlAction action);

    /**
     * @brief Validates and atomically applies a new (qubits, target indices) configuration.
     *
     * Leaves the existing valid simulation untouched if validation fails.
     */
    bool applyConfiguration(std::size_t qubits, const std::string& rawTargetInput);

    /**
     * @brief Advances auto-run timers and one incremental experiment step without freezing.
     */
    void update(float deltaSeconds);

    /**
     * @brief Exports the most recently generated experiment records to CSV.
     */
    bool exportLastExperimentCSV(const std::filesystem::path& overridePath = {});

    // Headless inspection accessors for unit tests
    bool isAutoRunning() const noexcept;
    bool isExperimentRunning() const noexcept;
    const QuantumRegister& getRegister() const noexcept;
    const SearchSpace& getSearchSpace() const noexcept;
    const GroverAlgorithm& getGrover() const noexcept;
    const ProbabilityChart& getProbabilityChart() const noexcept;
    const StatisticsPanel& getStatisticsPanel() const noexcept;
    const ControlPanel& getControlPanel() const noexcept;
    const std::string& getLastValidationMessage() const noexcept;
    const std::string& getExperimentStatus() const noexcept;
    const std::vector<ExperimentRecord>& getLastExperimentRecords() const noexcept;

private:
    enum class ActiveExperimentType {
        None,
        ExperimentA,
        ExperimentB,
        ExperimentC
    };

    void initializeEngine(std::size_t qubits, const std::vector<std::size_t>& targets);
    void refreshViews();
    void applyLayout(sf::Vector2u windowSize);

    void startExperiment(ActiveExperimentType type);
    void stepActiveExperiment();

    void handleEvents();
    void render();

    std::unique_ptr<MainWindow> mainWindow_;
    sf::Font font_;
    bool fontLoaded_{false};
    std::string loadedFontPath_;
    LayoutRegions layout_;

    // Core simulation engine (single source of truth in QuantumRegister)
    std::unique_ptr<QuantumRegister> quantumRegister_;
    std::unique_ptr<SearchSpace> searchSpace_;
    std::unique_ptr<GroverAlgorithm> grover_;
    LinearSearch linearSearch_;
    Measurement measurement_;

    // Visual components
    ProbabilityChart probabilityChart_;
    ControlPanel controlPanel_;
    StatisticsPanel statisticsPanel_;

    // Interactive state
    std::size_t pendingQubits_{constants::kDefaultQubits};
    bool autoRunning_{false};
    float autoStepAccumulator_{0.0F};
    std::optional<MeasurementOutcome> lastMeasurement_{std::nullopt};
    std::optional<LinearSearchResult> lastClassicalSearch_{std::nullopt};
    std::string lastValidationMessage_;

    // Incremental main-thread experiment execution state (never freezes SFML loop)
    ActiveExperimentType activeExperiment_{ActiveExperimentType::None};
    std::size_t expStepIndex_{0};
    std::size_t expTotalSteps_{0};
    std::unique_ptr<QuantumRegister> expARegister_;
    std::unique_ptr<SearchSpace> expASpace_;
    std::unique_ptr<GroverAlgorithm> expAGrover_;
    std::unique_ptr<Measurement> expAMeasurement_;
    std::vector<std::size_t> expBQubits_{4U, 6U, 8U, 10U};
    std::vector<std::size_t> expCTargets_{1U, 2U, 4U, 8U};
    std::vector<ExperimentRecord> workingExperimentRecords_;
    std::vector<ExperimentRecord> lastExperimentRecords_;
    std::filesystem::path lastExperimentDefaultPath_;
    std::string experimentStatus_{"Experiments idle. Run A, B, or C to collect data."};
};

} // namespace gsv
