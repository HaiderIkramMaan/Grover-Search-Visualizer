#include "visualization/ControlPanel.h"

#include "utils/Constants.h"

#include <algorithm>
#include <string>

namespace gsv {

ControlPanel::ControlPanel()
    : panel_("Controls & Configuration"),
      nextButton_("Next Iteration", ButtonStyle::Primary, 13U),
      runButton_("Run", ButtonStyle::Success, 13U),
      pauseButton_("Pause", ButtonStyle::Warning, 13U),
      resetButton_("Reset", ButtonStyle::Secondary, 13U),
      measureButton_("Measure", ButtonStyle::Accent, 13U),
      classicalButton_("Run Classical Search", ButtonStyle::Accent, 13U),
      decQubitButton_("-", ButtonStyle::Secondary, 14U),
      incQubitButton_("+", ButtonStyle::Secondary, 14U),
      targetInputField_(std::to_string(constants::kDefaultTargetIndex), 48U),
      applyConfigButton_("Apply", ButtonStyle::Primary, 13U),
      expAButton_("Exp A: Prob/Iter", ButtonStyle::Secondary, 12U),
      expBButton_("Exp B: Scaling", ButtonStyle::Secondary, 12U),
      expCButton_("Exp C: Multi-M", ButtonStyle::Secondary, 12U),
      exportCsvButton_("Export CSV", ButtonStyle::Success, 12U) {
    pauseButton_.setEnabled(false);
    exportCsvButton_.setEnabled(false);
}

void ControlPanel::setBounds(const sf::FloatRect& bounds) {
    panel_.setBounds(bounds);
    layoutWidgets();
}

sf::FloatRect ControlPanel::getBounds() const noexcept {
    return panel_.getBounds();
}

void ControlPanel::setConfiguredQubits(std::size_t qubits) noexcept {
    configuredQubits_ = qubits;
    decQubitButton_.setEnabled(configuredQubits_ > constants::kMinGuiQubits);
    incQubitButton_.setEnabled(configuredQubits_ < constants::kMaxGuiQubits);
}

std::size_t ControlPanel::getConfiguredQubits() const noexcept {
    return configuredQubits_;
}

void ControlPanel::setTargetInputText(const std::string& text) {
    targetInputField_.setText(text);
}

const std::string& ControlPanel::getTargetInputText() const noexcept {
    return targetInputField_.getText();
}

void ControlPanel::setValidationFeedback(bool valid, const std::string& message) {
    validationValid_ = valid;
    validationMessage_ = message;
    targetInputField_.setInvalid(!valid);
}

void ControlPanel::setRunningState(bool autoRunning) noexcept {
    runButton_.setActive(autoRunning);
    runButton_.setEnabled(!autoRunning);
    pauseButton_.setEnabled(autoRunning);
    pauseButton_.setActive(false);
    nextButton_.setEnabled(!autoRunning);
}

void ControlPanel::setExperimentProgress(
    bool running,
    float progressFraction,
    const std::string& statusText,
    bool canExportCsv
) {
    experimentRunning_ = running;
    experimentProgress_ = std::clamp(progressFraction, 0.0F, 1.0F);
    experimentStatus_ = statusText;

    expAButton_.setEnabled(!running);
    expBButton_.setEnabled(!running);
    expCButton_.setEnabled(!running);
    exportCsvButton_.setEnabled(!running && canExportCsv);
}

void ControlPanel::handleMouseMove(sf::Vector2f mousePos) noexcept {
    nextButton_.handleMouseMove(mousePos);
    runButton_.handleMouseMove(mousePos);
    pauseButton_.handleMouseMove(mousePos);
    resetButton_.handleMouseMove(mousePos);
    measureButton_.handleMouseMove(mousePos);
    classicalButton_.handleMouseMove(mousePos);
    decQubitButton_.handleMouseMove(mousePos);
    incQubitButton_.handleMouseMove(mousePos);
    applyConfigButton_.handleMouseMove(mousePos);
    expAButton_.handleMouseMove(mousePos);
    expBButton_.handleMouseMove(mousePos);
    expCButton_.handleMouseMove(mousePos);
    exportCsvButton_.handleMouseMove(mousePos);
}

void ControlPanel::handleMousePress(sf::Vector2f mousePos) noexcept {
    targetInputField_.handleClick(mousePos);

    nextButton_.handleMousePress(mousePos);
    runButton_.handleMousePress(mousePos);
    pauseButton_.handleMousePress(mousePos);
    resetButton_.handleMousePress(mousePos);
    measureButton_.handleMousePress(mousePos);
    classicalButton_.handleMousePress(mousePos);
    decQubitButton_.handleMousePress(mousePos);
    incQubitButton_.handleMousePress(mousePos);
    applyConfigButton_.handleMousePress(mousePos);
    expAButton_.handleMousePress(mousePos);
    expBButton_.handleMousePress(mousePos);
    expCButton_.handleMousePress(mousePos);
    exportCsvButton_.handleMousePress(mousePos);
}

ControlAction ControlPanel::handleMouseRelease(sf::Vector2f mousePos) noexcept {
    ControlAction action = ControlAction::None;

    if (nextButton_.handleMouseRelease(mousePos)) action = ControlAction::NextIteration;
    if (runButton_.handleMouseRelease(mousePos)) action = ControlAction::Run;
    if (pauseButton_.handleMouseRelease(mousePos)) action = ControlAction::Pause;
    if (resetButton_.handleMouseRelease(mousePos)) action = ControlAction::Reset;
    if (measureButton_.handleMouseRelease(mousePos)) action = ControlAction::Measure;
    if (classicalButton_.handleMouseRelease(mousePos)) action = ControlAction::RunClassicalSearch;
    if (decQubitButton_.handleMouseRelease(mousePos)) action = ControlAction::DecrementQubits;
    if (incQubitButton_.handleMouseRelease(mousePos)) action = ControlAction::IncrementQubits;
    if (applyConfigButton_.handleMouseRelease(mousePos)) action = ControlAction::ApplyConfig;
    if (expAButton_.handleMouseRelease(mousePos)) action = ControlAction::RunExperimentA;
    if (expBButton_.handleMouseRelease(mousePos)) action = ControlAction::RunExperimentB;
    if (expCButton_.handleMouseRelease(mousePos)) action = ControlAction::RunExperimentC;
    if (exportCsvButton_.handleMouseRelease(mousePos)) action = ControlAction::ExportExperimentCSV;

    return action;
}

void ControlPanel::handleTextEntered(std::uint32_t unicode) {
    targetInputField_.handleTextEntered(unicode);
}

ControlAction ControlPanel::handleReturnKey() const noexcept {
    if (targetInputField_.isFocused()) {
        return ControlAction::ApplyConfig;
    }
    return ControlAction::None;
}

bool ControlPanel::isTargetInputFocused() const noexcept {
    return targetInputField_.isFocused();
}

void ControlPanel::layoutWidgets() {
    const sf::FloatRect content = panel_.getContentBounds();
    const float x = content.position.x;
    const float w = content.size.x;
    const float gap = 8.0F;
    const float btnH = 30.0F;

    float y = content.position.y;

    // Row 1: Next Iteration | Run | Pause | Reset
    const float row1BtnW = std::max(40.0F, (w - 3.0F * gap) / 4.0F);
    nextButton_.setBounds({{x, y}, {row1BtnW, btnH}});
    runButton_.setBounds({{x + (row1BtnW + gap), y}, {row1BtnW, btnH}});
    pauseButton_.setBounds({{x + 2.0F * (row1BtnW + gap), y}, {row1BtnW, btnH}});
    resetButton_.setBounds({{x + 3.0F * (row1BtnW + gap), y}, {row1BtnW, btnH}});
    y += btnH + gap;

    // Row 2: Measure | Run Classical Search
    const float row2BtnW = std::max(60.0F, (w - gap) * 0.5F);
    measureButton_.setBounds({{x, y}, {row2BtnW, btnH}});
    classicalButton_.setBounds({{x + row2BtnW + gap, y}, {row2BtnW, btnH}});
    y += btnH + 14.0F;

    // Row 3: Input Configuration (Qubit stepper + Target input + Apply)
    const float stepBtnW = 28.0F;
    qubitLabelPos_ = {x, y + 5.0F};
    const float stepperX = x + 132.0F;
    decQubitButton_.setBounds({{stepperX, y}, {stepBtnW, 28.0F}});
    incQubitButton_.setBounds({{stepperX + stepBtnW + 4.0F, y}, {stepBtnW, 28.0F}});

    const float targetStartX = stepperX + 2.0F * stepBtnW + 16.0F;
    targetLabelPos_ = {targetStartX, y + 5.0F};
    const float inputX = targetStartX + 58.0F;
    const float applyW = 68.0F;
    const float inputW = std::max(70.0F, (x + w) - inputX - applyW - gap);
    targetInputField_.setBounds({{inputX, y}, {inputW, 28.0F}});
    applyConfigButton_.setBounds({{inputX + inputW + gap, y}, {applyW, 28.0F}});
    y += 33.0F;

    validationPos_ = {x, y};
    y += 22.0F;

    // Row 4: Phase 5 Experiments section
    expSectionPos_ = {x, y};
    y += 19.0F;

    const float expBtnW = std::max(50.0F, (w - 3.0F * gap) / 4.0F);
    expAButton_.setBounds({{x, y}, {expBtnW, 28.0F}});
    expBButton_.setBounds({{x + (expBtnW + gap), y}, {expBtnW, 28.0F}});
    expCButton_.setBounds({{x + 2.0F * (expBtnW + gap), y}, {expBtnW, 28.0F}});
    exportCsvButton_.setBounds({{x + 3.0F * (expBtnW + gap), y}, {expBtnW, 28.0F}});
    y += 34.0F;

    progressBarRect_ = {{x, y}, {w, 7.0F}};
    expStatusPos_ = {x, y + 11.0F};
}

void ControlPanel::draw(sf::RenderTarget& target, const sf::Font* font) const {
    panel_.draw(target, font);

    nextButton_.draw(target, font);
    runButton_.draw(target, font);
    pauseButton_.draw(target, font);
    resetButton_.draw(target, font);
    measureButton_.draw(target, font);
    classicalButton_.draw(target, font);

    const std::size_t n = std::size_t{1} << configuredQubits_;
    const std::string qubitText =
        "Qubits: " + std::to_string(configuredQubits_) + " (N=" + std::to_string(n) + ")";
    UIComponents::drawText(target, font, qubitText, qubitLabelPos_, 13U, UITheme::kTextPrimary, true);
    decQubitButton_.draw(target, font);
    incQubitButton_.draw(target, font);

    UIComponents::drawText(target, font, "Targets:", targetLabelPos_, 13U, UITheme::kTextSecondary);
    targetInputField_.draw(target, font);
    applyConfigButton_.draw(target, font);

    UIComponents::drawText(
        target,
        font,
        validationMessage_,
        validationPos_,
        12U,
        validationValid_ ? UITheme::kTargetGreenBright : UITheme::kDangerRed
    );

    UIComponents::drawText(
        target,
        font,
        "Experiments & CSV Export",
        expSectionPos_,
        12U,
        UITheme::kCopperSoft,
        false
    );
    expAButton_.draw(target, font);
    expBButton_.draw(target, font);
    expCButton_.draw(target, font);
    exportCsvButton_.draw(target, font);

    // Progress bar background + fill (reuses persistent SFML shapes)
    progressTrackShape_.setSize(progressBarRect_.size);
    progressTrackShape_.setPosition(progressBarRect_.position);
    progressTrackShape_.setFillColor(UITheme::kInputBg);
    progressTrackShape_.setOutlineThickness(1.0F);
    progressTrackShape_.setOutlineColor(UITheme::kPanelBorder);
    target.draw(progressTrackShape_);

    if (experimentProgress_ > 0.0F) {
        progressFillShape_.setSize({
            progressBarRect_.size.x * experimentProgress_,
            progressBarRect_.size.y
        });
        progressFillShape_.setPosition(progressBarRect_.position);
        progressFillShape_.setFillColor(
            experimentRunning_ ? UITheme::kAccentCyan : UITheme::kTargetGreen
        );
        target.draw(progressFillShape_);
    }

    UIComponents::drawText(
        target,
        font,
        experimentStatus_,
        expStatusPos_,
        12U,
        experimentRunning_ ? UITheme::kAccentCyan : UITheme::kTextSecondary
    );
}

} // namespace gsv
