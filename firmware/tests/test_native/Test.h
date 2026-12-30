#pragma once

#ifdef NDEBUG
#error "The host tests require assertions."
#endif

#ifdef PIO_UNIT_TESTING
#include <unity.h>
#define CHECK(expression) TEST_ASSERT_MESSAGE((expression), __FILE__ " " #expression)
#else
#include <cassert>
#include <cstdio>
#define CHECK(expression) assert(expression)
#define RUN_TEST(test) do { test(); std::puts(#test " passed"); } while (false)
#endif
