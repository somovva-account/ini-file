#include <gmock/gmock.h>
#include <gtest/gtest.h>

#include <filesystem>
#include <fstream>
#include <iterator>
#include <sstream>
#include <string>

#include "ini_file/ini_file.h"
#include "support/printers.h"
#include "support/temp_directory.h"

namespace ini_file {
namespace {

using ::testing::DoubleEq;
using ::testing::ElementsAre;
using ::testing::FloatEq;
using ::testing::IsEmpty;
using ::testing::Optional;
using ::testing::Pair;

enum class Mode { Fast = 1, Safe = 2 };

constexpr char kSampleContent[] = R"(
; Sample sections (Windows INI: parameters only inside [section])
[globals]
global_param1 = global_value1
global.param2 = 42

[section1]
param1 = value1
param2 = 123
param3 = true

[section1.subsection]
nested.param = nested_value

[section2]
float_value = 3.14
double_value = 2.71828
)";

class IniFileTest : public ::testing::Test {
   protected:
    std::filesystem::path WriteSampleFile() {
        return directory_.WriteFile("sample.ini", kSampleContent);
    }

    IniFile LoadSample() {
        IniFile file;
        file.load(WriteSampleFile());
        return file;
    }

    support::TempDirectory directory_;
};

// ---------------------------------------------------------------- load

TEST_F(IniFileTest, LoadShouldReturnTrueWhenFileExists) {
    // Arrange
    const auto path = WriteSampleFile();
    IniFile file;

    // Act
    const bool loaded = file.load(path);

    // Assert
    EXPECT_TRUE(loaded);
}

TEST_F(IniFileTest, IsLoadedShouldReturnTrueWhenFileIsLoaded) {
    // Arrange
    const IniFile file = LoadSample();

    // Act
    const bool loaded = file.is_loaded();

    // Assert
    EXPECT_TRUE(loaded);
}

TEST_F(IniFileTest, LoadShouldReturnFalseWhenFileDoesNotExist) {
    // Arrange
    IniFile file;

    // Act
    const bool loaded = file.load(directory_.PathOf("missing.ini"));

    // Assert
    EXPECT_FALSE(loaded);
}

TEST_F(IniFileTest, IsLoadedShouldReturnFalseWhenLoadFails) {
    // Arrange
    IniFile file;
    file.load(directory_.PathOf("missing.ini"));

    // Act
    const bool loaded = file.is_loaded();

    // Assert
    EXPECT_FALSE(loaded);
}

TEST_F(IniFileTest, LoadShouldKeepPreviousContentWhenFileDoesNotExist) {
    // Arrange
    IniFile file = LoadSample();
    file.load(directory_.PathOf("missing.ini"));

    // Act
    const bool has_section = file.has_section("section1");

    // Assert
    EXPECT_TRUE(has_section);
}

TEST_F(IniFileTest, LoadShouldReplaceContentWhenAnotherFileIsLoaded) {
    // Arrange
    IniFile file = LoadSample();
    file.load(directory_.WriteFile("other.ini", "[other]\na=1\n"));

    // Act
    const bool has_old_section = file.has_section("section1");

    // Assert
    EXPECT_FALSE(has_old_section);
}

TEST_F(IniFileTest, LoadShouldRememberFileName) {
    // Arrange
    const auto path = WriteSampleFile();
    IniFile file;
    file.load(path);

    // Act
    const auto& file_name = file.get_filename();

    // Assert
    EXPECT_EQ(file_name, path);
}

TEST_F(IniFileTest, ConstructorShouldLoadFileWhenFileExists) {
    // Arrange
    const auto path = WriteSampleFile();

    // Act
    const IniFile file(path);

    // Assert
    EXPECT_TRUE(file.has_section("section1"));
}

TEST_F(IniFileTest, ConstructorShouldLeaveObjectNotLoadedWhenFileDoesNotExist) {
    // Arrange & Act
    const IniFile file(directory_.PathOf("missing.ini"));

    // Assert
    EXPECT_FALSE(file.is_loaded());
}

TEST_F(IniFileTest, ConstructorShouldApplyParseOptionsWhenOptionsAreGiven) {
    // Arrange
    const auto path =
        directory_.WriteFile("inline.ini", "[s]\na=b ; comment\n");

    // Act
    const IniFile file(path, ParseOptions{.allow_inline_comments = true});

    // Assert
    EXPECT_THAT(file.get_value<std::string>("s", "a"), Optional(std::string("b")));
}

TEST_F(IniFileTest, LoadShouldApplyParseOptionsWhenOptionsAreSetBeforeLoad) {
    // Arrange
    const auto path =
        directory_.WriteFile("inline.ini", "[s]\na=b ; comment\n");
    IniFile file;
    file.set_parse_options(ParseOptions{.allow_inline_comments = true});
    file.load(path);

    // Act
    const auto value = file.get_value<std::string>("s", "a");

    // Assert
    EXPECT_THAT(value, Optional(std::string("b")));
}

TEST_F(IniFileTest, LoadShouldReadLongSectionAndParameterNames) {
    // Arrange
    const std::string section(120, 's');
    const std::string parameter(120, 'p');
    const auto path = directory_.WriteFile(
        "long.ini", "[" + section + "]\n" + parameter + "=1\n");
    IniFile file;
    file.load(path);

    // Act
    const auto value = file.get_value<int>(section, parameter);

    // Assert
    EXPECT_THAT(value, Optional(1));
}

TEST_F(IniFileTest,
       GetParseIssuesShouldReturnSkippedLinesWhenFileHasBrokenLines) {
    // Arrange
    const auto path = directory_.WriteFile("broken.ini", "[s]\na=1\nbroken\n");
    IniFile file;
    file.load(path);

    // Act
    const auto& issues = file.get_parse_issues();

    // Assert
    EXPECT_THAT(issues, ElementsAre(ParseIssue{3, "missing '=' in parameter"}));
}

TEST_F(IniFileTest, GetParseIssuesShouldBeEmptyWhenFileIsValid) {
    // Arrange
    const IniFile file = LoadSample();

    // Act
    const auto& issues = file.get_parse_issues();

    // Assert
    EXPECT_THAT(issues, IsEmpty());
}

// ---------------------------------------------------------------- reload

TEST_F(IniFileTest, ReloadShouldPickUpChangesWhenFileWasModified) {
    // Arrange
    IniFile file = LoadSample();
    directory_.WriteFile("sample.ini", "[globals]\nnew_param = new_value\n");

    // Act
    const bool reloaded = file.reload();

    // Assert
    EXPECT_TRUE(reloaded);
}

TEST_F(IniFileTest, ReloadShouldReplaceContentWhenFileWasModified) {
    // Arrange
    IniFile file = LoadSample();
    directory_.WriteFile("sample.ini", "[globals]\nnew_param = new_value\n");
    file.reload();

    // Act
    const bool has_new_parameter = file.has_parameter("globals", "new_param");

    // Assert
    EXPECT_TRUE(has_new_parameter);
}

TEST_F(IniFileTest, ReloadShouldDiscardUnsavedChanges) {
    // Arrange
    IniFile file = LoadSample();
    file.set_value("section1", "param1", "changed");
    file.reload();

    // Act
    const auto value = file.get_value<std::string>("section1", "param1");

    // Assert
    EXPECT_THAT(value, Optional(std::string("value1")));
}

TEST_F(IniFileTest, ReloadShouldReturnFalseWhenNothingWasLoaded) {
    // Arrange
    IniFile file;

    // Act
    const bool reloaded = file.reload();

    // Assert
    EXPECT_FALSE(reloaded);
}

TEST_F(IniFileTest, ReloadShouldReturnFalseWhenFileWasDeleted) {
    // Arrange
    IniFile file = LoadSample();
    std::filesystem::remove(directory_.PathOf("sample.ini"));

    // Act
    const bool reloaded = file.reload();

    // Assert
    EXPECT_FALSE(reloaded);
}

// ----------------------------------------------------------------
// load_from_string

TEST_F(IniFileTest, LoadFromStringShouldParseTextWhenTextIsValid) {
    // Arrange
    IniFile file;

    // Act
    file.load_from_string("[s]\na=1\n");

    // Assert
    EXPECT_THAT(file.get_value<int>("s", "a"), Optional(1));
}

TEST_F(IniFileTest, LoadFromStringShouldMarkObjectLoaded) {
    // Arrange
    IniFile file;

    // Act
    file.load_from_string("a=1\n");

    // Assert
    EXPECT_TRUE(file.is_loaded());
}

TEST_F(IniFileTest, LoadFromStringShouldDetachFromFileWhenFileWasLoadedBefore) {
    // Arrange
    IniFile file = LoadSample();
    file.load_from_string("a=1\n");

    // Act
    const bool saved = file.save();

    // Assert
    EXPECT_FALSE(saved);
}

TEST_F(IniFileTest,
       LoadFromStringShouldReportSkippedLinesWhenTextHasBrokenLines) {
    // Arrange
    IniFile file;

    // Act
    file.load_from_string("broken\n");

    // Assert
    EXPECT_THAT(file.get_parse_issues(),
                ElementsAre(ParseIssue{1, "missing '=' in parameter"}));
}

// ---------------------------------------------------------------- sections and
// parameters

TEST_F(IniFileTest, HasSectionShouldReturnTrueWhenSectionIsInFile) {
    // Arrange
    const IniFile file = LoadSample();

    // Act
    const bool has_section = file.has_section("section1.subsection");

    // Assert
    EXPECT_TRUE(has_section);
}

TEST_F(IniFileTest, HasSectionShouldReturnFalseWhenSectionIsNotInFile) {
    // Arrange
    const IniFile file = LoadSample();

    // Act
    const bool has_section = file.has_section("nonexistent_section");

    // Assert
    EXPECT_FALSE(has_section);
}

TEST_F(IniFileTest, GetSectionsShouldReturnAllSectionNames) {
    // Arrange
    const IniFile file = LoadSample();

    // Act
    const auto sections = file.get_sections();

    // Assert
    EXPECT_THAT(sections, ElementsAre("globals", "section1", "section1.subsection",
                                     "section2"));
}

TEST_F(IniFileTest,
       HasParameterShouldReturnTrueWhenParameterIsOutsideSections) {
    // Arrange
    const IniFile file = LoadSample();

    // Act
    const bool has_parameter = file.has_parameter("globals", "global.param2");

    // Assert
    EXPECT_TRUE(has_parameter);
}

TEST_F(IniFileTest, HasParameterShouldReturnTrueWhenParameterIsInSection) {
    // Arrange
    const IniFile file = LoadSample();

    // Act
    const bool has_parameter =
        file.has_parameter("section1.subsection", "nested.param");

    // Assert
    EXPECT_TRUE(has_parameter);
}

TEST_F(IniFileTest, HasParameterShouldReturnFalseWhenParameterIsNotInFile) {
    // Arrange
    const IniFile file = LoadSample();

    // Act
    const bool has_parameter = file.has_parameter("", "nonexistent.param");

    // Assert
    EXPECT_FALSE(has_parameter);
}

TEST_F(IniFileTest, GetParametersShouldReturnNamesOfSectionParameters) {
    // Arrange
    const IniFile file = LoadSample();

    // Act
    const auto names = file.get_parameters("section1");

    // Assert
    EXPECT_THAT(names, ElementsAre("param1", "param2", "param3"));
}

TEST_F(IniFileTest,
       GetParametersShouldReturnNamesOutsideSectionsWhenSectionIsOmitted) {
    // Arrange
    IniFile file;
    file.set_value("", "g", "1");

    // Act
    const auto names = file.get_parameters();

    // Assert
    EXPECT_THAT(names, ElementsAre("g"));
}

TEST_F(IniFileTest, GetSectionParametersShouldReturnNamesWithValues) {
    // Arrange
    const IniFile file = LoadSample();

    // Act
    const auto parameters = file.get_section_parameters("section1");

    // Assert
    EXPECT_THAT(parameters,
                ElementsAre(Pair("param1", "value1"), Pair("param2", "123"),
                            Pair("param3", "true")));
}

TEST_F(IniFileTest,
       GetSectionParametersShouldReturnEmptyMapWhenSectionDoesNotExist) {
    // Arrange
    const IniFile file = LoadSample();

    // Act
    const auto parameters = file.get_section_parameters("nonexistent_section");

    // Assert
    EXPECT_THAT(parameters, IsEmpty());
}

// ---------------------------------------------------------------- get_value

TEST_F(IniFileTest, GetValueShouldReturnStringWhenParameterIsOutsideSections) {
    // Arrange
    const IniFile file = LoadSample();

    // Act
    const auto value = file.get_value<std::string>("globals", "global_param1");

    // Assert
    EXPECT_THAT(value, Optional(std::string("global_value1")));
}

TEST_F(IniFileTest,
       GetValueShouldReturnIntegerWhenParameterHoldsDecimalNumber) {
    // Arrange
    const IniFile file = LoadSample();

    // Act
    const auto value = file.get_value<int>("globals", "global.param2");

    // Assert
    EXPECT_THAT(value, Optional(42));
}

TEST_F(IniFileTest, GetValueShouldReturnBooleanWhenParameterHoldsBooleanWord) {
    // Arrange
    const IniFile file = LoadSample();

    // Act
    const auto value = file.get_value<bool>("section1", "param3");

    // Assert
    EXPECT_THAT(value, Optional(true));
}

TEST_F(IniFileTest, GetValueShouldReturnFloatWhenParameterHoldsFraction) {
    // Arrange
    const IniFile file = LoadSample();

    // Act
    const auto value = file.get_value<float>("section2", "float_value");

    // Assert
    EXPECT_THAT(value, Optional(FloatEq(3.14F)));
}

TEST_F(IniFileTest, GetValueShouldReturnDoubleWhenParameterHoldsFraction) {
    // Arrange
    const IniFile file = LoadSample();

    // Act
    const auto value = file.get_value<double>("section2", "double_value");

    // Assert
    EXPECT_THAT(value, Optional(DoubleEq(2.71828)));
}

TEST_F(IniFileTest,
       GetValueShouldReturnEnumeratorWhenParameterHoldsEnumNumber) {
    // Arrange
    IniFile file;
    file.set_value("", "mode", Mode::Safe);

    // Act
    const auto value = file.get_value<Mode>("", "mode");

    // Assert
    EXPECT_EQ(value, Mode::Safe);
}

TEST_F(IniFileTest, GetValueShouldReturnNulloptWhenSectionDoesNotExist) {
    // Arrange
    const IniFile file = LoadSample();

    // Act
    const auto value = file.get_value<std::string>("nonexistent", "parameter");

    // Assert
    EXPECT_EQ(value, std::nullopt);
}

TEST_F(IniFileTest, GetValueShouldReturnNulloptWhenParameterDoesNotExist) {
    // Arrange
    const IniFile file = LoadSample();

    // Act
    const auto value = file.get_value<std::string>("section1", "nonexistent");

    // Assert
    EXPECT_EQ(value, std::nullopt);
}

TEST_F(IniFileTest,
       GetValueShouldReturnNulloptWhenTextIsNotValueOfRequestedType) {
    // Arrange
    const IniFile file = LoadSample();

    // Act
    const auto value = file.get_value<int>("section1", "param1");

    // Assert
    EXPECT_EQ(value, std::nullopt);
}

// ---------------------------------------------------------------- set_value

TEST_F(IniFileTest, SetValueShouldStoreStringWhenSectionDoesNotExist) {
    // Arrange
    IniFile file;

    // Act
    file.set_value("new_section", "new_param", "new_value");

    // Assert
    EXPECT_THAT(file.get_value<std::string>("new_section", "new_param"),
                Optional(std::string("new_value")));
}

TEST_F(IniFileTest, SetValueShouldReturnTrueWhenArgumentsAreValid) {
    // Arrange
    IniFile file;

    // Act
    const bool stored = file.set_value("s", "a", 1);

    // Assert
    EXPECT_TRUE(stored);
}

TEST_F(IniFileTest,
       SetValueShouldStoreIntegerOutsideSectionsWhenSectionIsEmpty) {
    // Arrange
    IniFile file;

    // Act
    file.set_value("", "integer_value", 100);

    // Assert
    EXPECT_THAT(file.get_value<int>("", "integer_value"), Optional(100));
}

TEST_F(IniFileTest, SetValueShouldStoreBooleanAsWordWhenValueIsBoolean) {
    // Arrange
    IniFile file;

    // Act
    file.set_value("s", "flag", true);

    // Assert
    EXPECT_THAT(file.get_value<std::string>("s", "flag"),
                Optional(std::string("true")));
}

TEST_F(IniFileTest, SetValueShouldStoreShortestTextWhenValueIsDouble) {
    // Arrange
    IniFile file;

    // Act
    file.set_value("s", "timeout", 30.5);

    // Assert
    EXPECT_THAT(file.get_value<std::string>("s", "timeout"),
                Optional(std::string("30.5")));
}

TEST_F(IniFileTest, SetValueShouldReplaceValueWhenParameterExists) {
    // Arrange
    IniFile file = LoadSample();

    // Act
    file.set_value("section1", "param1", "replaced");

    // Assert
    EXPECT_THAT(file.get_value<std::string>("section1", "param1"),
                Optional(std::string("replaced")));
}

TEST_F(IniFileTest, SetValueShouldReturnFalseWhenValueContainsLineBreak) {
    // Arrange
    IniFile file;

    // Act
    const bool stored = file.set_value("s", "a", "line1\nline2");

    // Assert
    EXPECT_FALSE(stored);
}

TEST_F(IniFileTest, SetValueShouldNotStoreParameterWhenNameIsInvalid) {
    // Arrange
    IniFile file;
    file.set_value("s", "a=b", "v");

    // Act
    const bool has_section = file.has_section("s");

    // Assert
    EXPECT_FALSE(has_section);
}

// ---------------------------------------------------------------- remove /
// clear

TEST_F(IniFileTest, RemoveParameterShouldDeleteParameterWhenParameterExists) {
    // Arrange
    IniFile file = LoadSample();

    // Act
    file.remove_parameter("section1", "param1");

    // Assert
    EXPECT_FALSE(file.has_parameter("section1", "param1"));
}

TEST_F(IniFileTest, RemoveSectionShouldDeleteSectionWhenSectionExists) {
    // Arrange
    IniFile file = LoadSample();

    // Act
    file.remove_section("section1");

    // Assert
    EXPECT_FALSE(file.has_section("section1"));
}

TEST_F(IniFileTest, ClearShouldRemoveAllSections) {
    // Arrange
    IniFile file = LoadSample();

    // Act
    file.clear();

    // Assert
    EXPECT_THAT(file.get_sections(), IsEmpty());
}

TEST_F(IniFileTest, ClearShouldResetLoadedFlag) {
    // Arrange
    IniFile file = LoadSample();

    // Act
    file.clear();

    // Assert
    EXPECT_FALSE(file.is_loaded());
}

TEST_F(IniFileTest, ClearShouldForgetFileName) {
    // Arrange
    IniFile file = LoadSample();

    // Act
    file.clear();

    // Assert
    EXPECT_TRUE(file.get_filename().empty());
}

TEST_F(IniFileTest, ClearShouldDropParseIssues) {
    // Arrange
    IniFile file;
    file.load_from_string("broken\n");

    // Act
    file.clear();

    // Assert
    EXPECT_THAT(file.get_parse_issues(), IsEmpty());
}

// ---------------------------------------------------------------- save

TEST_F(IniFileTest, SaveShouldReturnTrueWhenFileNameIsGiven) {
    // Arrange
    IniFile file;
    file.set_value("s", "a", 1);

    // Act
    const bool saved = file.save(directory_.PathOf("out.ini"));

    // Assert
    EXPECT_TRUE(saved);
}

TEST_F(IniFileTest, SaveShouldWriteTextThatLoadsBackWithSameContent) {
    // Arrange
    IniFile original = LoadSample();
    const auto path = directory_.PathOf("out.ini");
    original.save(path);

    // Act
    const IniFile restored(path);

    // Assert
    EXPECT_EQ(restored.to_string(), original.to_string());
}

TEST_F(IniFileTest, SaveShouldWriteToLoadedFileWhenFileNameIsOmitted) {
    // Arrange
    IniFile file = LoadSample();
    file.set_value("section1", "param1", "saved");
    file.save();

    // Act
    const IniFile restored(directory_.PathOf("sample.ini"));

    // Assert
    EXPECT_THAT(restored.get_value<std::string>("section1", "param1"),
                Optional(std::string("saved")));
}

TEST_F(IniFileTest, SaveShouldOverwriteExistingFileWhenTargetExists) {
    // Arrange
    const auto path = directory_.WriteFile("out.ini", "old=content\n");
    IniFile file;
    file.set_value("", "new", "content");
    file.save(path);

    // Act
    const std::string text = directory_.ReadFile("out.ini");

    // Assert
    EXPECT_EQ(text, "new=content\n");
}

TEST_F(IniFileTest,
       SaveShouldReturnFalseWhenFileNameIsOmittedAndNothingWasLoaded) {
    // Arrange
    IniFile file;

    // Act
    const bool saved = file.save();

    // Assert
    EXPECT_FALSE(saved);
}

TEST_F(IniFileTest, SaveShouldReturnFalseWhenDirectoryDoesNotExist) {
    // Arrange
    IniFile file;
    file.set_value("s", "a", 1);

    // Act
    const bool saved = file.save(directory_.PathOf("missing_dir/out.ini"));

    // Assert
    EXPECT_FALSE(saved);
}

TEST_F(IniFileTest, SaveShouldLeaveNoTemporaryFileWhenSaveSucceeds) {
    // Arrange
    IniFile file;
    file.set_value("s", "a", 1);
    file.save(directory_.PathOf("out.ini"));

    // Act
    const bool temporary_exists =
        std::filesystem::exists(directory_.PathOf("out.ini.tmp"));

    // Assert
    EXPECT_FALSE(temporary_exists);
}

TEST_F(IniFileTest, SaveShouldReturnFalseWhenTemporaryFileCannotBeCreated) {
    // Arrange
    std::filesystem::create_directory(directory_.PathOf("out.ini.tmp"));
    IniFile file;
    file.set_value("s", "a", 1);

    // Act
    const bool saved = file.save(directory_.PathOf("out.ini"));

    // Assert
    EXPECT_FALSE(saved);
}

TEST_F(IniFileTest,
       SaveShouldKeepExistingFileWhenTemporaryFileCannotBeCreated) {
    // Arrange
    const auto path = directory_.WriteFile("out.ini", "old=content\n");
    std::filesystem::create_directory(directory_.PathOf("out.ini.tmp"));
    IniFile file;
    file.set_value("s", "a", 1);
    file.save(path);

    // Act
    const std::string text = directory_.ReadFile("out.ini");

    // Assert
    EXPECT_EQ(text, "old=content\n");
}

TEST_F(IniFileTest, SaveShouldReturnFalseWhenTargetIsDirectory) {
    // Arrange
    std::filesystem::create_directory(directory_.PathOf("target.ini"));
    IniFile file;
    file.set_value("s", "a", 1);

    // Act
    const bool saved = file.save(directory_.PathOf("target.ini"));

    // Assert
    EXPECT_FALSE(saved);
}

TEST_F(IniFileTest, SaveShouldRemoveTemporaryFileWhenReplacingTargetFails) {
    // Arrange
    std::filesystem::create_directory(directory_.PathOf("target.ini"));
    IniFile file;
    file.set_value("s", "a", 1);
    file.save(directory_.PathOf("target.ini"));

    // Act
    const bool temporary_exists =
        std::filesystem::exists(directory_.PathOf("target.ini.tmp"));

    // Assert
    EXPECT_FALSE(temporary_exists);
}

TEST_F(IniFileTest, SaveShouldWriteNonAsciiTextWhenValuesAreUtf8) {
    // Arrange
    IniFile file;
    file.set_value("раздел", "имя", "значение");
    file.save(directory_.PathOf("out.ini"));

    // Act
    const std::string text = directory_.ReadFile("out.ini");

    // Assert
    EXPECT_EQ(text, "[раздел]\nимя=значение\n");
}

// ---------------------------------------------------------------- to_string

TEST_F(IniFileTest, ToStringShouldReturnTextInIniFormat) {
    // Arrange
    IniFile file;
    file.set_value("s", "a", 1);

    // Act
    const std::string text = file.to_string();

    // Assert
    EXPECT_EQ(text, "[s]\na=1\n");
}

}  // namespace
}  // namespace ini_file
