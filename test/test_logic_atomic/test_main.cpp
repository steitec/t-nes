// Host tests: order of an atomic file write and recovery after a power cut
#include "AtomicWritePlan.h"
#include <unity.h>

void setUp() {}
void tearDown() {}

void test_atomic_order() {
  auto p = atomicWritePlan();
  TEST_ASSERT_EQUAL(4, (int)p.size());
  TEST_ASSERT_EQUAL((int)FsOp::WriteTmp, (int)p[0]);
  TEST_ASSERT_EQUAL((int)FsOp::Fsync, (int)p[1]);
  TEST_ASSERT_EQUAL((int)FsOp::RemoveTarget, (int)p[2]);
  TEST_ASSERT_EQUAL((int)FsOp::RenameTmp, (int)p[3]);
}
void test_recovery() {
  TEST_ASSERT_EQUAL((int)TmpRecovery::DeleteTmp, (int)recoverTmp(true));   // target whole
  TEST_ASSERT_EQUAL((int)TmpRecovery::RenameTmp, (int)recoverTmp(false));  // cut between remove and rename
}

int main(int, char **) {
  UNITY_BEGIN();
  RUN_TEST(test_atomic_order);
  RUN_TEST(test_recovery);
  return UNITY_END();
}
