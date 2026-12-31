#include "config.h"

#include "test/protocol/test_diffie_hellman.h"

#include <string>

#include "protocol/handshake_encryption.h"
#include "utils/diffie_hellman.h"

CPPUNIT_TEST_SUITE_REGISTRATION(test_diffie_hellman);

using torrent::DiffieHellman;
using torrent::HandshakeEncryption;

namespace {

DiffieHellman
make_key() {
  return DiffieHellman(HandshakeEncryption::dh_prime, HandshakeEncryption::dh_prime_length,
                       HandshakeEncryption::dh_generator, HandshakeEncryption::dh_generator_length);
}

std::string
public_key(DiffieHellman& key) {
  std::string buffer(HandshakeEncryption::dh_prime_length, '\0');
  key.store_pub_key(reinterpret_cast<unsigned char*>(buffer.data()), buffer.size());
  return buffer;
}

bool
compute_secret(DiffieHellman& key, const std::string& peer_key) {
  return key.compute_secret(reinterpret_cast<const unsigned char*>(peer_key.data()), peer_key.size());
}

} // namespace

void
test_diffie_hellman::test_shared_secret_matches() {
  for (int i = 0; i < 300; i++) {
    auto local  = make_key();
    auto remote = make_key();

    CPPUNIT_ASSERT(local.is_valid() && remote.is_valid());
    CPPUNIT_ASSERT(compute_secret(local, public_key(remote)));
    CPPUNIT_ASSERT(compute_secret(remote, public_key(local)));

    CPPUNIT_ASSERT_EQUAL(HandshakeEncryption::dh_prime_length, local.size());
    CPPUNIT_ASSERT(local.secret_str() == remote.secret_str());
  }
}

void
test_diffie_hellman::test_public_keys_differ() {
  auto first  = make_key();
  auto second = make_key();

  CPPUNIT_ASSERT(public_key(first) != public_key(second));
}
