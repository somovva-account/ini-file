#include <gtest/gtest.h>
#include "ini_file.hpp"
#include <filesystem>
#include <fstream>

std::string GetCurrentTestFullName() {
    auto test_info = ::testing::UnitTest::GetInstance()->current_test_info();
    return std::string{ test_info->test_case_name() } + "." + test_info->name();
}

class IniFileTest : public ::testing::Test {
protected:
    void SetUp() override {
        inifile_name = GetCurrentTestFullName() + ".ini";
        std::ofstream test_file(inifile_name);
        test_file << test_ini_content;
        test_file.close();
        inifile.load(inifile_name);
    }

    void TearDown() override {
        if (std::filesystem::exists(inifile_name)) {
            std::filesystem::remove(inifile_name);
        }
    }

    std::string inifile_name;
    ini_file::IniFile inifile;

private:
    const std::string test_ini_content = R"(
# Global parameters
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

};

TEST_F(IniFileTest, IniFileSuccessfullyLoadsWhenGivenValidFileName) {
    // Arrange

    // Act
    bool result = inifile.load(inifile_name);

    // Assert
    EXPECT_TRUE(result);
}

TEST_F(IniFileTest, IniFileIsMarkedAsLoadedAfterSuccessfulLoadOperation) {
    // Arrange
    inifile.load(inifile_name);

    // Act
    bool is_loaded = inifile.is_loaded();

    // Assert
    EXPECT_TRUE(is_loaded);
}

TEST_F(IniFileTest, IniFileFailsToLoadWhenGivenNonExistentFileName) {
    // Arrange

    // Act
    bool result = inifile.load("nonexistent_file.ini");

    // Assert
    EXPECT_FALSE(result);
}

TEST_F(IniFileTest, IniFileIsNotMarkedAsLoadedAfterFailedLoadOperation) {
    // Arrange
    inifile.load("nonexistent_file.ini");

    // Act
    bool is_loaded = inifile.is_loaded();

    // Assert
    EXPECT_FALSE(is_loaded);
}

TEST_F(IniFileTest, IniFileCorrectlyIdentifiesExistingSectionsInLoadedFile) {
    // Arrange

    // Act
    bool has_section1 = inifile.has_section("section1");
    bool has_subsection = inifile.has_section("section1.subsection");
    bool has_section2 = inifile.has_section("section2");

    // Assert
    EXPECT_TRUE(has_section1);
    EXPECT_TRUE(has_subsection);
    EXPECT_TRUE(has_section2);
}

TEST_F(IniFileTest, IniFileCorrectlyIdentifiesNonExistingSectionsInLoadedFile) {
    // Arrange

    // Act
    bool has_nonexistent_section = inifile.has_section("nonexistent_section");

    // Assert
    EXPECT_FALSE(has_nonexistent_section);
}

TEST_F(IniFileTest, IniFileReturnsAllSectionNamesFromLoadedFile) {
    // Arrange

    // Act
    auto sections = inifile.get_sections();

    // Assert
    EXPECT_EQ(sections.size(), 3);
}

TEST_F(IniFileTest, IniFileCorrectlyIdentifiesExistingGlobalParametersInLoadedFile) {
    // Arrange

    // Act
    bool has_global_param1 = inifile.has_parameter("", "global_param1");
    bool has_global_param2 = inifile.has_parameter("", "global.param2");

    // Assert
    EXPECT_TRUE(has_global_param1);
    EXPECT_TRUE(has_global_param2);
}

TEST_F(IniFileTest, IniFileCorrectlyIdentifiesExistingSectionParametersInLoadedFile) {
    // Arrange

    // Act
    bool has_section_param1 = inifile.has_parameter("section1", "param1");
    bool has_nested_param = inifile.has_parameter("section1.subsection", "nested.param");

    // Assert
    EXPECT_TRUE(has_section_param1);
    EXPECT_TRUE(has_nested_param);
}

TEST_F(IniFileTest, IniFileCorrectlyIdentifiesNonExistingParametersInLoadedFile) {
    // Arrange

    // Act
    bool has_nonexistent_param = inifile.has_parameter("", "nonexistent.param");

    // Assert
    EXPECT_FALSE(has_nonexistent_param);
}

TEST_F(IniFileTest, IniFileReturnsCorrectStringValueForExistingGlobalParameter) {
    // Arrange

    // Act
    auto value = inifile.get_value<std::string>("", "global_param1");

    // Assert
    ASSERT_TRUE(value.has_value());
    EXPECT_EQ(value.value(), "global_value1");
}

TEST_F(IniFileTest, IniFileReturnsCorrectIntegerValueForExistingGlobalParameter) {
    // Arrange

    // Act
    auto value = inifile.get_value<int>("", "global.param2");

    // Assert
    ASSERT_TRUE(value.has_value());
    EXPECT_EQ(value.value(), 42);
}

TEST_F(IniFileTest, IniFileReturnsCorrectBooleanValueForExistingSectionParameter) {
    // Arrange

    // Act
    auto value = inifile.get_value<bool>("section1", "param3");

    // Assert
    ASSERT_TRUE(value.has_value());
    EXPECT_TRUE(value.value());
}

TEST_F(IniFileTest, IniFileReturnsCorrectFloatValueForExistingSectionParameter) {
    // Arrange

    // Act
    auto value = inifile.get_value<float>("section2", "float_value");

    // Assert
    ASSERT_TRUE(value.has_value());
    EXPECT_FLOAT_EQ(value.value(), 3.14f);
}

TEST_F(IniFileTest, IniFileReturnsCorrectDoubleValueForExistingSectionParameter) {
    // Arrange

    // Act
    auto value = inifile.get_value<double>("section2", "double_value");

    // Assert
    ASSERT_TRUE(value.has_value());
    EXPECT_DOUBLE_EQ(value.value(), 2.71828);
}

TEST_F(IniFileTest, IniFileReturnsNulloptForNonExistingParameterWhenRequestingValue) {
    // Arrange

    // Act
    auto value = inifile.get_value<std::string>("nonexistent", "parameter");

    // Assert
    EXPECT_FALSE(value.has_value());
}

TEST_F(IniFileTest, IniFileSuccessfullySetsNewStringValueUsingKey) {
    // Arrange

    // Act
    bool result = inifile.set_value("new_section", "new_param", "new_value");
    auto retrieved_value = inifile.get_value<std::string>("new_section", "new_param");

    // Assert
    EXPECT_TRUE(result);
    ASSERT_TRUE(retrieved_value.has_value());
    EXPECT_EQ(retrieved_value.value(), "new_value");
}

TEST_F(IniFileTest, IniFileSuccessfullySetsNewIntegerValueUsingKey) {
    // Arrange

    // Act
    bool result = inifile.set_value("", "integer_value", 100);
    auto retrieved_value = inifile.get_value<int>("", "integer_value");

    // Assert
    EXPECT_TRUE(result);
    ASSERT_TRUE(retrieved_value.has_value());
    EXPECT_EQ(retrieved_value.value(), 100);
}

TEST_F(IniFileTest, IniFileSuccessfullySavesConfigurationToFileWhenGivenValidFileName) {
    // Arrange
    inifile.set_value("", "global_param", "global_value");
    inifile.set_value("section1", "param1", "value1");

    // Act
    bool save_result = inifile.save("saved_config.ini");

    // Assert
    EXPECT_TRUE(save_result);

    // Cleanup
    std::filesystem::remove("saved_config.ini");
}

TEST_F(IniFileTest, IniFileSuccessfullyReloadsConfigurationFromFileWhenFileHasBeenModified) {
    // Arrange

    // Act - modify file
    std::ostringstream content;
    content << std::ifstream(inifile_name).rdbuf();

    std::ofstream(inifile_name, std::ios::trunc) << "new_param = new_value\n" << content.str();

    bool reload_result = inifile.reload();
    bool has_new_param = inifile.has_parameter("", "new_param");

    // Assert
    EXPECT_TRUE(reload_result);
    EXPECT_TRUE(has_new_param);
}

TEST_F(IniFileTest, IniFileCorrectlyHandlesEnumClassValuesThroughIntegerConversion) {
    // Arrange
    enum class TestEnum { VALUE1 = 1, VALUE2 = 2 };

    // Act
    inifile.set_value("", "enum_value", static_cast<int>(TestEnum::VALUE2));
    auto value = inifile.get_value<TestEnum>("", "enum_value");

    // Assert
    ASSERT_TRUE(value.has_value());
    EXPECT_EQ(value.value(), TestEnum::VALUE2);
}

TEST_F(IniFileTest, IniFileCorrectlyParsesComplexNestedKeysWithMultipleDotSeparators) {
    // Arrange

    // Act
    auto value = inifile.get_value<std::string>("section1.subsection", "nested.param");

    // Assert
    ASSERT_TRUE(value.has_value());
    EXPECT_EQ(value.value(), "nested_value");
}

TEST_F(IniFileTest, IniFileReturnsAllParametersFromSpecificSectionWhenRequested) {
    // Arrange

    // Act
    auto parameters = inifile.get_section_parameters("section1");

    // Assert
    EXPECT_EQ(parameters.size(), 3);
    EXPECT_EQ(parameters["param1"], "value1");
    EXPECT_EQ(parameters["param2"], "123");
    EXPECT_EQ(parameters["param3"], "true");
}

TEST_F(IniFileTest, IniFileReturnsEmptyMapWhenRequestingParametersFromNonExistingSection) {
    // Arrange

    // Act
    auto parameters = inifile.get_section_parameters("nonexistent_section");

    // Assert
    EXPECT_TRUE(parameters.empty());
}

TEST_F(IniFileTest, IniFileSuccessfullyClearsAllDataWhenClearMethodIsCalled) {
    // Arrange

    // Act
    inifile.clear();
    bool is_loaded_after_clear = inifile.is_loaded();
    auto sections_after_clear = inifile.get_sections();

    // Assert
    EXPECT_FALSE(is_loaded_after_clear);
    EXPECT_TRUE(sections_after_clear.empty());
}

TEST_F(IniFileTest, IniFileConstructorWithFileNameAutomaticallyLoadsTheSpecifiedFile) {
    // Arrange & Act

    // Assert
    EXPECT_TRUE(inifile.is_loaded());
    EXPECT_TRUE(inifile.has_section("section1"));
}

int main(int argc, char **argv) {
    ::testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}