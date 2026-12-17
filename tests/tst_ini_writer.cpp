#include <gtest/gtest.h>

#include <sstream>
#include <string>

#include "ini_file/ini_parser.h"
#include "ini_file/ini_writer.h"
#include "support/printers.h"

namespace ini_file {
namespace {

TEST(IniWriter, WriteShouldProduceNothingWhenDocumentIsEmpty) {
    // Arrange
    const IniDocument document;

    // Act
    const std::string text = to_ini_text(document);

    // Assert
    EXPECT_EQ(text, "");
}

TEST(
    IniWriter,
    WriteShouldProduceNameValueLinesWhenDocumentHasOnlyParametersOutsideSections) {
    // Arrange
    IniDocument document;
    document.set_value("", "b", "2");
    document.set_value("", "a", "1");

    // Act
    const std::string text = to_ini_text(document);

    // Assert
    EXPECT_EQ(text, "a=1\nb=2\n");
}

TEST(IniWriter, WriteShouldProduceSectionHeaderWhenDocumentHasSection) {
    // Arrange
    IniDocument document;
    document.set_value("net", "port", "8080");

    // Act
    const std::string text = to_ini_text(document);

    // Assert
    EXPECT_EQ(text, "[net]\nport=8080\n");
}

TEST(
    IniWriter,
    WriteShouldPutParametersOutsideSectionsFirstAndSeparateBlocksWithBlankLine) {
    // Arrange
    IniDocument document;
    document.set_value("s", "x", "1");
    document.set_value("", "g", "0");

    // Act
    const std::string text = to_ini_text(document);

    // Assert
    EXPECT_EQ(text, "g=0\n\n[s]\nx=1\n");
}

TEST(IniWriter, WriteShouldOrderSectionsByNameWhenSeveralSectionsExist) {
    // Arrange
    IniDocument document;
    document.set_value("b", "x", "1");
    document.set_value("a", "x", "2");

    // Act
    const std::string text = to_ini_text(document);

    // Assert
    EXPECT_EQ(text, "[a]\nx=2\n\n[b]\nx=1\n");
}

TEST(IniWriter, WriteShouldProduceHeaderOnlyWhenSectionIsEmpty) {
    // Arrange
    IniDocument document;
    document.add_section("empty");

    // Act
    const std::string text = to_ini_text(document);

    // Assert
    EXPECT_EQ(text, "[empty]\n");
}

TEST(IniWriter,
     WriteShouldWriteEmptyValueAsNameWithEqualsSignWhenValueIsEmpty) {
    // Arrange
    IniDocument document;
    document.set_value("", "a", "");

    // Act
    const std::string text = to_ini_text(document);

    // Assert
    EXPECT_EQ(text, "a=\n");
}

TEST(IniWriter, WriteShouldWriteToStreamWhenOutputIsStream) {
    // Arrange
    IniDocument document;
    document.set_value("", "a", "1");
    std::ostringstream output;

    // Act
    write_ini(document, output);

    // Assert
    EXPECT_EQ(output.str(), "a=1\n");
}

TEST(IniWriter, WriteShouldProduceTextThatParsesBackToSameDocument) {
    // Arrange
    IniDocument document;
    document.set_value("", "g", "1");
    document.set_value("net", "url", "http://host/?a=b");
    document.set_value("net", "empty", "");
    document.set_value("пустой", "имя", "значение");
    document.add_section("empty_section");

    // Act
    const ParseResult restored = parse_ini(to_ini_text(document));

    // Assert
    EXPECT_EQ(restored.document, document);
}

}  // namespace
}  // namespace ini_file
