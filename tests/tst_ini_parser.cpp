#include <gmock/gmock.h>
#include <gtest/gtest.h>

#include <sstream>
#include <string>

#include "ini_file/ini_parser.h"
#include "support/printers.h"

namespace ini_file {
namespace {

using ::testing::ElementsAre;
using ::testing::IsEmpty;
using ::testing::Optional;
using ::testing::Pair;

constexpr ParseOptions kWithInlineComments{.allow_inline_comments = true};

std::optional<std::string> ValueOf(const ParseResult& result,
                                   std::string_view section,
                                   std::string_view name) {
    return result.document.get_value(section, name);
}

// ---------------------------------------------------------------- structure

TEST(IniParser, ParseShouldReturnEmptyDocumentWhenTextIsEmpty) {
    // Arrange & Act
    const ParseResult result = parse_ini("");

    // Assert
    EXPECT_TRUE(result.document.empty());
}

TEST(IniParser, ParseShouldReportNoIssuesWhenTextIsEmpty) {
    // Arrange & Act
    const ParseResult result = parse_ini("");

    // Assert
    EXPECT_THAT(result.issues, IsEmpty());
}

TEST(
    IniParser,
    ParseShouldStoreParameterOutsideSectionsWhenParameterPrecedesFirstSection) {
    // Arrange & Act
    const ParseResult result = parse_ini("name=value\n[s]\na=1\n");

    // Assert
    EXPECT_THAT(ValueOf(result, "", "name"), Optional(std::string("value")));
}

TEST(IniParser,
     ParseShouldStoreParameterInSectionWhenParameterFollowsSectionHeader) {
    // Arrange & Act
    const ParseResult result = parse_ini("[net]\nport=8080\n");

    // Assert
    EXPECT_THAT(ValueOf(result, "net", "port"), Optional(std::string("8080")));
}

TEST(IniParser,
     ParseShouldStoreParametersInTheirOwnSectionsWhenSeveralSectionsExist) {
    // Arrange & Act
    const ParseResult result = parse_ini("[a]\nx=1\n[b]\nx=2\n");

    // Assert
    EXPECT_THAT(ValueOf(result, "b", "x"), Optional(std::string("2")));
}

TEST(IniParser, ParseShouldKeepEmptySectionWhenSectionHasNoParameters) {
    // Arrange & Act
    const ParseResult result = parse_ini("[empty]\n");

    // Assert
    EXPECT_TRUE(result.document.has_section("empty"));
}

TEST(IniParser, ParseShouldMergeSectionsWhenSectionHeaderRepeats) {
    // Arrange & Act
    const ParseResult result = parse_ini("[s]\na=1\n[t]\nb=2\n[s]\nc=3\n");

    // Assert
    EXPECT_THAT(result.document.get_parameters("s"),
                ElementsAre(Pair("a", "1"), Pair("c", "3")));
}

TEST(IniParser, ParseShouldKeepLastValueWhenParameterRepeats) {
    // Arrange & Act
    const ParseResult result = parse_ini("[s]\na=1\na=2\n");

    // Assert
    EXPECT_THAT(ValueOf(result, "s", "a"), Optional(std::string("2")));
}

TEST(IniParser, ParseShouldTreatNamesAsCaseSensitiveWhenNamesDifferInCase) {
    // Arrange & Act
    const ParseResult result = parse_ini("[S]\nA=1\n");

    // Assert
    EXPECT_EQ(ValueOf(result, "s", "a"), std::nullopt);
}

TEST(IniParser, ParseShouldReadLastLineWhenTextHasNoTrailingLineBreak) {
    // Arrange & Act
    const ParseResult result = parse_ini("[s]\na=1");

    // Assert
    EXPECT_THAT(ValueOf(result, "s", "a"), Optional(std::string("1")));
}

TEST(IniParser, ParseShouldReadFromStreamWhenInputIsStream) {
    // Arrange
    std::istringstream input("[s]\na=1\n");

    // Act
    const ParseResult result = parse_ini(input);

    // Assert
    EXPECT_THAT(ValueOf(result, "s", "a"), Optional(std::string("1")));
}

// ---------------------------------------------------------------- comments and
// blanks

TEST(IniParser, ParseShouldSkipLineWhenLineStartsWithSemicolon) {
    // Arrange & Act
    const ParseResult result = parse_ini("; a=1\n");

    // Assert
    EXPECT_TRUE(result.document.empty());
}

TEST(IniParser, ParseShouldSkipLineWhenLineStartsWithHash) {
    // Arrange & Act
    const ParseResult result = parse_ini("# a=1\n");

    // Assert
    EXPECT_TRUE(result.document.empty());
}

TEST(IniParser, ParseShouldSkipLineWhenCommentIsIndented) {
    // Arrange & Act
    const ParseResult result = parse_ini("  \t; a=1\n");

    // Assert
    EXPECT_TRUE(result.document.empty());
}

TEST(IniParser, ParseShouldReportNoIssuesWhenTextHasOnlyCommentsAndBlankLines) {
    // Arrange & Act
    const ParseResult result = parse_ini("; c\n\n   \n# c\n");

    // Assert
    EXPECT_THAT(result.issues, IsEmpty());
}

// ---------------------------------------------------------------- whitespace,
// line breaks, encoding

TEST(IniParser, ParseShouldTrimNameAndValueWhenTheyHaveSurroundingBlanks) {
    // Arrange & Act
    const ParseResult result = parse_ini("[s]\n \t name \t = \t value \t \n");

    // Assert
    EXPECT_THAT(ValueOf(result, "s", "name"), Optional(std::string("value")));
}

TEST(IniParser, ParseShouldTrimSectionNameWhenNameHasBlanksInsideBrackets) {
    // Arrange & Act
    const ParseResult result = parse_ini("[ net ]\n");

    // Assert
    EXPECT_TRUE(result.document.has_section("net"));
}

TEST(IniParser, ParseShouldTrimSectionHeaderWhenHeaderHasSurroundingBlanks) {
    // Arrange & Act
    const ParseResult result = parse_ini("  [net]  \n");

    // Assert
    EXPECT_TRUE(result.document.has_section("net"));
}

TEST(IniParser, ParseShouldSplitAtFirstEqualsSignWhenValueContainsEqualsSign) {
    // Arrange & Act
    const ParseResult result = parse_ini("url=http://host/?a=b&c=d\n");

    // Assert
    EXPECT_THAT(ValueOf(result, "", "url"),
                Optional(std::string("http://host/?a=b&c=d")));
}

TEST(IniParser, ParseShouldStoreEmptyValueWhenNothingFollowsEqualsSign) {
    // Arrange & Act
    const ParseResult result = parse_ini("a=\n");

    // Assert
    EXPECT_THAT(ValueOf(result, "", "a"), Optional(std::string()));
}

TEST(IniParser, ParseShouldKeepInnerBlanksWhenValueContainsSeveralWords) {
    // Arrange & Act
    const ParseResult result = parse_ini("a=one  two\tthree\n");

    // Assert
    EXPECT_THAT(ValueOf(result, "", "a"),
                Optional(std::string("one  two\tthree")));
}

TEST(IniParser, ParseShouldKeepSemicolonWhenInlineCommentsAreDisabled) {
    // Arrange & Act
    const ParseResult result = parse_ini("a=b ; c\n");

    // Assert
    EXPECT_THAT(ValueOf(result, "", "a"), Optional(std::string("b ; c")));
}

TEST(IniParser, ParseShouldIgnoreCarriageReturnWhenLinesEndWithCrLf) {
    // Arrange & Act
    const ParseResult result = parse_ini("[s]\r\na=1\r\n");

    // Assert
    EXPECT_THAT(ValueOf(result, "s", "a"), Optional(std::string("1")));
}

TEST(IniParser, ParseShouldIgnoreUtf8BomWhenTextStartsWithBom) {
    // Arrange & Act
    const ParseResult result = parse_ini("\xEF\xBB\xBF[s]\na=1\n");

    // Assert
    EXPECT_TRUE(result.document.has_section("s"));
}

TEST(IniParser, ParseShouldPreserveUtf8TextWhenValueHasNonAsciiCharacters) {
    // Arrange & Act
    const ParseResult result = parse_ini("[раздел]\nимя=значение\n");

    // Assert
    EXPECT_THAT(ValueOf(result, "раздел", "имя"),
                Optional(std::string("значение")));
}

// ---------------------------------------------------------------- name and
// value length

TEST(IniParser, ParseShouldReadSectionNameWhenNameIsLongerThanFiftyCharacters) {
    // Arrange
    const std::string section(300, 's');

    // Act
    const ParseResult result = parse_ini("[" + section + "]\na=1\n");

    // Assert
    EXPECT_TRUE(result.document.has_section(section));
}

TEST(IniParser,
     ParseShouldReadParameterNameWhenNameIsLongerThanFiftyCharacters) {
    // Arrange
    const std::string name(300, 'n');

    // Act
    const ParseResult result = parse_ini("[s]\n" + name + "=1\n");

    // Assert
    EXPECT_THAT(ValueOf(result, "s", name), Optional(std::string("1")));
}

TEST(IniParser, ParseShouldReadValueWhenValueIsLongerThanOneLineBuffer) {
    // Arrange
    const std::string value(100000, 'v');

    // Act
    const ParseResult result = parse_ini("a=" + value + "\n");

    // Assert
    EXPECT_THAT(ValueOf(result, "", "a"), Optional(value));
}

// ---------------------------------------------------------------- inline
// comments

TEST(IniParser, ParseShouldDropSemicolonCommentWhenInlineCommentsAreEnabled) {
    // Arrange & Act
    const ParseResult result =
        parse_ini("a=b ; comment\n", kWithInlineComments);

    // Assert
    EXPECT_THAT(ValueOf(result, "", "a"), Optional(std::string("b")));
}

TEST(IniParser, ParseShouldDropHashCommentWhenInlineCommentsAreEnabled) {
    // Arrange & Act
    const ParseResult result =
        parse_ini("a=b\t# comment\n", kWithInlineComments);

    // Assert
    EXPECT_THAT(ValueOf(result, "", "a"), Optional(std::string("b")));
}

TEST(IniParser,
     ParseShouldKeepSemicolonWhenNoBlankPrecedesItAndInlineCommentsAreEnabled) {
    // Arrange & Act
    const ParseResult result = parse_ini("a=b;c\n", kWithInlineComments);

    // Assert
    EXPECT_THAT(ValueOf(result, "", "a"), Optional(std::string("b;c")));
}

TEST(
    IniParser,
    ParseShouldStoreEmptyValueWhenValueIsOnlyCommentAndInlineCommentsAreEnabled) {
    // Arrange & Act
    const ParseResult result = parse_ini("a= ; comment\n", kWithInlineComments);

    // Assert
    EXPECT_THAT(ValueOf(result, "", "a"), Optional(std::string()));
}

TEST(IniParser,
     ParseShouldDropCommentAfterSectionHeaderWhenInlineCommentsAreEnabled) {
    // Arrange & Act
    const ParseResult result =
        parse_ini("[net] ; comment\n", kWithInlineComments);

    // Assert
    EXPECT_TRUE(result.document.has_section("net"));
}

TEST(IniParser, ParseShouldCutAtFirstCommentWhenSeveralCommentMarksFollow) {
    // Arrange & Act
    const ParseResult result = parse_ini("a=b ; c ; d\n", kWithInlineComments);

    // Assert
    EXPECT_THAT(ValueOf(result, "", "a"), Optional(std::string("b")));
}

// ---------------------------------------------------------------- issues

TEST(IniParser, ParseShouldReportMissingEqualsSignWhenLineHasNoEqualsSign) {
    // Arrange & Act
    const ParseResult result = parse_ini("just text\n");

    // Assert
    EXPECT_THAT(result.issues,
                ElementsAre(ParseIssue{1, "missing '=' in parameter"}));
}

TEST(IniParser, ParseShouldReportEmptyNameWhenLineStartsWithEqualsSign) {
    // Arrange & Act
    const ParseResult result = parse_ini("=value\n");

    // Assert
    EXPECT_THAT(result.issues,
                ElementsAre(ParseIssue{1, "empty parameter name"}));
}

TEST(IniParser,
     ParseShouldReportMalformedHeaderWhenSectionHeaderHasNoClosingBracket) {
    // Arrange & Act
    const ParseResult result = parse_ini("[net\n");

    // Assert
    EXPECT_THAT(result.issues,
                ElementsAre(ParseIssue{1, "malformed section header"}));
}

TEST(IniParser, ParseShouldReportMalformedHeaderWhenTextFollowsClosingBracket) {
    // Arrange & Act
    const ParseResult result = parse_ini("[net]x\n");

    // Assert
    EXPECT_THAT(result.issues,
                ElementsAre(ParseIssue{1, "malformed section header"}));
}

TEST(IniParser, ParseShouldReportInvalidSectionNameWhenSectionNameIsEmpty) {
    // Arrange & Act
    const ParseResult result = parse_ini("[]\n");

    // Assert
    EXPECT_THAT(result.issues,
                ElementsAre(ParseIssue{1, "invalid section name"}));
}

TEST(IniParser,
     ParseShouldReportInvalidSectionNameWhenNameContainsClosingBracket) {
    // Arrange & Act
    const ParseResult result = parse_ini("[a]b]\n");

    // Assert
    EXPECT_THAT(result.issues,
                ElementsAre(ParseIssue{1, "invalid section name"}));
}

TEST(IniParser,
     ParseShouldReportInvalidParameterWhenValueContainsCarriageReturn) {
    // Arrange & Act
    const ParseResult result = parse_ini("a=x\ry\n");

    // Assert
    EXPECT_THAT(result.issues, ElementsAre(ParseIssue{1, "invalid parameter"}));
}

TEST(IniParser,
     ParseShouldCountLinesFromOneWhenCommentsAndBlankLinesPrecedeIssue) {
    // Arrange & Act
    const ParseResult result = parse_ini("; comment\n\n[s]\nbroken line\n");

    // Assert
    EXPECT_THAT(result.issues,
                ElementsAre(ParseIssue{4, "missing '=' in parameter"}));
}

TEST(IniParser, ParseShouldReportIssuesInTextOrderWhenSeveralLinesAreBroken) {
    // Arrange & Act
    const ParseResult result = parse_ini("one\n[two\n=three\n");

    // Assert
    EXPECT_THAT(result.issues,
                ElementsAre(ParseIssue{1, "missing '=' in parameter"},
                            ParseIssue{2, "malformed section header"},
                            ParseIssue{3, "empty parameter name"}));
}

TEST(IniParser, ParseShouldContinueAfterBrokenLineWhenLaterLinesAreValid) {
    // Arrange & Act
    const ParseResult result = parse_ini("broken\na=1\n");

    // Assert
    EXPECT_THAT(ValueOf(result, "", "a"), Optional(std::string("1")));
}

TEST(IniParser, ParseShouldKeepCurrentSectionWhenSectionHeaderIsMalformed) {
    // Arrange & Act
    const ParseResult result = parse_ini("[good]\n[bad\na=1\n");

    // Assert
    EXPECT_THAT(ValueOf(result, "good", "a"), Optional(std::string("1")));
}

TEST(IniParser, ParseShouldCountLineAfterBomWhenFirstLineHasBom) {
    // Arrange & Act
    const ParseResult result = parse_ini(
        "\xEF\xBB\xBF"
        "broken\n");

    // Assert
    EXPECT_THAT(result.issues,
                ElementsAre(ParseIssue{1, "missing '=' in parameter"}));
}

}  // namespace
}  // namespace ini_file
