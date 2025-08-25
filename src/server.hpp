#pragma once
#include <netinet/in.h>
#include <sys/poll.h>
#include <sys/socket.h>
#include <unistd.h>

/// Wrapper over socket creation & binding.
struct SockServer {
  int servfd{-1};
  pollfd polls[1];

  SockServer();

  void start(int port);

  bool can_accept();

  int accept();

  ~SockServer() { close(servfd); }
};
