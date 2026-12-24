# sessmux

A Linux user-space device session gateway developed incrementally in C++20.

The long-term goal is to maintain remote device sessions centrally and expose them to local applications through IPC. Phase 1 establishes the blocking TCP transport and application-level framing required by that goal.

## Phase 1

- Blocking IPv4 TCP client and reference echo server
- Explicit binary header encoding and decoding in network byte order
- Header validation and bounded payload lengths
- Complete-buffer send/receive helpers with EOF and system error reporting
- Request/response correlation and echo payload verification
- Socket resource cleanup and module-level tests

The client sends one request per invocation. The reference server accepts one connection and processes successive frames until the peer closes or an error occurs. This is not yet a daemon or a multi-client gateway.

## Requirements

- Linux
- GCC with C++20 support
- GNU Make

## Build and run

```sh
make
```

Terminal 1:

```sh
./build/sessmux_ref_server 127.0.0.1 9000
```

Terminal 2:

```sh
./build/sessmux_client 127.0.0.1 9000 "hello sessmux"
```

The expected result is a verified echo response and exit status 0 from both processes. The server exits after the client closes its connection; restart it before another independent client invocation.

## Wire protocol

Each frame consists of a 16-byte header followed by exactly `payload_length` bytes. Multi-byte integers use network byte order (big-endian).

| Offset | Bytes | Field | Value / constraint |
|---:|---:|---|---|
| 0 | 4 | magic | `0x534D5831` (`SMX1`) |
| 4 | 2 | version | `1` |
| 6 | 2 | message_type | `1` EchoRequest, `2` EchoResponse |
| 8 | 4 | request_id | Nonzero |
| 12 | 4 | payload_length | 0–65536 bytes |

The response carries the request ID and the same payload as the request. TCP is a byte stream; application framing does not depend on individual `send()` or `recv()` boundaries.

## Source layout

```text
include/sessmux/     Public module interfaces
src/protocol.cpp    Header encoding, decoding and validation
src/ipv4_endpoint.cpp  Numeric IPv4 and port parsing
src/socket_io.cpp   Complete-buffer socket I/O
src/client_main.cpp Client entry point
src/ref_server_main.cpp Reference server entry point
tests/              Module tests and test_helpers.hpp
Makefile            Build and test targets
```

## Tests

```sh
make test
```

The test targets cover protocol serialization and validation, IPv4 endpoint parsing, and socket I/O using connected local stream sockets. To build and run an individual test:

```sh
make build/tests/socket_io_test
./build/tests/socket_io_test
```

Manual integration checks: normal and empty echo (restart server for each), connection refusal with no listener, and bind failure when the address/port is already occupied. Verify exit status with `echo $?` immediately after each command. These are verification instructions, not a claim that every scenario has been executed.

```sh
make clean
```

## Scope and limitations

Phase 1 uses blocking I/O and sequential request/response exchange. It does not implement timeouts, automatic reconnect, concurrent clients, IPC, authentication, encryption, or production deployment safeguards. A stalled peer can block an operation indefinitely. Use the reference server on a trusted local test environment.

The next phase will separate persistent remote-session ownership from the client entry point.
