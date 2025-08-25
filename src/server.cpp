#include "server.hpp"
#include <cstdlib>
#include <iostream>
#include <netinet/in.h>
#include <sys/poll.h>
#include <sys/socket.h>
#include <unistd.h>

SockServer::SockServer() {
  if (servfd = socket(AF_INET, SOCK_STREAM, 0); servfd == -1) {
    std::cerr << "Socket creation failed" << std::endl;
    exit(1);
  }

  polls[0].fd = servfd;
  polls[0].events = POLLIN;
}

void SockServer::start(int port) {
  sockaddr_in addr{AF_INET, htons(port), {INADDR_ANY}, {}};
  if (bind(servfd, reinterpret_cast<sockaddr *>(&addr), sizeof(addr)) == -1) {
    std::cerr << "Failed to bind to port " << port << std::endl;
    close(servfd);
    exit(2);
  }

  if (listen(servfd, 20) == -1) {
    std::cerr << "Failed to start listening on port " << port << std::endl;
    close(servfd);
    exit(3);
  }
}

bool SockServer::can_accept() {
  int code = poll(polls, 1, 100);
  if (code > 0)
    return true;
  if (code == 0)
    return false;
  std::cerr << "Error encountered while polling for clients"
            << std::endl; // TODO: Also hit during SIGINT.
  close(servfd);
  exit(4);
}

int SockServer::accept() {
  sockaddr cliaddr;
  socklen_t cliaddr_size;
  return ::accept(servfd, &cliaddr, &cliaddr_size);
}
