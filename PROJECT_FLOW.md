# Project flow

We are building a TCP chat program to learn networking. In the finished version, several clients will connect to one server. A client will send a message, and the server will pass it to the other clients.

For that, we need a **server**, a **client**, and shared rules for what their messages mean. A socket is the OS handle that each program uses to send or receive bytes. In our code, that handle is a number called a file descriptor (`fd`).

## The server

The server waits at `127.0.0.1:5555`. The IP address points to this computer; the port points to this server program.

First, `socket(AF_INET, SOCK_STREAM, 0)` creates an IPv4 TCP socket. `setsockopt` sets `SO_REUSEADDR` at the `SOL_SOCKET` level. This helps the server bind to the same address soon after a restart.

Next, a `sockaddr_in` holds the IPv4 address and port. `htons` and `htonl` put the port and address in network byte order. `bind` assigns that address to the socket, and `listen` makes it wait for connections. This is the **listening socket**. The `1` passed to `listen` is for the queue of waiting connections; it is not the total number of clients the server could ever handle.

Then `accept` takes a waiting connection and returns a **connected socket** in `client_fd`. The listening socket can keep accepting connections; `client_fd` is for talking to this particular client. The server calls `recv` to read bytes into a buffer. It gives those bytes to the frame decoder, gets each complete frame, encodes it again, and sends it back. `send_all` loops because one `send` may send only part of the bytes. When `recv` returns `0`, the client has closed its sending side.

## The client

The client uses `getaddrinfo` with `127.0.0.1` and port `5555`. Its `hints` ask for IPv4 and a stream socket. `getaddrinfo` returns possible addresses, and the client tries them until `connect` succeeds. The OS chooses a local address and port for the client.

The client reads a line from the keyboard and puts it in a `CHAT` frame. `encode` turns the frame into bytes, and `send_all` sends them. Then `receive_frame` calls `recv` and uses its decoder until one whole reply frame is ready. It prints the reply's payload. Both sides use their connected socket to send and receive; they do not pass an address to every `send` or `recv`.

## Where we are now

```text
keyboard -> client -- CHAT frame --> server
screen   <- client <-- CHAT frame -- server
```

This is now a **framed echo** example, not chat yet. The server calls `accept` only once, so it talks to one client and exits after that client disconnects. Both programs wait for each network operation to finish. The client sends `CHAT` frames without joining first; we will add the `JOIN` rule when we build chat behavior.

## Why we need frames

TCP gives us a stream of bytes. One `recv` may get half a message or several messages together. We need a way to find where each message starts and ends.

A **protocol** is the set of rules both programs agree to use. Our protocol says that each message is a **frame**:

```text
[ 4-byte length ][ 1-byte type ][ payload ]
```

The length says how many bytes follow it: **one type byte plus the payload**. It does not count the four length bytes. The type says what kind of message this is. The payload holds its content, such as a username or chat text. The length must be from 1 to 65536, so the payload can be at most 65535 bytes.

For example, a `JOIN` frame with the username `alice` has length 6: one type byte and five letters. The bytes are:

```text
[ 00 00 00 06 ][ 01 ][ a l i c e ]
     length      JOIN     payload
```

The first four bytes store the length in **big-endian** order, also called network byte order. The most significant byte comes first.

## The frame code we have added

`include/protocol.hpp` defines the limits, the message types, and a `Frame` containing a type and a payload. The planned types are `JOIN`, `JOIN_OK`, `CHAT`, `BROADCAST`, `SYSTEM`, and `ERROR`. For now, the important idea is that `JOIN` carries a username and `CHAT` carries text.

`include/frame_codec.hpp` declares `encode`. Its code is in `src/common/frame_codec.cpp`. It checks the payload size, calculates the length, writes its four bytes, then adds the type and payload. It returns a list of bytes; it does not call `send` or use a socket. That lets both programs share the same rule later.

The same files now contain `FrameDecoder`. Its `append` function saves bytes that have arrived. Its `next` function returns one `Frame` when enough bytes are available, or no frame when it must wait for more. We can call `next` again to get another frame from the same chunk. It rejects a length outside 1 to 65536 or an unknown type.

`tests/test_frame_codec.cpp` checks encoding `JOIN` with `alice`, a whole frame, a frame arriving one byte at a time, several frames arriving together, bad headers, and the largest allowed frame. Both the client and server now use the codec.

## The next step

Next, we can let the server accept several clients and use `poll` to watch their sockets. It will still echo frames at first. After that, we can add usernames, require `JOIN` first, and pass each client's chat messages to the others. We will take those steps one at a time.
