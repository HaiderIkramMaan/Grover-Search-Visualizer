#include "visualization/Application.h"

#include "analysis/ComplexityAnalyzer.h"
#include "analysis/Experiment.h"
#include "analysis/ProbabilityCalculator.h"
#include "analysis/TheoreticalModel.h"
#include "utils/Constants.h"
#include "utils/InputValidator.h"
#include "visualization/UIComponents.h"

#include <SFML/System/Clock.hpp>
#include <SFML/Window/Event.hpp>
#include <SFML/Window/Keyboard.hpp>
#include <SFML/Window/Mouse.hpp>

#include <algorithm>
#include <exception>
#include <string>

namespace gsv {

Application::Application(bool createWindow, std::uint32_t measurementSeed)
    : measurement_(measurementSeed) {
    if (createWindow) {
        mainWindow_ = std::make_unique<MainWindow>(
            constants::kDefaultWindowWidth,
            constants::kDefaultWindowHeight,
            constants::kApplicationTitle
        );
        fontLoaded_ = UIComponents::loadBestAvailableFont(font_, loadedFontPath_);
    }

    // Initialize default 4-qubit (N = 16) single-target simulation
    pendingQubits_ = constants::kDefaultQubits;
    controlPanel_.setConfiguredQubits(pendingQubits_);
    controlPanel_.setTargetInputText(std::to_string(constants::kDefaultTargetIndex));
    initializeEngine(pendingQubits_, {constants::kDefaultTargetIndex});

    lastValidationMessage_ = "Initialized 4 qubits (N=16) with target {5}.";
    controlPanel_.setValidationFeedback(true, lastValidationMessage_);

    const sf::Vector2u initialSize =
        mainWindow_ ? mainWindow_->size()
                    : sf::Vector2u{constants::kDefaultWindowWidth, constants::kDefaultWindowHeight};
    applyLayout(initialSize);
    refreshViews();
}

int Application::run() {
    if (!mainWindow_) {
        return 0;
    }

    sf::Clock frameClock;
    while (mainWindow_->isOpen()) {
        const float dt = std::min(frameClock.restart().asSeconds(), 0.1F);
        handleEvents();
        update(dt);
        render();
    }
    return 0;
}

void Application::handleAction(ControlAction action) {
    switch (action) {
        case ControlAction::None:
            break;

        case ControlAction::NextIteration:
            autoRunning_ = false;
            controlPanel_.setRunningState(false);
            grover_->step();
            refreshViews();
            break;

        case ControlAction::Run:
            autoRunning_ = true;
            autoStepAccumulator_ = 0.0F;
            controlPanel_.setRunningState(true);
            break;

        case ControlAction::Pause:
            autoRunning_ = false;
            controlPanel_.setRunningState(false);
            break;

        case ControlAction::Reset:
            autoRunning_ = false;
            autoStepAccumulator_ = 0.0F;
            controlPanel_.setRunningState(false);
            grover_->reset();
            linearSearch_.resetQueryCount();
            measurement_.invalidateCache();
            lastMeasurement_.reset();
            lastClassicalSearch_.reset();
            refreshViews();
            break;

        case ControlAction::Measure:
            lastMeasurement_ =
                measurement_.measureWithSearchSpace(*quantumRegister_, *searchSpace_);
            refreshViews();
            break;

        case ControlAction::RunClassicalSearch:
            linearSearch_.resetQueryCount();
            lastClassicalSearch_ = linearSearch_.search(*searchSpace_);
            refreshViews();
            break;

        case ControlAction::DecrementQubits:
            if (pendingQubits_ > constants::kMinGuiQubits) {
                --pendingQubits_;
                controlPanel_.setConfiguredQubits(pendingQubits_);
                lastValidationMessage_ =
                    "Qubits set to " + std::to_string(pendingQubits_) +
                    " (N=" + std::to_string(std::size_t{1} << pendingQubits_) +
                    "). Click Apply to reinitialize.";
                controlPanel_.setValidationFeedback(true, lastValidationMessage_);
            }
            break;

        case ControlAction::IncrementQubits:
            if (pendingQubits_ < constants::kMaxGuiQubits) {
                ++pendingQubits_;
                controlPanel_.setConfiguredQubits(pendingQubits_);
                lastValidationMessage_ =
                    "Qubits set to " + std::to_string(pendingQubits_) +
                    " (N=" + std::to_string(std::size_t{1} << pendingQubits_) +
                    "). Click Apply to reinitialize.";
                controlPanel_.setValidationFeedback(true, lastValidationMessage_);
            }
            break;

        case ControlAction::ApplyConfig:
            applyConfiguration(pendingQubits_, controlPanel_.getTargetInputText());
            break;

        case ControlAction::RunExperimentA:
            startExperiment(ActiveExperimentType::ExperimentA);
            break;

        case ControlAction::RunExperimentB:
            startExperiment(ActiveExperimentType::ExperimentB);
            break;

        case ControlAction::RunExperimentC:
            startExperiment(ActiveExperimentType::ExperimentC);
            break;

        case ControlAction::ExportExperimentCSV:
            exportLastExperimentCSV();
            break;
    }
}

bool Application::applyConfiguration(
    std::size_t qubits,
    const std::string& rawTargetInput
) {
    const ValidationResult qubitCheck = InputValidator::validateQubitCount(qubits);
    if (!qubitCheck.valid) {
        lastValidationMessage_ = qubitCheck.message;
        controlPanel_.setValidationFeedback(false, lastValidationMessage_);
        return false;
    }

    const std::size_t searchSpaceSize = QuantumRegister::calculateNumStates(qubits);
    const ParsedTargetsResult parsedTargets =
        InputValidator::parseTargetIndices(rawTargetInput, searchSpaceSize);
    if (!parsedTargets.valid) {
        lastValidationMessage_ = parsedTargets.message;
        controlPanel_.setValidationFeedback(false, lastValidationMessage_);
        return false;
    }

    const ValidationResult fullCheck =
        InputValidator::validateConfiguration(qubits, parsedTargets.targets);
    if (!fullCheck.valid) {
        lastValidationMessage_ = fullCheck.message;
        controlPanel_.setValidationFeedback(false, lastValidationMessage_);
        return false;
    }

    // Atomically stop active auto-run and reinitialize all engine components cleanly
    autoRunning_ = false;
    autoStepAccumulator_ = 0.0F;
    controlPanel_.setRunningState(false);

    pendingQubits_ = qubits;
    controlPanel_.setConfiguredQubits(qubits);
    controlPanel_.setTargetInputText(rawTargetInput);

    initializeEngine(qubits, parsedTargets.targets);
    lastMeasurement_.reset();
    lastClassicalSearch_.reset();

    lastValidationMessage_ =
        "Applied: " + std::to_string(qubits) + " qubits (N=" +
        std::to_string(searchSpaceSize) + "), " +
        std::to_string(parsedTargets.targets.size()) + " target(s).";
    controlPanel_.setValidationFeedback(true, lastValidationMessage_);
    refreshViews();
    return true;
}

void Application::update(float deltaSeconds) {
    if (autoRunning_ && deltaSeconds > 0.0F) {
        autoStepAccumulator_ += deltaSeconds;
        if (autoStepAccumulator_ >= constants::kAutoStepIntervalSeconds) {
            autoStepAccumulator_ -= constants::kAutoStepIntervalSeconds;
            grover_->step();
            refreshViews();
        }
    }

    if (activeExperiment_ != ActiveExperimentType::None) {
        stepActiveExperiment();
    }
}

bool Application::exportLastExperimentCSV(const std::filesystem::path& overridePath) {
    if (lastExperimentRecords_.empty()) {
        experimentStatus_ = "No experiment data available to export.";
        controlPanel_.setExperimentProgress(false, 0.0F, experimentStatus_, false);
        return false;
    }

    const std::filesystem::path targetPath =
        overridePath.empty() ? lastExperimentDefaultPath_ : overridePath;

    try {
        CSVExporter::writeRecords(targetPath, lastExperimentRecords_);
        experimentStatus_ =
            "Exported " + std::to_string(lastExperimentRecords_.size()) +
            " rows -> " + targetPath.generic_string();
        controlPanel_.setExperimentProgress(false, 1.0F, experimentStatus_, true);
        return true;
    } catch (const std::exception& ex) {
        experimentStatus_ = std::string("CSV export failed: ") + ex.what();
        controlPanel_.setExperimentProgress(false, 0.0F, experimentStatus_, true);
        return false;
    }
}

bool Application::isAutoRunning() const noexcept {
    return autoRunning_;
}

bool Application::isExperimentRunning() const noexcept {
    return activeExperiment_ != ActiveExperimentType::None;
}

const QuantumRegister& Application::getRegister() const noexcept {
    return *quantumRegister_;
}

const SearchSpace& Application::getSearchSpace() const noexcept {
    return *searchSpace_;
}

const GroverAlgorithm& Application::getGrover() const noexcept {
    return *grover_;
}

const ProbabilityChart& Application::getProbabilityChart() const noexcept {
    return probabilityChart_;
}

const StatisticsPanel& Application::getStatisticsPanel() const noexcept {
    return statisticsPanel_;
}

const ControlPanel& Application::getControlPanel() const noexcept {
    return controlPanel_;
}

const std::string& Application::getLastValidationMessage() const noexcept {
    return lastValidationMessage_;
}

const std::string& Application::getExperimentStatus() const noexcept {
    return experimentStatus_;
}

const std::vector<ExperimentRecord>& Application::getLastExperimentRecords() const noexcept {
    return lastExperimentRecords_;
}

void Application::initializeEngine(
    std::size_t qubits,
    const std::vector<std::size_t>& targets
) {
    auto newSpace = std::make_unique<SearchSpace>(qubits);
    for (std::size_t target : targets) {
        newSpace->addTarget(target);
    }

    auto newRegister = std::make_unique<QuantumRegister>(qubits);
    auto newGrover = std::make_unique<GroverAlgorithm>(*newRegister, *newSpace);

    // Swap in cleanly so previous GroverAlgorithm (which holds references) is destroyed first
    grover_.reset();
    quantumRegister_ = std::move(newRegister);
    searchSpace_ = std::move(newSpace);
    grover_ = std::move(newGrover);

    linearSearch_.resetQueryCount();
    measurement_.invalidateCache();
}

void Application::refreshViews() {
    std::optional<std::size_t> measuredIdx = std::nullopt;
    if (lastMeasurement_.has_value()) {
        measuredIdx = lastMeasurement_->measuredIndex;
    }

    probabilityChart_.syncFromEngine(*quantumRegister_, *searchSpace_, measuredIdx);
    statisticsPanel_.syncFromEngine(
        *quantumRegister_,
        *searchSpace_,
        *grover_,
        lastMeasurement_,
        lastClassicalSearch_
    );
}

void Application::applyLayout(sf::Vector2u windowSize) {
    layout_ = MainWindow::computeLayout(windowSize);
    probabilityChart_.setBounds(layout_.chartRect);
    controlPanel_.setBounds(layout_.controlRect);
    statisticsPanel_.setBounds(layout_.statsRect);
}

void Application::startExperiment(ActiveExperimentType type) {
    workingExperimentRecords_.clear();
    expStepIndex_ = 0;
    activeExperiment_ = type;

    if (type == ActiveExperimentType::ExperimentA) {
        expTotalSteps_ = 13U; // r = 0..12 on N = 64, M = 1
        expAGrover_.reset();
        expARegister_ = std::make_unique<QuantumRegister>(6U);
        expASpace_ = std::make_unique<SearchSpace>(6U);
        expASpace_->addTarget(0U);
        expAGrover_ = std::make_unique<GroverAlgorithm>(*expARegister_, *expASpace_);
        expAMeasurement_ = std::make_unique<Measurement>(Experiment::kDefaultSeed);
        lastExperimentDefaultPath_ =
            std::filesystem::path("data/results/experiment_a_probability_vs_iterations.csv");
        experimentStatus_ = "Running Experiment A (0 / 13 iterations)...";
    } else if (type == ActiveExperimentType::ExperimentB) {
        expTotalSteps_ = expBQubits_.size();
        lastExperimentDefaultPath_ =
            std::filesystem::path("data/results/experiment_b_query_scaling.csv");
        experimentStatus_ = "Running Experiment B (0 / 4 search-space sizes)...";
    } else if (type == ActiveExperimentType::ExperimentC) {
        expTotalSteps_ = expCTargets_.size();
        lastExperimentDefaultPath_ =
            std::filesystem::path("data/results/experiment_c_multiple_targets.csv");
        experimentStatus_ = "Running Experiment C (0 / 4 target configurations)...";
    }

    controlPanel_.setExperimentProgress(true, 0.0F, experimentStatus_, false);
}

void Application::stepActiveExperiment() {
    if (activeExperiment_ == ActiveExperimentType::None) {
        return;
    }

    try {
        if (activeExperiment_ == ActiveExperimentType::ExperimentA) {
            const std::size_t r = expStepIndex_;
            const std::size_t n = expASpace_->getSize();
            const double pTheo = TheoreticalModel::calculateSuccessProbability(*expASpace_, r);
            const double pSim =
                ProbabilityCalculator::calculateMarkedProbability(*expARegister_, *expASpace_);
            const MeasurementSummary summary =
                expAMeasurement_->runTrials(*expARegister_, *expASpace_, Experiment::kDefaultMeasurementTrials);

            ExperimentRecord rec;
            rec.experimentName = "Experiment_A_Probability_vs_Iterations";
            rec.qubits = 6U;
            rec.searchSpaceSize = n;
            rec.markedTargets = 1U;
            rec.groverIteration = r;
            rec.theoreticalSuccessProbability = pTheo;
            rec.simulatedSuccessProbability = pSim;
            rec.groverOracleQueries = expAGrover_->getOracleQueryCount();
            rec.classicalQueryCount = ComplexityAnalyzer::calculateClassicalWorstCaseQueries(n);
            rec.simulatorWorkUnits = r * n;
            rec.measurementTrials = summary.totalTrials;
            rec.successfulMeasurements = summary.successfulTrials;
            rec.empiricalSuccessRate = summary.empiricalSuccessRate;
            rec.notes = "Incremental GUI run: theoretical & simulated vs empirical sampling";
            workingExperimentRecords_.push_back(rec);

            if (r + 1U < expTotalSteps_) {
                expAGrover_->step();
            }
        } else if (activeExperiment_ == ActiveExperimentType::ExperimentB) {
            const std::size_t qubits = expBQubits_[expStepIndex_];
            const auto stepRecords = Experiment::runExperimentB(
                {qubits},
                1U,
                Experiment::kDefaultMeasurementTrials,
                Experiment::kDefaultSeed + static_cast<std::uint32_t>(expStepIndex_)
            );
            workingExperimentRecords_.insert(
                workingExperimentRecords_.end(),
                stepRecords.begin(),
                stepRecords.end()
            );
        } else if (activeExperiment_ == ActiveExperimentType::ExperimentC) {
            const std::size_t m = expCTargets_[expStepIndex_];
            const auto stepRecords = Experiment::runExperimentC(
                8U,
                {m},
                Experiment::kDefaultMeasurementTrials,
                Experiment::kDefaultSeed + static_cast<std::uint32_t>(expStepIndex_)
            );
            workingExperimentRecords_.insert(
                workingExperimentRecords_.end(),
                stepRecords.begin(),
                stepRecords.end()
            );
        }

        ++expStepIndex_;
        const float progress =
            static_cast<float>(expStepIndex_) / static_cast<float>(std::max<std::size_t>(1U, expTotalSteps_));

        if (expStepIndex_ >= expTotalSteps_) {
            lastExperimentRecords_ = std::move(workingExperimentRecords_);
            activeExperiment_ = ActiveExperimentType::None;
            expAGrover_.reset();
            expARegister_.reset();
            expASpace_.reset();
            expAMeasurement_.reset();

            experimentStatus_ =
                "Completed (" + std::to_string(lastExperimentRecords_.size()) +
                " rows). Click 'Export CSV' to save.";
            controlPanel_.setExperimentProgress(false, 1.0F, experimentStatus_, true);
        } else {
            experimentStatus_ =
                "Running experiment step " + std::to_string(expStepIndex_) +
                " / " + std::to_string(expTotalSteps_) + "...";
            controlPanel_.setExperimentProgress(true, progress, experimentStatus_, false);
        }
    } catch (const std::exception& ex) {
        activeExperiment_ = ActiveExperimentType::None;
        experimentStatus_ = std::string("Experiment error: ") + ex.what();
        controlPanel_.setExperimentProgress(
            false, 0.0F, experimentStatus_, !lastExperimentRecords_.empty()
        );
    }
}

void Application::handleEvents() {
    while (const std::optional<sf::Event> event = mainWindow_->pollEvent()) {
        if (event->is<sf::Event::Closed>()) {
            mainWindow_->close();
        } else if (const auto* resized = event->getIf<sf::Event::Resized>()) {
            mainWindow_->handleResize(resized->size);
            applyLayout(resized->size);
        } else if (const auto* moved = event->getIf<sf::Event::MouseMoved>()) {
            const sf::Vector2f pos{
                static_cast<float>(moved->position.x),
                static_cast<float>(moved->position.y)
            };
            controlPanel_.handleMouseMove(pos);
            probabilityChart_.handleMouseMove(pos);
        } else if (const auto* pressed = event->getIf<sf::Event::MouseButtonPressed>()) {
            if (pressed->button == sf::Mouse::Button::Left) {
                const sf::Vector2f pos{
                    static_cast<float>(pressed->position.x),
                    static_cast<float>(pressed->position.y)
                };
                controlPanel_.handleMousePress(pos);
            }
        } else if (const auto* released = event->getIf<sf::Event::MouseButtonReleased>()) {
            if (released->button == sf::Mouse::Button::Left) {
                const sf::Vector2f pos{
                    static_cast<float>(released->position.x),
                    static_cast<float>(released->position.y)
                };
                const ControlAction action = controlPanel_.handleMouseRelease(pos);
                handleAction(action);
            }
        } else if (const auto* textEntered = event->getIf<sf::Event::TextEntered>()) {
            controlPanel_.handleTextEntered(textEntered->unicode);
        } else if (const auto* keyPressed = event->getIf<sf::Event::KeyPressed>()) {
            if (keyPressed->code == sf::Keyboard::Key::Escape) {
                mainWindow_->close();
            } else if (keyPressed->code == sf::Keyboard::Key::Enter) {
                handleAction(controlPanel_.handleReturnKey());
            } else if (!controlPanel_.isTargetInputFocused()) {
                if (keyPressed->code == sf::Keyboard::Key::Space) {
                    handleAction(autoRunning_ ? ControlAction::Pause : ControlAction::Run);
                } else if (keyPressed->code == sf::Keyboard::Key::Right ||
                           keyPressed->code == sf::Keyboard::Key::N) {
                    handleAction(ControlAction::NextIteration);
                } else if (keyPressed->code == sf::Keyboard::Key::R) {
                    handleAction(ControlAction::Reset);
                } else if (keyPressed->code == sf::Keyboard::Key::M) {
                    handleAction(ControlAction::Measure);
                } else if (keyPressed->code == sf::Keyboard::Key::C) {
                    handleAction(ControlAction::RunClassicalSearch);
                }
            }
        }
    }
}

void Application::render() {
    mainWindow_->clear(UITheme::kBackground);

    sf::RenderWindow& target = mainWindow_->getRenderWindow();
    const sf::Font* fontPtr = fontLoaded_ ? &font_ : nullptr;

    mainWindow_->drawChromeAndComparison(
        target,
        fontPtr,
        layout_,
        statisticsPanel_.getSnapshot(),
        autoRunning_
    );
    probabilityChart_.draw(target, fontPtr);
    controlPanel_.draw(target, fontPtr);
    statisticsPanel_.draw(target, fontPtr);

    mainWindow_->display();
}

} // namespace gsv
