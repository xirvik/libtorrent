#include "config.h"

#include "test/net/test_poll.h"

#include <algorithm>
#include <chrono>

#include "torrent/system/poll.h"

using namespace std::chrono_literals;

CPPUNIT_TEST_SUITE_NAMED_REGISTRATION(test_poll, "net");

namespace {

std::chrono::microseconds
measure_poll(std::chrono::microseconds timeout) {
  auto start = std::chrono::steady_clock::now();

  torrent::this_thread::poll()->do_poll(timeout);

  return std::chrono::duration_cast<std::chrono::microseconds>(std::chrono::steady_clock::now() - start);
}

} // namespace

void
test_poll::test_sub_millisecond_timeout_blocks() {
  CPPUNIT_ASSERT(measure_poll(1us) >= 1us);
  CPPUNIT_ASSERT(measure_poll(500us) >= 500us);
  CPPUNIT_ASSERT(measure_poll(999us) >= 999us);
}

void
test_poll::test_fractional_timeout_is_not_early() {
  CPPUNIT_ASSERT(measure_poll(2500us) >= 2500us);
}

void
test_poll::test_zero_timeout_returns_immediately() {
  auto fastest = measure_poll(0us);

  for (int i = 0; i < 10; i++)
    fastest = std::min(fastest, measure_poll(0us));

  CPPUNIT_ASSERT(fastest < 500us);
}
