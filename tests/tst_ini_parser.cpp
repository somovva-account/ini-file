#include "ini_file/ini_parser.h"

#include <gmock/gmock.h>
#include <gtest/gtest.h>

#include <sstream>
#include <string>

#include "support/printers.h"

namespace ini_file {
namespace {

using ::testing::ElementsAre;
using ::testing::IsEmpty;
using ::testing::Optional;

constexpr ParseOptions kLastWins{.duplicates = DuplicatePolicy::LastWins};
constexpr ParseOptions kOutsideGlobals{.accept_parameters_outside_sections = true};
constexpr ParseOptions kInlineComments{.allow_inline_comments = true};
constexpr ParseOptions kHashComments{.hash_comments = true};

std::optional<std::string> ValueOf(const ParseResult& result, std::string_view section,
                                   std::string_view name) {
    return result.document.get_value(section, name);
}

// ---------------------------------------------------------------- structure

TEST(IniParser, ParseShouldIgnoreParameterWhenItAppearsBeforeFirstSection) {
    // Arrange & Act
    const ParseResult result = parse_ini("name=value\n[s]\na=1\n");

    // Assert
    EXPECT_THAT(ValueOf(result, "", "name"), std::nullopt);
}

TEST(IniParser, ParseShouldReportIgnoredParameterWhenItAppearsBeforeFirstSection) {
    // Arrange & Act
    const ParseResult result = parse_ini("name=value\n[s]\na=1\n");

    // Assert
    EXPECT_THAT(result.issues, ElementsAre(ParseIssue{1, "parameter outside section ignored"}));
}

TEST(IniParser, ParseShouldStoreParameterOutsideSectionsWhenOptionIsEnabled) {
    // Arrange & Act
    const ParseResult result = parse_ini("name=value\n[s]\na=1\n", kOutsideGlobals);

    // Assert
    EXPECT_THAT(ValueOf(result, "", "name"), Optional(std::string("value")));
}

TEST(IniParser, ParseShouldStoreParameterInSectionWhenParameterFollowsSectionHeader) {
    // Arrange & Act
    const ParseResult result = parse_ini("[net]\nport=8080\n");

    // Assert
    EXPECT_THAT(ValueOf(result, "net", "port"), Optional(std::string("8080")));
}

TEST(IniParser, ParseShouldKeepFirstValueWhenParameterRepeats) {
    // Arrange & Act
    const ParseResult result = parse_ini("[s]\na=1\na=2\n");

    // Assert
    EXPECT_THAT(ValueOf(result, "s", "a"), Optional(std::string("1")));
}

TEST(IniParser, ParseShouldReportDuplicateParameterWhenFirstWinsPolicyIsActive) {
    // Arrange & Act
    const ParseResult result = parse_ini("[s]\na=1\na=2\n");

    // Assert
    EXPECT_THAT(result.issues, ElementsAre(ParseIssue{3, "duplicate parameter ignored"}));
}

TEST(IniParser, ParseShouldKeepLastValueWhenLastWinsPolicyIsActive) {
    // Arrange & Act
    const ParseResult result = parse_ini("[s]\na=1\na=2\n", kLastWins);

    // Assert
    EXPECT_THAT(ValueOf(result, "s", "a"), Optional(std::string("2")));
}

TEST(IniParser, ParseShouldIgnoreBodyWhenSectionHeaderRepeats) {
    // Arrange & Act
    const ParseResult result = parse_ini("[s]\na=1\n[t]\nb=2\n[s]\nc=3\n");

    // Assert
    EXPECT_THAT(ValueOf(result, "s", "a"), Optional(std::string("1")));
}

TEST(IniParser, ParseShouldReportDuplicateSectionWhenFirstWinsPolicyIsActive) {
    // Arrange & Act
    const ParseResult result = parse_ini("[s]\na=1\n[s]\nc=3\n");

    // Assert
    EXPECT_THAT(result.issues, ElementsAre(ParseIssue{3, "duplicate section ignored"}));
}

TEST(IniParser, ParseShouldFindParameterWhenSectionNameDiffersInCase) {
    // Arrange & Act
    const ParseResult result = parse_ini("[Section]\nKey=Value\n");

    // Assert
    EXPECT_THAT(ValueOf(result, "section", "key"), Optional(std::string("Value")));
}

TEST(IniParser, ParseShouldStripQuotesWhenValueIsQuoted) {
    // Arrange & Act
    const ParseResult result = parse_ini("[s]\ntitle=\"Hello World\"\n");

    // Assert
    EXPECT_THAT(ValueOf(result, "s", "title"), Optional(std::string("Hello World")));
}

TEST(IniParser, ParseShouldIgnoreTextAfterClosingBracketOnSectionLine) {
    // Arrange & Act
    const ParseResult result = parse_ini("[net] extra junk\nport=1\n");

    // Assert
    EXPECT_TRUE(result.document.has_section("net"));
}

// ---------------------------------------------------------------- comments

TEST(IniParser, ParseShouldSkipLineWhenLineStartsWithSemicolon) {
    // Arrange & Act
    const ParseResult result = parse_ini("; a=1\n[s]\nx=1\n");

    // Assert
    EXPECT_FALSE(result.document.has_parameter("s", "a"));
}

TEST(IniParser, ParseShouldParseLineWhenLineStartsWithHashAndContainsEquals) {
    // Arrange & Act
    const ParseResult result = parse_ini("[s]\n#tag=value\n");

    // Assert
    EXPECT_THAT(ValueOf(result, "s", "#tag"), Optional(std::string("value")));
}

TEST(IniParser, ParseShouldKeepSemicolonInValueWhenInlineCommentsAreDisabled) {
    // Arrange & Act
    const ParseResult result = parse_ini("[s]\na=b ; c\n");

    // Assert
    EXPECT_THAT(ValueOf(result, "s", "a"), Optional(std::string("b ; c")));
}

TEST(IniParser, ParseShouldDropTrailingCommentWhenInlineCommentsAreEnabled) {
    // Arrange & Act
    const ParseResult result = parse_ini("[s]\na=b ; c\n", kInlineComments);

    // Assert
    EXPECT_THAT(ValueOf(result, "s", "a"), Optional(std::string("b")));
}

TEST(IniParser, ParseShouldSkipLineWhenLineStartsWithHashAndHashCommentsAreEnabled) {
    // Arrange & Act
    const ParseResult result = parse_ini("# a=1\n[s]\nx=1\n", kHashComments);

    // Assert
    EXPECT_THAT(result.issues, IsEmpty());
}

// ---------------------------------------------------------------- issues

TEST(IniParser, ParseShouldReportMissingEqualsSignWhenLineHasNoEqualsSign) {
    // Arrange & Act
    const ParseResult result = parse_ini("[s]\njust text\n");

    // Assert
    EXPECT_THAT(result.issues, ElementsAre(ParseIssue{2, "missing '=' in parameter"}));
}

TEST(IniParser, ParseFromStreamShouldParseWhenInputIsStream) {
    // Arrange
    std::istringstream input("[s]\na=1\n");

    // Act
    const ParseResult result = parse_ini(input);

    // Assert
    EXPECT_THAT(ValueOf(result, "s", "a"), Optional(std::string("1")));
}

}  // namespace
}  // namespace ini_file