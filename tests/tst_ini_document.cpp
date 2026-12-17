#include <gmock/gmock.h>
#include <gtest/gtest.h>

#include <string>

#include "ini_file/ini_document.h"

namespace ini_file {
namespace {

using ::testing::ElementsAre;
using ::testing::IsEmpty;
using ::testing::Optional;
using ::testing::Pair;

class IniDocumentTest : public ::testing::Test {
   protected:
    IniDocument document_;
};

// ---------------------------------------------------------------- set_value /
// get_value

TEST_F(IniDocumentTest, SetValueShouldStoreValueWhenSectionAndNameAreValid) {
    // Arrange
    document_.set_value("net", "port", "8080");

    // Act
    const auto value = document_.get_value("net", "port");

    // Assert
    EXPECT_THAT(value, Optional(std::string("8080")));
}

TEST_F(IniDocumentTest,
       SetValueShouldStoreValueOutsideSectionsWhenSectionIsEmpty) {
    // Arrange
    document_.set_value("", "name", "value");

    // Act
    const auto value = document_.get_value("", "name");

    // Assert
    EXPECT_THAT(value, Optional(std::string("value")));
}

TEST_F(IniDocumentTest, SetValueShouldNotCreateSectionWhenSectionIsEmpty) {
    // Arrange
    document_.set_value("", "name", "value");

    // Act
    const auto sections = document_.get_sections();

    // Assert
    EXPECT_THAT(sections, IsEmpty());
}

TEST_F(IniDocumentTest, SetValueShouldCreateSectionWhenSectionDoesNotExist) {
    // Arrange & Act
    document_.set_value("net", "port", "8080");

    // Assert
    EXPECT_TRUE(document_.has_section("net"));
}

TEST_F(IniDocumentTest, SetValueShouldReplaceValueWhenParameterExists) {
    // Arrange
    document_.set_value("net", "port", "8080");
    document_.set_value("net", "port", "9090");

    // Act
    const auto value = document_.get_value("net", "port");

    // Assert
    EXPECT_THAT(value, Optional(std::string("9090")));
}

TEST_F(IniDocumentTest, SetValueShouldStoreEmptyValueWhenValueIsEmpty) {
    // Arrange
    document_.set_value("net", "host", "");

    // Act
    const auto value = document_.get_value("net", "host");

    // Assert
    EXPECT_THAT(value, Optional(std::string()));
}

TEST_F(IniDocumentTest,
       SetValueShouldTreatNamesAsCaseSensitiveWhenNamesDifferInCase) {
    // Arrange
    document_.set_value("Net", "Port", "1");

    // Act
    const bool has_lower_case = document_.has_parameter("net", "port");

    // Assert
    EXPECT_FALSE(has_lower_case);
}

TEST_F(IniDocumentTest,
       SetValueShouldAcceptLongNamesWhenNamesAreLongerThanThousandCharacters) {
    // Arrange
    const std::string long_name(1500, 'n');

    // Act
    const bool stored =
        document_.set_value(long_name, long_name, std::string(1500, 'v'));

    // Assert
    EXPECT_TRUE(stored);
}

TEST_F(IniDocumentTest, GetValueShouldReturnNulloptWhenSectionDoesNotExist) {
    // Arrange & Act
    const auto value = document_.get_value("missing", "name");

    // Assert
    EXPECT_EQ(value, std::nullopt);
}

TEST_F(IniDocumentTest, GetValueShouldReturnNulloptWhenParameterDoesNotExist) {
    // Arrange
    document_.add_section("net");

    // Act
    const auto value = document_.get_value("net", "missing");

    // Assert
    EXPECT_EQ(value, std::nullopt);
}

// ---------------------------------------------------------------- validation

struct InvalidSetCase {
    std::string section;
    std::string name;
    std::string value;
    std::string description;
};

class IniDocumentInvalidSetParamTest
    : public ::testing::TestWithParam<InvalidSetCase> {};

TEST_P(IniDocumentInvalidSetParamTest,
       SetValueShouldReturnFalseWhenArgumentCannotBeReadBack) {
    // Arrange
    const InvalidSetCase& test_case = GetParam();
    IniDocument document;

    // Act
    const bool stored =
        document.set_value(test_case.section, test_case.name, test_case.value);

    // Assert
    EXPECT_FALSE(stored) << "set_value accepted: " << test_case.description;
}

TEST_P(IniDocumentInvalidSetParamTest,
       SetValueShouldLeaveDocumentUnchangedWhenArgumentIsInvalid) {
    // Arrange
    const InvalidSetCase& test_case = GetParam();
    IniDocument document;

    // Act
    document.set_value(test_case.section, test_case.name, test_case.value);

    // Assert
    EXPECT_TRUE(document.empty())
        << "document changed by: " << test_case.description;
}

INSTANTIATE_TEST_SUITE_P(
    InvalidArguments, IniDocumentInvalidSetParamTest,
    ::testing::Values(
        InvalidSetCase{"s", "", "v", "empty name"},
        InvalidSetCase{"s", "a=b", "v", "name with '='"},
        InvalidSetCase{"s", "a\nb", "v", "name with line feed"},
        InvalidSetCase{"s", "a\rb", "v", "name with carriage return"},
        InvalidSetCase{"s", " a", "v", "name with leading blank"},
        InvalidSetCase{"s", "a ", "v", "name with trailing blank"},
        InvalidSetCase{"s", "[a", "v", "name starting with '['"},
        InvalidSetCase{"s", ";a", "v", "name starting with ';'"},
        InvalidSetCase{"s", "#a", "v", "name starting with '#'"},
        InvalidSetCase{"s", "a", "x\ny", "value with line feed"},
        InvalidSetCase{"s", "a", "x\ry", "value with carriage return"},
        InvalidSetCase{"s", "a", " x", "value with leading blank"},
        InvalidSetCase{"s", "a", "x\t", "value with trailing tab"},
        InvalidSetCase{"a]b", "a", "v", "section with ']'"},
        InvalidSetCase{"a\nb", "a", "v", "section with line feed"},
        InvalidSetCase{" s", "a", "v", "section with leading blank"},
        InvalidSetCase{"s ", "a", "v", "section with trailing blank"}));

TEST_F(IniDocumentTest, AddSectionShouldReturnFalseWhenNameIsInvalid) {
    // Arrange & Act
    const bool added = document_.add_section("a]b");

    // Assert
    EXPECT_FALSE(added);
}

TEST_F(IniDocumentTest, AddSectionShouldCreateEmptySectionWhenNameIsValid) {
    // Arrange & Act
    document_.add_section("empty");

    // Assert
    EXPECT_TRUE(document_.has_section("empty"));
}

TEST_F(IniDocumentTest, AddSectionShouldKeepParametersWhenSectionExists) {
    // Arrange
    document_.set_value("net", "port", "1");

    // Act
    document_.add_section("net");

    // Assert
    EXPECT_TRUE(document_.has_parameter("net", "port"));
}

// ---------------------------------------------------------------- enumeration

TEST_F(IniDocumentTest, GetSectionsShouldReturnNamesInAscendingOrder) {
    // Arrange
    document_.add_section("b");
    document_.add_section("c");
    document_.add_section("a");

    // Act
    const auto sections = document_.get_sections();

    // Assert
    EXPECT_THAT(sections, ElementsAre("a", "b", "c"));
}

TEST_F(IniDocumentTest, GetParametersShouldReturnPairsInAscendingOrderOfNames) {
    // Arrange
    document_.set_value("s", "b", "2");
    document_.set_value("s", "a", "1");

    // Act
    const auto& parameters = document_.get_parameters("s");

    // Assert
    EXPECT_THAT(parameters, ElementsAre(Pair("a", "1"), Pair("b", "2")));
}

TEST_F(IniDocumentTest,
       GetParametersShouldReturnParametersOutsideSectionsWhenSectionIsEmpty) {
    // Arrange
    document_.set_value("", "g", "1");
    document_.set_value("s", "x", "2");

    // Act
    const auto& parameters = document_.get_parameters("");

    // Assert
    EXPECT_THAT(parameters, ElementsAre(Pair("g", "1")));
}

TEST_F(IniDocumentTest,
       GetParametersShouldReturnEmptySetWhenSectionDoesNotExist) {
    // Arrange & Act
    const auto& parameters = document_.get_parameters("missing");

    // Assert
    EXPECT_THAT(parameters, IsEmpty());
}

// ---------------------------------------------------------------- removal

TEST_F(IniDocumentTest, RemoveParameterShouldReturnTrueWhenParameterExists) {
    // Arrange
    document_.set_value("s", "a", "1");

    // Act
    const bool removed = document_.remove_parameter("s", "a");

    // Assert
    EXPECT_TRUE(removed);
}

TEST_F(IniDocumentTest,
       RemoveParameterShouldDeleteParameterWhenParameterExists) {
    // Arrange
    document_.set_value("s", "a", "1");

    // Act
    document_.remove_parameter("s", "a");

    // Assert
    EXPECT_FALSE(document_.has_parameter("s", "a"));
}

TEST_F(IniDocumentTest,
       RemoveParameterShouldKeepSectionWhenLastParameterIsRemoved) {
    // Arrange
    document_.set_value("s", "a", "1");

    // Act
    document_.remove_parameter("s", "a");

    // Assert
    EXPECT_TRUE(document_.has_section("s"));
}

TEST_F(IniDocumentTest,
       RemoveParameterShouldDeleteParameterOutsideSectionsWhenSectionIsEmpty) {
    // Arrange
    document_.set_value("", "g", "1");

    // Act
    document_.remove_parameter("", "g");

    // Assert
    EXPECT_FALSE(document_.has_parameter("", "g"));
}

TEST_F(IniDocumentTest,
       RemoveParameterShouldReturnFalseWhenParameterDoesNotExist) {
    // Arrange
    document_.add_section("s");

    // Act
    const bool removed = document_.remove_parameter("s", "a");

    // Assert
    EXPECT_FALSE(removed);
}

TEST_F(IniDocumentTest,
       RemoveParameterShouldReturnFalseWhenSectionDoesNotExist) {
    // Arrange & Act
    const bool removed = document_.remove_parameter("missing", "a");

    // Assert
    EXPECT_FALSE(removed);
}

TEST_F(IniDocumentTest,
       RemoveSectionShouldDeleteSectionWithParametersWhenSectionExists) {
    // Arrange
    document_.set_value("s", "a", "1");

    // Act
    document_.remove_section("s");

    // Assert
    EXPECT_FALSE(document_.has_parameter("s", "a"));
}

TEST_F(IniDocumentTest, RemoveSectionShouldReturnFalseWhenSectionDoesNotExist) {
    // Arrange & Act
    const bool removed = document_.remove_section("missing");

    // Assert
    EXPECT_FALSE(removed);
}

TEST_F(IniDocumentTest,
       ClearShouldMakeDocumentEmptyWhenDocumentHasSectionsAndGlobalParameters) {
    // Arrange
    document_.set_value("", "g", "1");
    document_.set_value("s", "a", "1");

    // Act
    document_.clear();

    // Assert
    EXPECT_TRUE(document_.empty());
}

// ---------------------------------------------------------------- comparison

TEST_F(
    IniDocumentTest,
    EqualityShouldHoldWhenDocumentsHaveSameContentInDifferentInsertionOrder) {
    // Arrange
    IniDocument other;
    document_.set_value("s", "a", "1");
    document_.set_value("s", "b", "2");
    other.set_value("s", "b", "2");
    other.set_value("s", "a", "1");

    // Act
    const bool equal = document_ == other;

    // Assert
    EXPECT_TRUE(equal);
}

TEST_F(IniDocumentTest, EqualityShouldNotHoldWhenValuesDiffer) {
    // Arrange
    IniDocument other;
    document_.set_value("s", "a", "1");
    other.set_value("s", "a", "2");

    // Act
    const bool equal = document_ == other;

    // Assert
    EXPECT_FALSE(equal);
}

TEST_F(IniDocumentTest,
       EqualityShouldNotHoldWhenOnlyOneDocumentHasEmptySection) {
    // Arrange
    IniDocument other;
    other.add_section("s");

    // Act
    const bool equal = document_ == other;

    // Assert
    EXPECT_FALSE(equal);
}

}  // namespace
}  // namespace ini_file
