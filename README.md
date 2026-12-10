# hermitkv

A small in-memory key-value server and a one-shot command-line client, written in C++20 over plain TCP sockets (Computer Networks, Homework 1).

The server handles each client in its own thread and keeps one shared store behind a mutex. Clients and server talk in length-prefixed binary frames. Every command of the project is recognised and answered, but only `SET`, `GET`, `DEL` and `KEYS` are implemented so far. The others get a `PENDING` reply.

## Build

Needs `g++` with C++20 and `make`.

```bash
make
```

This builds `build/server` and `build/kvcli`.

## Run

Start the server. It listens on port 2357:

```bash
./build/server
```

Send one command with the client:

```bash
./build/kvcli localhost 2357 SET name hermit
./build/kvcli localhost 2357 GET name
./build/kvcli localhost 2357 KEYS
./build/kvcli localhost 2357 DEL name
```

Usage is `kvcli HOST PORT COMMAND [ARGS...]`. Exit codes: 0 success, value or keys; 1 not found; 2 error reply; 3 usage or connection error.

## Test

```bash
make test
```

## Layout

* `src/server/main.cpp`: the server
* `src/client/kvcli.cpp`: the client
* `src/common/`: the protocol (framing, commands), the store, and small helpers shared by both
* `tests/`: one test program per component
