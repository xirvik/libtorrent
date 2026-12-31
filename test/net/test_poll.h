#ifndef LIBTORRENT_TEST_NET_TEST_POLL_H
#define LIBTORRENT_TEST_NET_TEST_POLL_H

#include "helpers/test_main_thread.h"

class test_poll : public TestFixtureWithMainThread {
  CPPUNIT_TEST_SUITE(test_poll);

  CPPUNIT_TEST(test_sub_millisecond_timeout_blocks);
  CPPUNIT_TEST(test_fractional_timeout_is_not_early);
  CPPUNIT_TEST(test_zero_timeout_returns_immediately);

  CPPUNIT_TEST_SUITE_END();

public:
  void test_sub_millisecond_timeout_blocks();
  void test_fractional_timeout_is_not_early();
  void test_zero_timeout_returns_immediately();
};

#endif
