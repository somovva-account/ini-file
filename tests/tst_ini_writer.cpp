#include "ini_file/ini_writer.h"

#include <gtest/gtest.h>

#include <sstream>
#include <string>

#include "ini_file/ini_parser.h"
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

TEST(IniWriter, WriteShouldPreserveOrderOfAdditionWhenDocumentHasSections) {
    // Arrange
    IniDocument document;
    document.set_value("b", "x", "1");
    document.set_value("a", "y", "2");

    // Act
    const std::string text = to_ini_text(document);

    // Assert
    EXPECT_EQ(text, "[b]\nx=1\n\n[a]\ny=2\n");
}

TEST(IniWriter, WriteShouldQuoteValueWhenValueHasTrailingBlank) {
    // Arrange
    IniDocument document;
    document.set_value("s", "a", "b ; c");

    // Act
    const std::string text = to_ini_text(document);

    // Assert
    EXPECT_EQ(text, "[s]\na=\"b ; c\"\n");
}

TEST(IniWriter, WriteShouldProduceTextThatParsesBackToSameDocument) {
    // Arrange
    IniDocument document;
    document.set_value("net", "url", "http://host/?a=b");
    document.set_value("net", "port", "8080");
    document.add_section("empty");

    // Act
    const ParseResult restored = parse_ini(to_ini_text(document));

    // Assert
    EXPECT_EQ(restored.document, document);
}

TEST(IniWriter, WriteShouldWriteToStreamWhenOutputIsStream) {
    // Arrange
    IniDocument document;
    document.set_value("s", "a", "1");
    std::ostringstream output;

    // Act
    write_ini(document, output);

    // Assert
    EXPECT_EQ(output.str(), "[s]\na=1\n");
}

}  // namespace
}  // namespace ini_file