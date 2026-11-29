# Portable Socket Layer

## About
A cross-platform socket programming layer implemented in C++ using `net.hpp`. It handles platform-specific networking differences between Windows and Linux and simplifies TCP communication.

## Features
- Runtime initialization and cleanup.
- RAII-based socket management.
- TCP server and client connections.
- Data transmission using `send_all()`, `recv_all()`, and `recv_some()`.
- Windows and Linux compatibility.

## Files

| File | Description |
|---|---|
| `net.hpp` | Main socket layer implementation |
| `test_net.cpp` | Tests runtime initialization |
| `test_server.cpp` | TCP server test |
| `test_client.cpp` | TCP client test |

## Compilation

**Server:**
```bash
g++ -std=c++17 -Wall -Wextra test_server.cpp -o test_server.exe -lws2_32
```

**Client:**
```bash
g++ -std=c++17 -Wall -Wextra test_client.cpp -o test_client.exe -lws2_32
```

Run the server first, then run the client in a separate terminal.

## Testing
Tested locally on Windows using MinGW g++. Successful TCP connection and message exchange were verified.

**Language:** C++  
**Standard:** C++17