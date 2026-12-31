#ifndef LIBTORRENT_TEST_PROTOCOL_TEST_DIFFIE_HELLMAN_H
#define LIBTORRENT_TEST_PROTOCOL_TEST_DIFFIE_HELLMAN_H

#include "helpers/test_fixture.h"

class test_diffie_hellman : public test_fixture {
  CPPUNIT_TEST_SUITE(test_diffie_hellman);

  CPPUNIT_TEST(test_shared_secret_matches);
  CPPUNIT_TEST(test_public_keys_differ);

  CPPUNIT_TEST_SUITE_END();

public:
  void test_shared_secret_matches();
  void test_public_keys_differ();
};

#endif
