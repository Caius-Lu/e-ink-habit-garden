#include <unity.h>
#ifdef ARDUINO
#include <Arduino.h>
#endif
#include "habitLogic.h"

void test_first_checkin_starts_streak()
{
  HabitProgress p = {0, 0, 0};
  TEST_ASSERT_TRUE(checkInHabit(p, 20000));
  TEST_ASSERT_EQUAL_UINT32(1, p.total);
  TEST_ASSERT_EQUAL_UINT16(1, p.streak);
  TEST_ASSERT_EQUAL_INT32(20000, p.lastDay);
}

void test_unsynchronized_clock_is_not_a_checkin()
{
  HabitProgress p = {0, 0, 0};
  TEST_ASSERT_FALSE(doneOnDay(p, 0));
  TEST_ASSERT_FALSE(checkInHabit(p, 0));
  TEST_ASSERT_FALSE(checkInHabit(p, -1));
  TEST_ASSERT_EQUAL_UINT32(0, p.total);
  TEST_ASSERT_EQUAL_UINT16(0, p.streak);
  TEST_ASSERT_EQUAL_INT32(0, p.lastDay);
}

void test_clock_rollback_does_not_rewrite_progress()
{
  HabitProgress p = {8, 3, 20000};
  TEST_ASSERT_FALSE(checkInHabit(p, 19999));
  TEST_ASSERT_FALSE(doneOnDay(p, 19999));
  TEST_ASSERT_TRUE(doneOnDay(p, 20000));
  TEST_ASSERT_EQUAL_UINT32(8, p.total);
  TEST_ASSERT_EQUAL_UINT16(3, p.streak);
  TEST_ASSERT_TRUE(checkInHabit(p, 20001));
  TEST_ASSERT_EQUAL_UINT16(4, p.streak);
}

void test_duplicate_checkin_is_ignored()
{
  HabitProgress p = {8, 3, 20000};
  TEST_ASSERT_FALSE(checkInHabit(p, 20000));
  TEST_ASSERT_EQUAL_UINT32(8, p.total);
  TEST_ASSERT_EQUAL_UINT16(3, p.streak);
}

void test_consecutive_day_extends_streak()
{
  HabitProgress p = {8, 3, 20000};
  TEST_ASSERT_TRUE(checkInHabit(p, 20001));
  TEST_ASSERT_EQUAL_UINT16(4, p.streak);
}

void test_gap_restarts_streak()
{
  HabitProgress p = {8, 9, 20000};
  TEST_ASSERT_TRUE(checkInHabit(p, 20003));
  TEST_ASSERT_EQUAL_UINT16(1, p.streak);
}

void test_plant_stage_is_bounded()
{
  const uint32_t thresholds[] = {2, 6, 15, 30, 60};
  TEST_ASSERT_EQUAL_UINT8(0, plantStage(0));
  for (uint8_t i = 0; i < sizeof(thresholds) / sizeof(thresholds[0]); ++i)
  {
    TEST_ASSERT_EQUAL_UINT8(i, plantStage(thresholds[i] - 1));
    TEST_ASSERT_EQUAL_UINT8(i + 1, plantStage(thresholds[i]));
  }
  TEST_ASSERT_EQUAL_UINT8(5, plantStage(UINT32_MAX));
}

int runTests()
{
  UNITY_BEGIN();
  RUN_TEST(test_first_checkin_starts_streak);
  RUN_TEST(test_unsynchronized_clock_is_not_a_checkin);
  RUN_TEST(test_clock_rollback_does_not_rewrite_progress);
  RUN_TEST(test_duplicate_checkin_is_ignored);
  RUN_TEST(test_consecutive_day_extends_streak);
  RUN_TEST(test_gap_restarts_streak);
  RUN_TEST(test_plant_stage_is_bounded);
  return UNITY_END();
}

#ifdef ARDUINO
void setup() { delay(2000); runTests(); }
void loop() {}
#else
int main() { return runTests(); }
#endif
