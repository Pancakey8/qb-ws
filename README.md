# QB Websocket chat

Websocket-based chat app written in C++.

![Login Page](./screenshot_login.png)
![Login Page](./screenshot_chat.png)


## Compiling

- Requires OpenSSL for Websocket handshakes.
- Uses Linux-specific headers.

Build with CMake:
```sh
$ cmake -S. -Bbuild
$ cmake --build build
$ ./build/qb-server
```

## Starting the server

```sh
$ qb-server
USAGE: qb-server <password> [port=3004]
```

- Password is mandatory. It serves as a global password to log into the chat server. Your users need to know this password to join your chat.
- Port defaults to 3004. Traditionally you'd choose 80 or 8080.

```sh
$ qb-server 123456 8080
Running on port `8080`
Server password: 123456
```

- You may close the server with an interrupt `Ctrl-C`. This ensures the server is closed properly and the port is freed up right away.

## Todo

- [ ] Split the project into files.
- [ ] Ensure HTTP headers are parsed more securely.
- [ ] Reduce code duplication on HTTP responses.
- [ ] Ensure cookies & form parameters are parsed more securely and uniformly.
- [ ] Make interrupt more graceful.
- [ ] Potentially make use of threads on Websocket connections.
- [ ] Allow emojis to be sent.
