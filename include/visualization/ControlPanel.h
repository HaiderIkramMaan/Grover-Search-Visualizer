#pragma once

#include "visualization/UIComponents.h"

#include <SFML/Graphics/Font.hpp>
#include <SFML/Graphics/Rect.hpp>
#include <SFML/Graphics/RenderTarget.hpp>
#include <SFML/System/Vector2.hpp>

#include <cstddef>
#include <cstdint>
#include <string>

namespace gsv {

/**
 * @brief Strongly typed interactive user actions emitted by ControlPanel.
 */
enum class ControlAction {
    None,
    NextIteration,
    Run,
    Pause,
    Reset,
    Measure,
    RunClassicalSearch,
    DecrementQubits,
    IncrementQubits,
    ApplyConfig,
    RunExperimentA,
    RunExperimentB,
    RunExperimentC,
    ExportExperimentCSV
};

/**
 * @brief Interactive control panel for simulation stepping, configuration, and experiments.
 */
class ControlPanel {
public:
    ControlPanel();
    ~ControlPanel() = default;

    void setBounds(const sf::FloatRect& bounds);
    sf::FloatRect getBounds() const noexcept;

    void setConfiguredQubits(std::size_t qubits) noexcept;
    std::size_t getConfiguredQubits() const noexcept;

    void setTargetInputText(const std::string& text);
    const std::string& getTargetInputText() const noexcept;

    void setValidationFeedback(bool valid, const std::string& message);
    void setRunningState(bool autoRunning) noexcept;
    void setExperimentProgress(
        bool running,
        float progressFraction,
        const std::string& statusText,
        bool canExportCsv
    );

    void handleMouseMove(sf::Vector2f mousePos) noexcept;
    void handleMousePress(sf::Vector2f mousePos) noexcept;
    ControlAction handleMouseRelease(sf::Vector2f mousePos) noexcept;
    void handleTextEntered(std::uint32_t unicode);
    ControlAction handleReturnKey() const noexcept;
    bool isTargetInputFocused() const noexcept;

    void draw(sf::RenderTarget& target, const sf::Font* font) const;

private:
    void layoutWidgets();

    UIPanel panel_;

    // Simulation execution buttons (6 required controls)
    UIButton nextButton_;
    UIButton runButton_;
    UIButton pauseButton_;
    UIButton resetButton_;
    UIButton measureButton_;
    UIButton classicalButton_;

    // Input configuration controls
    UIButton decQubitButton_;
    UIButton incQubitButton_;
    UITextField targetInputField_;
    UIButton applyConfigButton_;

    // Experiment controls
    UIButton expAButton_;
    UIButton expBButton_;
    UIButton expCButton_;
    UIButton exportCsvButton_;

    std::size_t configuredQubits_{4U};
    bool validationValid_{true};
    std::string validationMessage_{"Ready. Enter target indices (e.g. 5 or 2, 5, 7)."};

    bool experimentRunning_{false};
    float experimentProgress_{0.0F};
    std::string experimentStatus_{"Experiments idle. Run A, B, or C to collect data."};

    // Cached layout coordinates for labels and progress bar
    sf::Vector2f qubitLabelPos_{0.0F, 0.0F};
    sf::Vector2f targetLabelPos_{0.0F, 0.0F};
    sf::Vector2f validationPos_{0.0F, 0.0F};
    sf::Vector2f expSectionPos_{0.0F, 0.0F};
    sf::FloatRect progressBarRect_{{0.0F, 0.0F}, {0.0F, 0.0F}};
    sf::Vector2f expStatusPos_{0.0F, 0.0F};
    mutable sf::RectangleShape progressTrackShape_;
    mutable sf::RectangleShape progressFillShape_;
};

} // namespace gsv
