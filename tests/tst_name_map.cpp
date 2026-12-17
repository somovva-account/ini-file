#include "ini_file/name_map.h"

#include <gmock/gmock.h>
#include <gtest/gtest.h>

#include <optional>
#include <string>
#include <string_view>
#include <utility>

namespace ini_file {
namespace {

using ::testing::ElementsAre;
using ::testing::IsEmpty;
using ::testing::Optional;
using ::testing::Pair;

std::optional<int> Lookup(const NameMap<int>& map, std::string_view name) {
    const int* value = map.find(name);
    return value == nullptr ? std::nullopt : std::optional<int>(*value);
}

class NameMapTest : public ::testing::Test {
   protected:
    NameMap<int> map_;
};

TEST_F(NameMapTest, FindShouldReturnNullptrWhenNameIsAbsent) {
    // Arrange & Act
    const int* value = std::as_const(map_).find("missing");

    // Assert
    EXPECT_EQ(value, nullptr);
}

TEST_F(NameMapTest, FindShouldReturnValueWhenNameIsPresent) {
    // Arrange
    map_.get_or_add("Name") = 5;

    // Act
    const auto value = Lookup(map_, "Name");

    // Assert
    EXPECT_THAT(value, Optional(5));
}

TEST_F(NameMapTest, FindShouldIgnoreCaseWhenNameDiffersOnlyInAsciiCase) {
    // Arrange
    map_.get_or_add("Name") = 5;

    // Act
    const int* value = std::as_const(map_).find("nAME");

    // Assert
    EXPECT_NE(value, nullptr);
}

TEST_F(NameMapTest, FindShouldDistinguishNamesWhenNamesDifferInNonAsciiCase) {
    // Arrange
    map_.get_or_add("Ключ") = 5;

    // Act
    const int* value = std::as_const(map_).find("ключ");

    // Assert
    EXPECT_EQ(value, nullptr);
}

TEST_F(NameMapTest, FindShouldAllowModificationWhenMapIsNotConst) {
    // Arrange
    map_.get_or_add("a") = 1;

    // Act
    *map_.find("A") = 2;

    // Assert
    EXPECT_THAT(Lookup(map_, "a"), Optional(2));
}

TEST_F(NameMapTest, GetOrAddShouldReturnExistingValueWhenNameDiffersInCase) {
    // Arrange
    map_.get_or_add("Name") = 5;

    // Act
    const int value = map_.get_or_add("NAME");

    // Assert
    EXPECT_EQ(value, 5);
}

TEST_F(NameMapTest, GetOrAddShouldKeepFirstSpellingWhenNameIsAddedAgainInOtherCase) {
    // Arrange
    map_.get_or_add("Name");
    map_.get_or_add("NAME");

    // Act & Assert
    EXPECT_THAT(map_, ElementsAre(Pair("Name", 0)));
}

TEST_F(NameMapTest, GetOrAddShouldCreateDefaultValueWhenNameIsAbsent) {
    // Arrange & Act
    const int value = map_.get_or_add("new");

    // Assert
    EXPECT_EQ(value, 0);
}

TEST_F(NameMapTest, IterationShouldFollowInsertionOrder) {
    // Arrange
    map_.get_or_add("b") = 1;
    map_.get_or_add("c") = 2;
    map_.get_or_add("a") = 3;

    // Act & Assert
    EXPECT_THAT(map_, ElementsAre(Pair("b", 1), Pair("c", 2), Pair("a", 3)));
}

TEST_F(NameMapTest, EraseShouldReturnTrueWhenNameIsPresent) {
    // Arrange
    map_.get_or_add("a");

    // Act
    const bool erased = map_.erase("A");

    // Assert
    EXPECT_TRUE(erased);
}

TEST_F(NameMapTest, EraseShouldReturnFalseWhenNameIsAbsent) {
    // Arrange & Act
    const bool erased = map_.erase("a");

    // Assert
    EXPECT_FALSE(erased);
}

TEST_F(NameMapTest, EraseShouldKeepOrderAndLookupOfOtherEntries) {
    // Arrange
    map_.get_or_add("a") = 1;
    map_.get_or_add("b") = 2;
    map_.get_or_add("c") = 3;
    map_.erase("a");

    // Act
    const auto value = Lookup(map_, "c");

    // Assert
    EXPECT_THAT(value, Optional(3));
}

TEST_F(NameMapTest, EraseShouldRemoveEntryFromIteration) {
    // Arrange
    map_.get_or_add("a") = 1;
    map_.get_or_add("b") = 2;

    // Act
    map_.erase("a");

    // Assert
    EXPECT_THAT(map_, ElementsAre(Pair("b", 2)));
}

TEST_F(NameMapTest, ClearShouldMakeMapEmpty) {
    // Arrange
    map_.get_or_add("a");

    // Act
    map_.clear();

    // Assert
    EXPECT_THAT(map_, IsEmpty());
}

TEST_F(NameMapTest, SizeShouldCountEntriesWithoutDuplicatesInOtherCase) {
    // Arrange
    map_.get_or_add("a");
    map_.get_or_add("A");
    map_.get_or_add("b");

    // Act
    const auto size = map_.size();

    // Assert
    EXPECT_EQ(size, 2U);
}

TEST_F(NameMapTest, EqualityShouldHoldWhenMapsHaveSameEntriesInDifferentOrder) {
    // Arrange
    NameMap<int> other;
    map_.get_or_add("a") = 1;
    map_.get_or_add("b") = 2;
    other.get_or_add("b") = 2;
    other.get_or_add("a") = 1;

    // Act
    const bool equal = map_ == other;

    // Assert
    EXPECT_TRUE(equal);
}

TEST_F(NameMapTest, EqualityShouldHoldWhenNamesDifferOnlyInCase) {
    // Arrange
    NameMap<int> other;
    map_.get_or_add("a") = 1;
    other.get_or_add("A") = 1;

    // Act
    const bool equal = map_ == other;

    // Assert
    EXPECT_TRUE(equal);
}

TEST_F(NameMapTest, EqualityShouldNotHoldWhenValuesDiffer) {
    // Arrange
    NameMap<int> other;
    map_.get_or_add("a") = 1;
    other.get_or_add("a") = 2;

    // Act
    const bool equal = map_ == other;

    // Assert
    EXPECT_FALSE(equal);
}

TEST_F(NameMapTest, EqualityShouldNotHoldWhenSizesDiffer) {
    // Arrange
    NameMap<int> other;
    map_.get_or_add("a") = 1;

    // Act
    const bool equal = map_ == other;

    // Assert
    EXPECT_FALSE(equal);
}

TEST_F(NameMapTest, EqualityShouldNotHoldWhenNamesDiffer) {
    // Arrange
    NameMap<int> other;
    map_.get_or_add("a") = 1;
    other.get_or_add("b") = 1;

    // Act
    const bool equal = map_ == other;

    // Assert
    EXPECT_FALSE(equal);
}

}  // namespace
}  // namespace ini_file
