#include "core/SearchSpace.h"

#include <gtest/gtest.h>

#include <cstddef>
#include <stdexcept>
#include <vector>

TEST(SearchSpaceTests, CalculatesCorrectSearchSpaceSizes) {
    const gsv::SearchSpace space1(1U);
    EXPECT_EQ(space1.getNumQubits(), 1U);
    EXPECT_EQ(space1.getSize(), 2U);

    const gsv::SearchSpace space3(3U);
    EXPECT_EQ(space3.getNumQubits(), 3U);
    EXPECT_EQ(space3.getSize(), 8U);

    const gsv::SearchSpace space10(10U);
    EXPECT_EQ(space10.getNumQubits(), 10U);
    EXPECT_EQ(space10.getSize(), 1024U);

    const gsv::SearchSpace space12(12U);
    EXPECT_EQ(space12.getNumQubits(), 12U);
    EXPECT_EQ(space12.getSize(), 4096U);
}

TEST(SearchSpaceTests, StartsWithEmptyTargetSet) {
    const gsv::SearchSpace space(3U);

    EXPECT_EQ(space.getTargetCount(), 0U);
    EXPECT_FALSE(space.hasTargets());
    EXPECT_TRUE(space.getTargets().empty());
    EXPECT_TRUE(space.getTargetSet().empty());

    for (std::size_t i = 0; i < space.getSize(); ++i) {
        EXPECT_FALSE(space.isTarget(i));
    }
}

TEST(SearchSpaceTests, AddsSingleTargetAndPerformsLookup) {
    gsv::SearchSpace space(3U); // N = 8

    EXPECT_TRUE(space.addTarget(5U));
    EXPECT_EQ(space.getTargetCount(), 1U);
    EXPECT_TRUE(space.hasTargets());
    EXPECT_TRUE(space.isTarget(5U));
    EXPECT_FALSE(space.isTarget(0U));
    EXPECT_FALSE(space.isTarget(7U));
    EXPECT_EQ(space.getTargets(), std::vector<std::size_t>{5U});
}

TEST(SearchSpaceTests, SupportsMultipleTargetsAndPreventsDuplicates) {
    // Specification example: 3 qubits -> 8 items, targets {2, 5, 7}, count = 3
    gsv::SearchSpace space(3U);

    EXPECT_TRUE(space.addTarget(7U));
    EXPECT_TRUE(space.addTarget(2U));
    EXPECT_TRUE(space.addTarget(5U));

    // Duplicate additions return false and do not inflate target count
    EXPECT_FALSE(space.addTarget(5U));
    EXPECT_FALSE(space.addTarget(2U));

    EXPECT_EQ(space.getTargetCount(), 3U);
    EXPECT_TRUE(space.isTarget(2U));
    EXPECT_TRUE(space.isTarget(5U));
    EXPECT_TRUE(space.isTarget(7U));
    EXPECT_FALSE(space.isTarget(3U));

    const std::vector<std::size_t> expectedTargets{2U, 5U, 7U};
    EXPECT_EQ(space.getTargets(), expectedTargets);
}

TEST(SearchSpaceTests, RemovesTargetsAndClearsTargetSet) {
    gsv::SearchSpace space(3U);
    space.addTarget(2U);
    space.addTarget(5U);
    space.addTarget(7U);

    EXPECT_TRUE(space.removeTarget(5U));
    EXPECT_FALSE(space.isTarget(5U));
    EXPECT_EQ(space.getTargetCount(), 2U);
    EXPECT_EQ(space.getTargets(), (std::vector<std::size_t>{2U, 7U}));

    // Removing a valid index that is not marked returns false safely
    EXPECT_FALSE(space.removeTarget(5U));
    EXPECT_FALSE(space.removeTarget(0U));
    EXPECT_EQ(space.getTargetCount(), 2U);

    space.clearTargets();
    EXPECT_EQ(space.getTargetCount(), 0U);
    EXPECT_FALSE(space.hasTargets());
    EXPECT_TRUE(space.getTargets().empty());
}

TEST(SearchSpaceTests, ValidatesCandidateIndicesAndRejectsInvalidInputs) {
    EXPECT_THROW(gsv::SearchSpace(0U), std::invalid_argument);
    EXPECT_THROW(
        gsv::SearchSpace(gsv::SearchSpace::kMaxQubits + 1U),
        std::invalid_argument
    );
    EXPECT_THROW(gsv::SearchSpace(64U), std::invalid_argument);

    gsv::SearchSpace space(3U); // Valid indices: 0..7
    EXPECT_TRUE(space.isValidIndex(0U));
    EXPECT_TRUE(space.isValidIndex(7U));
    EXPECT_FALSE(space.isValidIndex(8U));
    EXPECT_FALSE(space.isValidIndex(999U));

    EXPECT_THROW(space.addTarget(8U), std::out_of_range);
    EXPECT_THROW(space.removeTarget(8U), std::out_of_range);
    EXPECT_THROW(space.isTarget(8U), std::out_of_range);
}
