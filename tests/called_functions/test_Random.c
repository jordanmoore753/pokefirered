#include "test.h"

TEST("gives the upper half of the next number in a fixed sequence")
{
    u32 value = 1103515245u * 0x1234 + 24691;

    gRngValue = 0x1234;
    ASSERT_EQ(Random(), value >> 16);
    ASSERT_EQ(gRngValue, value);
    value = 1103515245u * value + 24691;
    ASSERT_EQ(Random(), value >> 16);
}
