#include "utils/Constants.h"

#include "algorithms/DiffusionOperator.h"
#include "algorithms/GroverAlgorithm.h"
#include "algorithms/LinearSearch.h"
#include "algorithms/Oracle.h"
#include "analysis/ComplexityAnalyzer.h"
#include "analysis/Measurement.h"
#include "analysis/ProbabilityCalculator.h"
#include "analysis/TheoreticalModel.h"
#include "core/QuantumRegister.h"
#include "core/QuantumState.h"
#include "core/SearchSpace.h"
#include "utils/CSVExporter.h"
#include "utils/InputValidator.h"

#include <gtest/gtest.h>

#include <string>

TEST(Phase1SmokeTest, ApplicationConstantsAreValid) {
    EXPECT_EQ(std::string(gsv::constants::kApplicationTitle), "Grover Search Visualizer");
    EXPECT_GT(gsv::constants::kDefaultWindowWidth, 0U);
    EXPECT_GT(gsv::constants::kDefaultWindowHeight, 0U);
    EXPECT_GT(gsv::constants::kTargetFrameRate, 0U);
}

TEST(Phase1SmokeTest, ModuleSkeletonsCompileAndInstantiate) {
    [[maybe_unused]] gsv::QuantumState state;
    [[maybe_unused]] gsv::QuantumRegister reg(1);
    [[maybe_unused]] gsv::SearchSpace space(1);
    [[maybe_unused]] gsv::Oracle oracle;
    [[maybe_unused]] gsv::DiffusionOperator diffusion;
    [[maybe_unused]] gsv::GroverAlgorithm grover(reg, space);
    [[maybe_unused]] gsv::LinearSearch linear;
    [[maybe_unused]] gsv::ProbabilityCalculator probCalc;
    [[maybe_unused]] gsv::Measurement measurement;
    [[maybe_unused]] gsv::ComplexityAnalyzer analyzer;
    [[maybe_unused]] gsv::TheoreticalModel theoretical;
    [[maybe_unused]] gsv::CSVExporter exporter;
    [[maybe_unused]] gsv::InputValidator validator;

    SUCCEED();
}
