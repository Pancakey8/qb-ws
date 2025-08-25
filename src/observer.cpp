#include "observer.hpp"
#include <functional>
#include <iostream>
#include <string>

void EventManager::listen(const std::string &what, Observer *who) {
  if (observers.contains(what)) {
    observers[what].push_back(who);
  } else {
    observers[what] = std::vector<Observer *>{who};
  }
}

void EventManager::emit(const std::string &what, const std::string &data) {
  if (!observers.contains(what))
    return;
  for (auto &obv : observers[what]) {
    if (obv->is_active) {
      obv->on_event(data);
    }
  }
}

void EventManager::cleanup() {
  for (auto &[_, v] : observers) {
    for (auto it = v.begin(); it != v.end();) {
      if ((*it)->is_active) {
        ++it;
      } else {
        size_t old = v.size();
        delete (*it);
        it = v.erase(it);
        std::cout << "Listener cleanup: " << old << " -> " << v.size()
                  << std::endl;
      }
    }
  }
}

std::string message(std::string uname, std::string &&contents) {
  return std::to_string(uname.length()) + "|" + uname + std::move(contents);
}
