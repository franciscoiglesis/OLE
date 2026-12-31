#include "Test.h"

#ifdef PIO_UNIT_TESTING
void setUp() {}
void tearDown() {}
#endif

void testPowerAndColorCycle();
void testDebounceAndTimeout();
void testAdjustments();
void testSpeedSweep();
void testAnimationRate();
void testTiming();
void testStuckButton();
void testSleepAndPixelSupply();
void testVoltageLimit();

int main() {
#ifdef PIO_UNIT_TESTING
  UNITY_BEGIN();
#endif
  RUN_TEST(testPowerAndColorCycle);
  RUN_TEST(testDebounceAndTimeout);
  RUN_TEST(testAdjustments);
  RUN_TEST(testSpeedSweep);
  RUN_TEST(testAnimationRate);
  RUN_TEST(testTiming);
  RUN_TEST(testStuckButton);
  RUN_TEST(testSleepAndPixelSupply);
  RUN_TEST(testVoltageLimit);
#ifdef PIO_UNIT_TESTING
  return UNITY_END();
#endif
}
