#include "Test.h"

#ifdef PIO_UNIT_TESTING
void setUp() {}
void tearDown() {}
#endif

void testPowerAndColorCycle();
void testDebounceAndTimeout();
void testAdjustments();
void testTiming();
void testStuckButton();
void testSleepAndPixelSupply();

int main() {
#ifdef PIO_UNIT_TESTING
  UNITY_BEGIN();
#endif
  RUN_TEST(testPowerAndColorCycle);
  RUN_TEST(testDebounceAndTimeout);
  RUN_TEST(testAdjustments);
  RUN_TEST(testTiming);
  RUN_TEST(testStuckButton);
  RUN_TEST(testSleepAndPixelSupply);
#ifdef PIO_UNIT_TESTING
  return UNITY_END();
#endif
}
