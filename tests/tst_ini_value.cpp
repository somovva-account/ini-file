#include <gmock/gmock.h>
#include <gtest/gtest.h>

#include <cstdint>
#include <limits>
#include <string>
#include <utility>

#include "ini_file/ini_value.h"

namespace ini_file {
namespace {

using ::testing::DoubleEq;
using ::testing::FloatEq;
using ::testing::Optional;

enum class Color { Red = 1, Green = 2 };

// ---------------------------------------------------------------- parse_value:
// string

TEST(IniValue, ParseShouldReturnTextAsIsWhenTypeIsString) {
    // Arrange
    const std::string text = "some text";

    // Act
    const auto value = parse_value<std::string>(text);

    // Assert
    EXPECT_EQ(value, text);
}

TEST(IniValue, ParseShouldReturnEmptyStringWhenTextIsEmptyAndTypeIsString) {
    // Arrange
    const std::string text;

    // Act
    const auto value = parse_value<std::string>(text);

    // Assert
    EXPECT_EQ(value, std::string());
}

// ---------------------------------------------------------------- parse_value:
// bool

using BoolCase = std::pair<std::string, bool>;

class IniValueBoolParamTest : public ::testing::TestWithParam<BoolCase> {};

TEST_P(IniValueBoolParamTest, ParseShouldReturnBoolWhenTextIsBooleanWord) {
    // Arrange
    const auto& [text, expected] = GetParam();

    // Act
    const auto value = parse_value<bool>(text);

    // Assert
    EXPECT_EQ(value, expected)
        << "parse_value<bool>(\"" << text << "\") != " << expected;
}

INSTANTIATE_TEST_SUITE_P(
    BooleanWords, IniValueBoolParamTest,
    ::testing::Values(
        BoolCase{"true", true}, BoolCase{"TRUE", true}, BoolCase{"True", true},
        BoolCase{"yes", true}, BoolCase{"Yes", true}, BoolCase{"on", true},
        BoolCase{"ON", true}, BoolCase{"1", true}, BoolCase{"false", false},
        BoolCase{"FALSE", false}, BoolCase{"no", false}, BoolCase{"No", false},
        BoolCase{"off", false}, BoolCase{"Off", false}, BoolCase{"0", false}));

class IniValueNotBoolParamTest : public ::testing::TestWithParam<std::string> {
};

TEST_P(IniValueNotBoolParamTest,
       ParseShouldReturnNulloptWhenTextIsNotBooleanWord) {
    // Arrange
    const std::string& text = GetParam();

    // Act
    const auto value = parse_value<bool>(text);

    // Assert
    EXPECT_EQ(value, std::nullopt)
        << "parse_value<bool>(\"" << text << "\") has a value";
}

INSTANTIATE_TEST_SUITE_P(NotBooleanWords, IniValueNotBoolParamTest,
                         ::testing::Values("", "maybe", "2", "-1", "tru",
                                           " true", "true ", "truee", "y",
                                           "n"));

// ---------------------------------------------------------------- parse_value:
// integers

TEST(IniValue, ParseShouldReturnIntegerWhenTextIsDecimal) {
    // Arrange & Act
    const auto value = parse_value<int>("42");

    // Assert
    EXPECT_EQ(value, 42);
}

TEST(IniValue, ParseShouldReturnNegativeIntegerWhenTextHasMinus) {
    // Arrange & Act
    const auto value = parse_value<int>("-17");

    // Assert
    EXPECT_EQ(value, -17);
}

TEST(IniValue, ParseShouldReturnIntegerWhenTextHasLeadingPlus) {
    // Arrange & Act
    const auto value = parse_value<int>("+7");

    // Assert
    EXPECT_EQ(value, 7);
}

TEST(IniValue, ParseShouldReturnIntegerWhenTextHasLeadingZeros) {
    // Arrange & Act
    const auto value = parse_value<int>("007");

    // Assert
    EXPECT_EQ(value, 7);
}

TEST(IniValue, ParseShouldReturnMaximumWhenTextIsMaximumOfType) {
    // Arrange
    const std::string text =
        std::to_string(std::numeric_limits<std::int64_t>::max());

    // Act
    const auto value = parse_value<std::int64_t>(text);

    // Assert
    EXPECT_EQ(value, std::numeric_limits<std::int64_t>::max());
}

TEST(IniValue, ParseShouldReturnMinimumWhenTextIsMinimumOfType) {
    // Arrange
    const std::string text =
        std::to_string(std::numeric_limits<std::int64_t>::min());

    // Act
    const auto value = parse_value<std::int64_t>(text);

    // Assert
    EXPECT_EQ(value, std::numeric_limits<std::int64_t>::min());
}

TEST(IniValue, ParseShouldReturnUnsignedWhenTextIsAboveSignedRange) {
    // Arrange & Act
    const auto value = parse_value<std::uint32_t>("4294967295");

    // Assert
    EXPECT_EQ(value, 4294967295U);
}

TEST(IniValue, ParseShouldReturnNulloptWhenIntegerOverflowsType) {
    // Arrange & Act
    const auto value = parse_value<int>("2147483648");

    // Assert
    EXPECT_EQ(value, std::nullopt);
}

TEST(IniValue, ParseShouldReturnNulloptWhenNegativeTextAndTypeIsUnsigned) {
    // Arrange & Act
    const auto value = parse_value<unsigned>("-1");

    // Assert
    EXPECT_EQ(value, std::nullopt);
}

class IniValueNotIntegerParamTest
    : public ::testing::TestWithParam<std::string> {};

TEST_P(IniValueNotIntegerParamTest,
       ParseShouldReturnNulloptWhenTextIsNotInteger) {
    // Arrange
    const std::string& text = GetParam();

    // Act
    const auto value = parse_value<int>(text);

    // Assert
    EXPECT_EQ(value, std::nullopt)
        << "parse_value<int>(\"" << text << "\") has a value";
}

INSTANTIATE_TEST_SUITE_P(NotIntegers, IniValueNotIntegerParamTest,
                         ::testing::Values("", "abc", "12abc", "1.5", "1e3",
                                           " 1", "1 ", "+", "-", "+-5", "++5",
                                           "--5", "0x10", "1,5"));

// ---------------------------------------------------------------- parse_value:
// floating point

TEST(IniValue, ParseShouldReturnDoubleWhenTextIsDecimalFraction) {
    // Arrange & Act
    const auto value = parse_value<double>("2.71828");

    // Assert
    EXPECT_THAT(value, Optional(DoubleEq(2.71828)));
}

TEST(IniValue, ParseShouldReturnFloatWhenTypeIsFloat) {
    // Arrange & Act
    const auto value = parse_value<float>("3.14");

    // Assert
    EXPECT_THAT(value, Optional(FloatEq(3.14F)));
}

TEST(IniValue, ParseShouldReturnDoubleWhenTextHasExponent) {
    // Arrange & Act
    const auto value = parse_value<double>("1.5e3");

    // Assert
    EXPECT_THAT(value, Optional(DoubleEq(1500.0)));
}

TEST(IniValue, ParseShouldReturnDoubleWhenTextIsInteger) {
    // Arrange & Act
    const auto value = parse_value<double>("10");

    // Assert
    EXPECT_THAT(value, Optional(DoubleEq(10.0)));
}

TEST(IniValue, ParseShouldReturnDoubleWhenTextHasLeadingPlus) {
    // Arrange & Act
    const auto value = parse_value<double>("+0.5");

    // Assert
    EXPECT_THAT(value, Optional(DoubleEq(0.5)));
}

class IniValueNotDoubleParamTest
    : public ::testing::TestWithParam<std::string> {};

TEST_P(IniValueNotDoubleParamTest,
       ParseShouldReturnNulloptWhenTextIsNotFiniteNumber) {
    // Arrange
    const std::string& text = GetParam();

    // Act
    const auto value = parse_value<double>(text);

    // Assert
    EXPECT_EQ(value, std::nullopt)
        << "parse_value<double>(\"" << text << "\") has a value";
}

INSTANTIATE_TEST_SUITE_P(NotNumbers, IniValueNotDoubleParamTest,
                         ::testing::Values("", "abc", "1.5x", " 1.5", "1.5 ",
                                           "nan", "inf", "-inf", "infinity",
                                           "1e999", "+-1", "."));

// ---------------------------------------------------------------- parse_value:
// enum

TEST(IniValue, ParseShouldReturnEnumeratorWhenTextIsUnderlyingNumber) {
    // Arrange & Act
    const auto value = parse_value<Color>("2");

    // Assert
    EXPECT_EQ(value, Color::Green);
}

TEST(IniValue, ParseShouldReturnNulloptWhenEnumTextIsNotNumber) {
    // Arrange & Act
    const auto value = parse_value<Color>("Green");

    // Assert
    EXPECT_EQ(value, std::nullopt);
}

// ---------------------------------------------------------------- format_value

TEST(IniValue, FormatShouldReturnTextAsIsWhenValueIsString) {
    // Arrange & Act
    const std::string text = format_value(std::string("abc"));

    // Assert
    EXPECT_EQ(text, "abc");
}

TEST(IniValue, FormatShouldReturnTextWhenValueIsStringLiteral) {
    // Arrange & Act
    const std::string text = format_value("literal");

    // Assert
    EXPECT_EQ(text, "literal");
}

TEST(IniValue, FormatShouldReturnTextWhenValueIsStringView) {
    // Arrange & Act
    const std::string text = format_value(std::string_view("view"));

    // Assert
    EXPECT_EQ(text, "view");
}

TEST(IniValue, FormatShouldReturnTrueWhenValueIsTrue) {
    // Arrange & Act
    const std::string text = format_value(true);

    // Assert
    EXPECT_EQ(text, "true");
}

TEST(IniValue, FormatShouldReturnFalseWhenValueIsFalse) {
    // Arrange & Act
    const std::string text = format_value(false);

    // Assert
    EXPECT_EQ(text, "false");
}

TEST(IniValue, FormatShouldReturnDecimalWhenValueIsNegativeInteger) {
    // Arrange & Act
    const std::string text = format_value(-123);

    // Assert
    EXPECT_EQ(text, "-123");
}

TEST(IniValue, FormatShouldReturnShortestTextWhenValueIsDouble) {
    // Arrange & Act
    const std::string text = format_value(30.5);

    // Assert
    EXPECT_EQ(text, "30.5");
}

TEST(IniValue, FormatShouldReturnNumberWhenValueIsEnum) {
    // Arrange & Act
    const std::string text = format_value(Color::Green);

    // Assert
    EXPECT_EQ(text, "2");
}

class IniValueDoubleRoundTripParamTest
    : public ::testing::TestWithParam<double> {};

TEST_P(IniValueDoubleRoundTripParamTest,
       FormatShouldProduceTextThatParsesBackToSameDouble) {
    // Arrange
    const double original = GetParam();

    // Act
    const auto restored = parse_value<double>(format_value(original));

    // Assert
    EXPECT_EQ(restored, original)
        << "round trip of " << original << " changed the value";
}

INSTANTIATE_TEST_SUITE_P(
    Doubles, IniValueDoubleRoundTripParamTest,
    ::testing::Values(0.0, 0.1, -0.1, 1.0 / 3.0, 3.141592653589793, 1e-300,
                      1e300, std::numeric_limits<double>::max(),
                      std::numeric_limits<double>::min(),
                      std::numeric_limits<double>::denorm_min()));

}  // namespace
}  // namespace ini_file
