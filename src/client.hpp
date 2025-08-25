#pragma once
#include "http.hpp"
#include "observer.hpp"
#include "utils.hpp"
#include <iostream>
#include <openssl/sha.h>
#include <sstream>
#include <string>
#include <unistd.h>
#include <vector>

// TODO: God class!!!

static const std::string ws_magic{"258EAFA5-E914-47DA-95CA-C5AB0DC85B11"};
extern std::string server_password;
static EventManager event_manager{};
static std::unordered_map<std::string, std::string>
    sessions{}; // SID -> Username

/// Socket client handler
struct SockClient {
  int fd;
  bool is_open{true};
  std::vector<std::string> recv_message_buf{}; // Buffer for received messages
  Observer *receive_obv{nullptr};
  SockClient(int fd) : fd(fd) {}

  void respond(std::string code, std::string contents,
               std::string content_type) {
    std::string resp =
        "HTTP/1.1 " + code + "\r\nContent-Type: " + content_type +
        "; charset=UTF-8\r\nConnection: close\r\nContent-Length: " +
        std::to_string(contents.length()) + "\r\n\r\n" + contents;
    write(fd, resp.data(), resp.length());
  }

  std::string payload_buffer{};
  std::string ws_sid{}; // Store SID for WS clients.
  void on_ws() {
    uint8_t head[2]{};
    auto n = read(fd, head, 2);
    if (n <= 0) {
      return close();
    }

    uint8_t fin = head[0] >> 7;
    uint8_t opcode = head[0] & 15;
    uint8_t mask = head[1] >> 7;
    uint64_t payload_len = head[1] & 127;

    if (payload_len == 126) {
      uint8_t exts[2]{};
      if (read(fd, exts, 2) != 2)
        return close();
      payload_len = (exts[0] << 8) | exts[1];
    } else if (payload_len == 127) {
      uint8_t exts[8]{};
      if (read(fd, exts, 8) != 8)
        return close();
      payload_len = 0;
      for (auto i = 0; i < 8; ++i) {
        payload_len = payload_len << 8 | exts[i];
      }
    }

    uint8_t mask_key[4]{};
    if (mask) {
      if (read(fd, mask_key, 4) != 4)
        return close();
    }

    std::string payload{};
    payload.resize(payload_len);
    size_t have_read = 0;
    while (have_read < payload_len) {
      if (size_t r = read(fd, &payload[have_read], payload_len - have_read);
          r > 0) {
        have_read += r;
      } else {
        return close();
      }
    }

    if (mask) {
      for (uint64_t i = 0; i < payload_len; ++i) {
        payload[i] ^= mask_key[i % 4];
      }
    }

    switch (opcode) {
    case 0x1: {
      std::string name_enc = uri_encode(sessions[ws_sid]);
      std::cout << name_enc << std::endl;
      if (fin == 0) {
        payload_buffer += payload;
        // If this is the last of multiple frames
      } else if (payload_buffer.length() > 0) {
        payload_buffer += payload;
        event_manager.emit("message",
                           message(name_enc, std::move(payload_buffer)));
      } else {
        event_manager.emit("message", message(name_enc, std::move(payload)));
      }
    } break;
    case 0x8:
      return close();
    case 0x9:
      uint8_t pong[] = {0x8A, static_cast<uint8_t>(payload_len)};
      write(fd, pong, 2);
      write(fd, payload.data(), payload_len);
      break;
    }
  }

  void ws_send_inbox() {
    for (auto &msg : recv_message_buf) {
      uint8_t head[10];
      size_t head_size = 0;

      head[0] = (1 << 7) | 1; // FIN 1, then 0x1 opcode for text.
      size_t len = msg.length();
      if (len <= 125) {
        head[1] = static_cast<uint8_t>(len);
        head_size = 2;
      } else if (len <= 0xFFFF) { // 16-bit int
        head[1] = 126;
        head[2] = len >> 8;
        head[3] = len & 0xFF;
        head_size = 4;
      } else {
        head[1] = 127;
        for (size_t i = 0; i < 8; ++i) {
          head[9 - i] = (len >> 8 * i) & 0xFF; // LSB -> MSB write order
        }
        head_size = 10;
      }

      write(fd, head, head_size);
      write(fd, msg.data(), msg.size());
    }
    recv_message_buf.clear();
  }

  bool is_on_ws{false};
  std::string raw_headers{};
  void on_readable() {
    if (is_on_ws) {
      on_ws();
      return;
    }

    std::string input;
    input.resize(1024);
    auto size = read(fd, input.data(), input.length());
    if (size > 0) {
      raw_headers.append(input);
    }

    if (raw_headers.find("\r\n\r\n") ==
        std::string::npos) { // Wait for termination
      if (size == 1024) {
        return;
      } else {
        return close(); // Don't hang if not terminating
                        // TODO: Perhaps causes issues
      }
    }

    std::unordered_map<std::string, std::string> headers{};
    std::string method{};
    std::string path{};

    std::string reqline = raw_headers.substr(0, raw_headers.find("\r\n"));
    std::string body = raw_headers.substr(raw_headers.find("\r\n\r\n") + 4);
    auto space1 = reqline.find(" ");
    method = reqline.substr(0, space1);
    auto space2 = reqline.find(" ", space1 + 1);
    path = reqline.substr(space1 + 1, space2 - space1 - 1);
    // Ignoring HTTP version parsing here
    if (space1 == std::string::npos || space2 == std::string::npos) {
      return close();
    }
    std::cout << "Request: " << method << " to " << path << std::endl;

    std::string line;
    std::stringstream ss(raw_headers);

    while (std::getline(ss, line, '\n')) {
      auto delim = line.find(": ");
      if (delim == std::string::npos)
        continue;
      auto hkey = line.substr(0, delim);
      // Skip final \r and delimeter
      auto hval = line.substr(delim + 2, line.length() - delim - 3);
      headers[hkey] = hval;
    }

    std::unordered_map<std::string, std::string> cookies{};
    if (headers.contains("Cookie")) {
      std::stringstream ss(headers["Cookie"]);
      std::string line;
      while (std::getline(ss, line, ';')) {
        size_t eq = line.find('=');
        if (eq == std::string::npos)
          continue;
        std::string key = line.substr(0, eq);
        std::string val = line.substr(eq + 1);
        cookies[key] = val;
        std::cout << key << " " << val << std::endl;
      }
    }

    bool have_session =
        cookies.contains("Session") && sessions.contains(cookies["Session"]);

    if (path == "/login") {
      if (method == "POST") {
        std::unordered_map<std::string, std::string> form_data{};
        std::stringstream ss(body);
        std::string line;
        while (std::getline(ss, line,
                            '&')) { // TODO: Separate parsers, generalize.
          size_t eq = line.find('=');
          if (eq == std::string::npos)
            continue;
          std::string key = line.substr(0, eq);
          std::string val = line.substr(eq + 1);
          size_t nulls = val.find('\0');
          // If no &, we actually get a bunch of extra nulls.
          // TODO: This parsing is bad
          if (nulls != std::string::npos)
            val.erase(nulls);
          form_data[key] = val;
          std::cout << key << " " << val << std::endl;
        }
        if (form_data.contains("password") && form_data.contains("username") &&
            form_data["password"] == server_password) {
          std::string sid{};
          do {
            sid = random_string(16);
          } while (sessions.contains(sid)); // Perhaps collision?
          // for (unsigned char c : form_data["username"]) {
          //   std::cout << std::hex << std::setw(2) << std::setfill('0')
          //             << static_cast<int>(c) << ' ';
          // }
          // std::cout << std::dec << '\n';
          sessions[sid] = uri_decode(form_data["username"]);
          std::cout << "New login `" << sid << "`, welcome " << sessions[sid]
                    << "!" << std::endl;
          std::string resp = "HTTP/1.1 303 See Other\r\nLocation: "
                             "/\r\nConnection: Close\r\nSet-Cookie: Session=" +
                             sid + "\r\n\r\n";
          write(fd, resp.data(), resp.size());
          return close();
        }
      }
      respond("200 OK", read_file("./client/login.html"), "text/html");
      return close();
    }

    if (have_session && method == "GET" && path == "/") {
      respond("200 OK", read_file("./client/index.html"), "text/html");
      return close();
    }

    if (have_session && method == "GET" && path == "/index.css") {
      respond("200 OK", read_file("./client/index.css"), "text/css");
      return close();
    }

    if (method == "GET" && path == "/login.css") {
      respond("200 OK", read_file("./client/login.css"), "text/css");
      return close();
    }

    if (method == "GET" && path == "/global.css") {
      respond("200 OK", read_file("./client/global.css"), "text/css");
      return close();
    }

    if (have_session && method == "GET" && path == "/index.js") {
      respond("200 OK", read_file("./client/index.js"),
              "application/javascript");
      return close();
    }

    if (have_session && method == "GET" && path == "/ws") {
      if (!headers.contains("Sec-WebSocket-Key")) {
        return close();
      }
      std::string concat = headers["Sec-WebSocket-Key"] + ws_magic;
      unsigned char hash[SHA_DIGEST_LENGTH];
      SHA1(reinterpret_cast<unsigned char *>(concat.data()), concat.size(),
           hash);
      std::string b64 = base64_encode(hash, sizeof(hash));
      std::string resp =
          "HTTP/1.1 101 Switching Protocols\r\nUpgrade: "
          "websocket\r\nConnection: Upgrade\r\nSec-WebSocket-Accept: " +
          b64 + "\r\n\r\n";
      write(fd, resp.data(), resp.size());
      is_on_ws = true;
      ws_sid = cookies["Session"];
      receive_obv = new Observer{[&](const std::string &ev) {
        std::cout << ev << std::endl;
        this->recv_message_buf.push_back(ev);
      }}; // Deleted on cleanup()

      event_manager.listen("message", receive_obv);
      return;
    }

    if (path != "/login" && !have_session) {
      std::string resp = "HTTP/1.1 307 Temporary Redirect\r\nLocation: "
                         "/login\r\nConnection: Close\r\n\r\n";
      write(fd, resp.data(), resp.size());
      return close();
    }

    respond("404 Not Found", "Page not found.", "text/plain");
    close();
  }

  void close() {
    std::cout << "Client closing (" << fd << ")" << std::endl;
    ::close(fd);
    is_open = false;
    is_on_ws = false;
    if (receive_obv != nullptr) {
      receive_obv->is_active = false;
    }
  }
};
