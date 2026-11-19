#define __STDC_FORMAT_MACROS

#include <arpa/inet.h>
#include <cerrno>
#include <cstring>

#include <netinet/in.h>
#include <sys/socket.h>
#include <unistd.h>

#include "globals.h"
#include "manager.h"
#include "net/listen.h"
#include "torrent/connection_manager.h"
#include "torrent/exceptions.h"
#include "torrent/poll.h"
#include "torrent/utils/error_number.h"
#include "torrent/utils/log.h"
#include "torrent/utils/socket_address.h"

namespace torrent {

namespace {

// Linux passes errors already pending on the new connection to accept(), and
// a firewall rule refusing it gives EPERM: the connection is gone, the
// listening socket is fine.
bool
accept_error_is_connection(int error) {
  switch (error) {
    case ECONNABORTED:
    case EINTR:
    case EPERM:
    case EPROTO:
    case ENOPROTOOPT:
    case EOPNOTSUPP:
    case ENETDOWN:
    case ENETUNREACH:
    case EHOSTDOWN:
    case EHOSTUNREACH:
#ifdef ENONET
    case ENONET:
#endif
      return true;
    default:
      return false;
  }
}

// Out of file descriptors or memory: the connection stays queued and the
// socket stays readable.
bool
accept_error_is_resource(int error) {
  return error == EMFILE || error == ENFILE || error == ENOBUFS ||
         error == ENOMEM;
}

} // namespace

Listen::Listen() {
  m_resume_accept.slot() = [this] { resume_accept(); };
}

bool
Listen::open(uint16_t                     first,
             uint16_t                     last,
             int                          backlog,
             const utils::socket_address* bindAddress) {
  close();

  if (first == 0 || first > last)
    throw input_error("Tried to open listening port with an invalid range.");

  if (bindAddress->family() != 0 &&
      bindAddress->family() != utils::socket_address::af_inet &&
      bindAddress->family() != utils::socket_address::af_inet6)
    throw input_error(
      "Listening socket must be bound to an inet or inet6 address.");

  if (!get_fd().open_stream() || !get_fd().set_nonblock() ||
      !get_fd().set_reuse_address(true))
    throw resource_error("Could not allocate socket for listening.");

  utils::socket_address sa;

  // TODO: Temporary until we refactor:
  if (bindAddress->family() == 0) {
    if (m_ipv6_socket)
      sa.sa_inet6()->clear();
    else
      sa.sa_inet()->clear();
  } else {
    sa.copy(*bindAddress, bindAddress->length());
  }

  do {
    sa.set_port(first);

    if (get_fd().bind(sa) && get_fd().listen(backlog)) {
      m_port = first;

      manager->connection_manager()->inc_socket_count();

      manager->poll()->open(this);
      manager->poll()->insert_read(this);
      manager->poll()->insert_error(this);

      lt_log_print(LOG_CONNECTION_LISTEN,
                   "listen port %" PRIu16 " opened with backlog set to %i",
                   m_port,
                   backlog);

      return true;
    }
  } while (first++ < last);

  // This needs to be done if local_error is thrown too...
  get_fd().close();
  get_fd().clear();

  lt_log_print(LOG_CONNECTION_LISTEN, "failed to open listen port");

  return false;
}

void
Listen::close() {
  if (!get_fd().is_valid())
    return;

  priority_queue_erase(&taskScheduler, &m_resume_accept);

  manager->poll()->remove_read(this);
  manager->poll()->remove_error(this);
  manager->poll()->close(this);

  manager->connection_manager()->dec_socket_count();

  get_fd().close();
  get_fd().clear();

  m_port = 0;
}

void
Listen::event_read() {
  utils::socket_address sa;
  SocketFd              fd;

  while (true) {
    fd = get_fd().accept(&sa);

    if (fd.is_valid()) {
      m_slot_accepted(fd, sa);
      continue;
    }

    if (accept_error_is_connection(errno))
      continue;

    if (accept_error_is_resource(errno)) {
      // Stop reading the socket for a while, else the queued connection
      // makes it readable again at once.
      lt_log_print(LOG_CONNECTION_LISTEN,
                   "listen port %" PRIu64 " paused for a second: accept: %s",
                   m_port,
                   std::strerror(errno));

      manager->poll()->remove_read(this);
      priority_queue_erase(&taskScheduler, &m_resume_accept);
      priority_queue_insert(
        &taskScheduler,
        &m_resume_accept,
        (cachedTime + utils::timer::from_seconds(1)).round_seconds());
    }

    return;
  }
}

void
Listen::resume_accept() {
  if (get_fd().is_valid())
    manager->poll()->insert_read(this);
}


void
Listen::event_write() {
  throw internal_error("Listener does not support write().");
}

void
Listen::event_error() {
  int error = get_fd().get_error();

  if (error != 0)
    throw internal_error(
      "Listener port received an error event: " +
      utils::error_number(static_cast<std::errc>(error)).message());
}

} // namespace torrent
