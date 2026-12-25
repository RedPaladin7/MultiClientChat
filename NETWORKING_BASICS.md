# Networking basics for this project

Read this before building the TCP chat app. You only need these ideas at first; the system calls will make more sense when we use them.

## Finding and connecting to a server

- An **IP address** identifies a machine; a **port** identifies a program on that machine. `127.0.0.1` (or `localhost`) means your own computer. `127.0.0.1:5555` is a useful local test address.
- A **socket** is the operating system's handle for a network connection. On Linux it is a file descriptor (a small integer), like the handles used for files and standard input.
- A server creates a *listening socket* with `socket`, gives it a local address with `bind`, starts accepting connections with `listen`, and gets a **new connected socket for each client** with `accept`. The listening socket itself does not carry chat messages. `setsockopt` with `SO_REUSEADDR` helps the server restart promptly.
- A client uses `getaddrinfo` to turn a host and port into an address, then `socket` and `connect` to reach the server.

## Moving bytes and finding messages

- **TCP is an ordered byte stream.** It preserves byte order while the connection works, but has no message boundaries. Two sends might arrive in one `recv`, or one send might require several `recv` calls.
- `send` may accept only part of the bytes you offer. Keep the rest in an **outgoing buffer** and try again later. A successful `send` means bytes were accepted by your local operating system, not that the other program has displayed them.
- `recv` returns the number of bytes read. `0` means the peer closed its sending side; `-1` means check `errno` for an error. Keep received bytes in an **input buffer** until a full message is available.
- Our **frame** starts with a 4-byte length, then a 1-byte type, then payload bytes. The length counts the type plus payload. For example, a `JOIN` containing `alice` has length 6. The decoder must wait for all 4 length bytes and then all `length` body bytes before producing a frame. It can repeat this process when several frames arrive together.
- The length uses **big-endian (network) byte order**. `htonl` converts a 32-bit host integer before sending; `ntohl` converts it after reading. Reject lengths outside 1–65536 before waiting for a body.

## Handling several clients

- `poll` waits until one or more file descriptors are ready. The server watches its listening socket and connected client sockets; the client watches its socket and keyboard (`stdin`). A ready socket may still transfer fewer bytes than requested.
- **Non-blocking sockets** let the program return to `poll` instead of waiting on one slow peer. If a call fails with `EAGAIN` (or `EWOULDBLOCK`), try again when `poll` says it is ready. `EINTR` means a signal interrupted the call; retry or check whether the server is stopping.
- Every client connection needs its own decoder, outgoing buffer, username, and state. Before `JOIN` succeeds the state is `AwaitingJoin`; afterward it is `Active`. This prevents a client from chatting before it has a valid name.
- On disconnect, close that client's socket and discard any partial frame. `MSG_NOSIGNAL` on `send` prevents a closed peer from terminating the whole program with `SIGPIPE`. In C++, a small **RAII socket wrapper** makes closing automatic when its owner is destroyed.

## First experiment

Start with the plan's simple echo server and test it using `nc localhost 5555`. That experiment sends plain text. Once we add frames, ordinary text from `nc` is no longer a valid chat message; use the chat client or send a correctly encoded frame.
