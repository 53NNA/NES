#include <gtest/gtest.h>

// Proves that the compiler, Bazel and GoogleTest work together.
TEST(Toolchain, CompilesCpp17) { EXPECT_GE(__cplusplus, 201703L); }
