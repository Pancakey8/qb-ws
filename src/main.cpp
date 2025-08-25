#include "client.hpp"
#include "server.hpp"
#include <csignal>
#include <iostream>
#include <memory>
#include <netinet/in.h>
#include <poll.h>
#include <sys/epoll.h>
#include <sys/socket.h>
#include <unistd.h>

std::string server_password;
static bool is_running = true;
void sigint_handler(int) { is_running = false; }

int main(int argc, char *argv[]) {
  int port = 3004;
  if (argc > 2) {
    server_password = argv[1];
    port = std::stoi(argv[2]);
  } else if (argc == 2) {
    server_password = argv[1];
  } else {
    std::cout << "USAGE: " << argv[0] << " <password> [port=3004]" << std::endl;
    return -1;
  }

  srand(time(NULL));

  SockServer serv{};
  serv.start(port);
  std::cout << "Running on port `" << port << "`." << std::endl;
  std::cout << "Server password: " << server_password << std::endl;
  signal(SIGINT, sigint_handler);

  std::vector<std::unique_ptr<SockClient>> clients{};
  std::vector<pollfd> client_polls{};
  while (is_running) {
    if (serv.can_accept()) {
      int clifd = serv.accept();
      if (clifd == -1) {
        std::cerr << "Failed to accept client" << std::endl;
        return 4;
      }

      SockClient cli{clifd};

      bool have_written{false};
      for (auto it = clients.begin(); it != clients.end(); ++it) {
        if (!(*it)->is_open) {
          *it = std::make_unique<SockClient>(cli);
          have_written = true;
          break;
        }
      }
      if (!have_written)
        clients.push_back(std::make_unique<SockClient>(cli));
      std::cout << "New client (" << cli.fd << ")" << std::endl;
    }

    client_polls.clear();
    client_polls.reserve(clients.size());
    for (auto &cli : clients) {
      if (!cli->is_open)
        continue;
      pollfd pfd{};
      pfd.fd = cli->fd;
      pfd.events = POLLIN;
      client_polls.push_back(pfd);
    }

    if (poll(client_polls.data(), client_polls.size(), 100) > 0) {
      size_t i = 0;
      for (auto &cli : clients) {
        if (!cli->is_open)
          continue;
        if (client_polls[i].revents & POLLIN) {
          cli->on_readable();
        }
        ++i;
      }
    }

    for (auto &cli : clients) {
      if (cli->is_open && cli->is_on_ws && cli->recv_message_buf.size() > 0) {
        cli->ws_send_inbox();
      }
    }

    event_manager.cleanup();
  }

  for (auto &[_, v] : event_manager.observers) {
    for (auto &obv : v) {
      delete obv;
    }
  }

  return 0;
}
