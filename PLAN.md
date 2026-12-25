# TCP Chat App: Project Plan

One server, many clients, written in C++17 on Linux (use WSL if you are on Windows).

## 1. Goal and scope

**Must have**
- Several clients connect to one server and pick a unique username.
- A message from one client is broadcast to all the others.
- Messages arrive whole, however TCP splits or merges the bytes.
- Joins, leaves, crashes and bad input are handled without breaking the server.

**Not in version 1:** GUI, encryption, accounts, private messages, chat history.

## 2. Concepts to learn first

| Concept | What you need to understand |
|---|---|
| IP and port | How a client finds the server program |
| Socket | A file descriptor you read from and write to |
| Server calls | `socket`, `setsockopt`, `bind`, `listen`, `accept` |
| Client calls | `socket`, `getaddrinfo`, `connect` |
| Data transfer | `send` and `recv` may move fewer bytes than you asked for |
| Byte order | `htonl` and `ntohl` |
| I/O multiplexing | `poll` waits on many descriptors at once |
| Errors | Return values, `errno`, `EINTR`, `EAGAIN` |

Good references: *Beej's Guide to Network Programming* and the Linux man pages (`man 2 recv`).

**The key idea:** TCP is a stream of bytes, not a sequence of messages. Sending `"hello"` and then `"world"` may be received as `"hellowor"` and then `"ld"`.

## 3. Tools

- `g++` and `cmake` to build
- `nc` (netcat) to act as a fake client or server
- `ss -tlnp` to see which ports are listening
- `gdb` and `-fsanitize=address,undefined` to find bugs
- `git`, with a commit at the end of each milestone

## 4. Protocol

Each message is one **frame**:

```
+------------------+-----------+------------------+
| length (4 bytes) | type (1)  | payload          |
| big-endian       |           | length - 1 bytes |
+------------------+-----------+------------------+
```

`length` counts the type byte plus the payload. It must be between 1 and 65536. Anything else is a protocol error, and the connection is closed.

| Type | Name | Direction | Payload |
|---|---|---|---|
| 1 | JOIN | client to server | username |
| 2 | JOIN_OK | server to client | empty |
| 3 | CHAT | client to server | text |
| 4 | BROADCAST | server to client | `username\ntext` |
| 5 | SYSTEM | server to client | "alice joined", "bob left" |
| 6 | ERROR | server to client | reason |

Rules:
- The first frame from a client must be JOIN.
- Usernames are 1 to 20 letters, digits or `_`, and unique.
- The server decides the sender's name. Clients never send it with CHAT.

**Decoding:** keep a buffer per connection. Append whatever `recv` returns, then extract frames in a loop while the buffer holds a complete one. Leave any partial frame for next time.

## 5. Architecture

Use **one thread with `poll`** in both programs. There are no mutexes or race conditions, and it is manageable for a first project.

**Server loop**
1. `poll` the listening socket and all client sockets.
2. New connection: `accept` it and create a `Connection`.
3. Readable client: `recv`, feed the decoder, handle each complete frame.
4. Writable client: send more of its outgoing buffer.
5. Remove dead connections after the loop, not while iterating over them.

**Client loop:** `poll` both the keyboard (stdin) and the server socket, so you can type while messages arrive.

Each connection holds: the socket, an input decoder, an outgoing buffer, a username and a state (`AwaitingJoin`, `Active`, `Closing`).

## 6. Disconnect handling

| Situation | How you detect it | Action |
|---|---|---|
| Client quits or is killed | `recv` returns 0, or `ECONNRESET` | Remove it, tell the others |
| Sending to a closed peer | `send` fails with `EPIPE` | Same. Pass `MSG_NOSIGNAL` so the process isn't killed by `SIGPIPE` |
| Peer closes mid-frame | EOF with bytes left in the buffer | Discard the partial frame |
| Bad length or type | Decoder or handler check | Send ERROR if possible, close |
| Client reads too slowly | Outgoing buffer passes 1 MiB | Disconnect it |
| Network silently drops | Nothing arrives at all | Version 2: PING/PONG with a timeout |
| Server stops | Client gets EOF | Print a message and exit |
| Ctrl+C on server | `SIGINT` sets a flag | Leave the loop, close all sockets |

`EINTR` means retry (or check the stop flag). `EAGAIN` means try again after the next `poll`. Neither is a disconnect.

## 7. File structure

```
tcp-chat/
├── CMakeLists.txt          # builds server, client, tests
├── README.md               # how to build and run
├── PLAN.md
├── .gitignore
├── include/
│   ├── protocol.hpp        # message types, limits, Frame struct
│   ├── frame_codec.hpp     # encode() and FrameDecoder
│   └── socket.hpp          # RAII wrapper that closes the fd
├── src/
│   ├── common/
│   │   ├── frame_codec.cpp
│   │   └── socket.cpp
│   ├── server/
│   │   ├── main.cpp        # arguments, signals, start server
│   │   ├── server.hpp
│   │   ├── server.cpp      # poll loop, broadcast, removal
│   │   ├── connection.hpp
│   │   └── connection.cpp  # per-client buffers and state
│   └── client/
│       ├── main.cpp        # arguments, start client
│       ├── client.hpp
│       └── client.cpp      # stdin and socket loop
└── tests/
    └── test_frame_codec.cpp
```

`common` holds what both programs share. The codec never touches a socket, so you can test it without a network.

## 8. Milestones

| # | Build | Done when |
|---|---|---|
| 0 | Folders, CMake, empty programs | Everything compiles |
| 1 | Blocking echo server, one client (a single file is fine) | `nc localhost 5555` echoes your text |
| 2 | Matching client | Your two programs talk to each other |
| 3 | `FrameDecoder` and tests; split into the structure above | All codec tests pass |
| 4 | `poll` server with several clients | Three clients stay connected and echo frames |
| 5 | JOIN, CHAT, BROADCAST, SYSTEM | A working chat |
| 6 | Client polls stdin and socket | Messages appear while you are idle at the prompt |
| 7 | Disconnect cases from section 6, non-blocking sockets, outgoing buffers | Killing or pausing clients doesn't affect the others |
| 8 | Cleanup and README | A friend can build and run it |

## 9. Testing

**Codec unit tests** (plain `assert` is enough):
- One whole frame
- A frame fed one byte at a time
- Three frames in one chunk
- Length 0, and length above the limit
- Largest allowed payload

**Manual tests**
- `kill -9` a client: the others see that it left.
- Ctrl+Z a client, then send many large messages: the server stays responsive.
- Send junk with `nc`: only that connection is closed.
- Send a hand-made JOIN frame: `printf '\x00\x00\x00\x06\x01alice' | nc localhost 5555`
- Stop and immediately restart the server: it binds again (`SO_REUSEADDR`).

## 10. Later ideas

In rough order: heartbeats, private messages, `/list`, chat rooms, `epoll`, TLS.
