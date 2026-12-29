#include "utils/InputValidator.h"

#include <gtest/gtest.h>

#include <cstddef>
#include <vector>

TEST(InputValidatorTests, ValidatesGuiQubitBounds) {
    EXPECT_TRUE(gsv::InputValidator::validateQubitCount(1U).valid);
    EXPECT_TRUE(gsv::InputValidator::validateQubitCount(4U).valid);
    EXPECT_TRUE(gsv::InputValidator::validateQubitCount(12U).valid);

    EXPECT_FALSE(gsv::InputValidator::validateQubitCount(0U).valid);
    EXPECT_FALSE(gsv::InputValidator::validateQubitCount(13U).valid);
    EXPECT_FALSE(gsv::InputValidator::validateQubitCount(64U).valid);
}

TEST(InputValidatorTests, ParsesValidSingleAndMultipleTargetLists) {
    const auto single = gsv::InputValidator::parseTargetIndices("5", 16U);
    EXPECT_TRUE(single.valid);
    EXPECT_EQ(single.targets, std::vector<std::size_t>{5U});

    // Handles mixed separators, whitespace, unsorted order, and deduplication
    const auto multi = gsv::InputValidator::parseTargetIndices(" 7, 2; 5 2, 7 ", 8U);
    EXPECT_TRUE(multi.valid);
    EXPECT_EQ(multi.targets, (std::vector<std::size_t>{2U, 5U, 7U}));
}

TEST(InputValidatorTests, RejectsInvalidTargetStringsAndOutOfRangeIndices) {
    EXPECT_FALSE(gsv::InputValidator::parseTargetIndices("", 8U).valid);
    EXPECT_FALSE(gsv::InputValidator::parseTargetIndices("   ,  ", 8U).valid);
    EXPECT_FALSE(gsv::InputValidator::parseTargetIndices("-1", 8U).valid);
    EXPECT_FALSE(gsv::InputValidator::parseTargetIndices("abc", 8U).valid);
    EXPECT_FALSE(gsv::InputValidator::parseTargetIndices("2, 8", 8U).valid);
    EXPECT_FALSE(gsv::InputValidator::parseTargetIndices("99999999999999999999999", 8U).valid);
}

TEST(InputValidatorTests, ValidatesCompleteConfigurations) {
    EXPECT_TRUE(gsv::InputValidator::validateConfiguration(3U, {0U, 5U, 7U}).valid);
    EXPECT_FALSE(gsv::InputValidator::validateConfiguration(3U, {0U, 8U}).valid);
    EXPECT_FALSE(gsv::InputValidator::validateConfiguration(13U, {0U}).valid);
}
