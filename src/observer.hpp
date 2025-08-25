#pragma once
#include <functional>
#include <string>

struct Observer {
  using ListenerFn = std::function<void(const std::string &)>;

  bool is_active{true};
  ListenerFn on_event;

  Observer(ListenerFn ev) : on_event(ev) {}
};

struct EventManager {
  std::unordered_map<std::string, std::vector<Observer *>> observers{};

  void listen(const std::string &what, Observer *who);

  void emit(const std::string &what, const std::string &data);

  void cleanup();
};

std::string message(std::string uname, std::string &&contents);
