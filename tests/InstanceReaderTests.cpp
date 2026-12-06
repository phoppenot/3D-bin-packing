#include <gtest/gtest.h>

#include <stdexcept>
#include <string>

#include "io/InstanceReader.hpp"

#ifndef TEST_DATA_DIR
#error "TEST_DATA_DIR must be defined by CMake"
#endif

namespace {

std::string dataFile(const std::string& filename)
{
    return std::string(TEST_DATA_DIR) + "/" + filename;
}

} // namespace

TEST(InstanceReaderTest, ReadInstanceCorrectly)
{
    const Instance instance = readFile(dataFile("valid_instance.json"));

    EXPECT_DOUBLE_EQ(instance.container.width, 20);
    EXPECT_DOUBLE_EQ(instance.container.depth, 15);
    EXPECT_DOUBLE_EQ(instance.container.height, 12);

    ASSERT_EQ(instance.boxes.size(), 2u);

    const Box& firstBox = instance.boxes[0];
    EXPECT_EQ(firstBox.id, 1);
    EXPECT_DOUBLE_EQ(firstBox.width, 3);
    EXPECT_DOUBLE_EQ(firstBox.depth, 5);
    EXPECT_DOUBLE_EQ(firstBox.height, 7);
    EXPECT_DOUBLE_EQ(firstBox.weight, 10);

    const Box& secondBox = instance.boxes[1];
    EXPECT_EQ(secondBox.id, 2);
    EXPECT_DOUBLE_EQ(secondBox.width, 2);
    EXPECT_DOUBLE_EQ(secondBox.depth, 4);
    EXPECT_DOUBLE_EQ(secondBox.height, 6);
    EXPECT_DOUBLE_EQ(secondBox.weight, 5);
}

TEST(InstanceReaderTest, RejectZeroContainerDimensions)
{
    for (const std::string dimension : {"width", "depth", "height"}) {
        SCOPED_TRACE("Invalid container dimension: " + dimension);
        EXPECT_THROW(
            readFile(dataFile("invalid_container_" + dimension + ".json")),
            std::runtime_error
        );
    }
}

TEST(InstanceReaderTest, RejectNonPositiveBoxDimensions)
{
    for (const std::string dimension : {"width", "depth", "height"}) {
        SCOPED_TRACE("Invalid box dimension: " + dimension);
        EXPECT_THROW(
            readFile(dataFile("invalid_box_" + dimension + ".json")),
            std::runtime_error
        );
    }
}

TEST(InstanceReaderTest, RejectMissingFile)
{
    EXPECT_THROW(
        readFile(dataFile("file_that_does_not_exist.json")),
        std::runtime_error
    );
}

TEST(InstanceReaderTest, RejectMalformedJson)
{
    EXPECT_THROW(
        readFile(dataFile("malformed.json")),
        std::runtime_error
    );
}

TEST(InstanceReaderTest, RejectDuplicateId)
{
    EXPECT_THROW(
        readFile(dataFile("invalid_duplicate_id.json")),
        std::runtime_error
    );
}