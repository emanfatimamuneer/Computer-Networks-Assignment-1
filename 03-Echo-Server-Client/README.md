# Echo Server and Echo Client — Computer Networks Assignment 1

This folder contains the two TCP echo programs, their shared socket helper header, and screenshots.

## Files

- `echo_server.cpp` — iterative TCP server; accepts one client at a time and sends back the bytes received.
- `echo_client.cpp` — reads keyboard lines, sends them to the server, and prints the returned text with `Echo:`.
- `net.hpp` — shared portable socket layer used by both programs.
- `Screenshots/` — execution captures and source-code listings.

## Build and run in VS Code on Windows (MinGW-w64)

Open this folder in VS Code. Open two integrated terminals (`Terminal > New Terminal`).

**Terminal 1 — build and start the server**

```powershell
g++ -std=c++17 -Wall -Wextra echo_server.cpp -o echo_server.exe -lws2_32
.\echo_server.exe 5000
```

Expected server messages:

```text
Echo server on port 5000
Client 127.0.0.1:<temporary-port> connected
Client disconnected
```

The temporary client port will vary.

**Terminal 2 — build and start the client**

```powershell
g++ -std=c++17 -Wall -Wextra echo_client.cpp -o echo_client.exe -lws2_32
.\echo_client.exe 127.0.0.1 5000
```

Type messages, for example:

```text
hello
Computer Networks
Amna
```

The client should display:

```text
Connected. Type text. Press Ctrl+Z then Enter to stop.
Echo: hello
Echo: Computer Networks
Echo: Amna
```

On Windows, stop client input with `Ctrl+Z`, then press `Enter`. Stop the server with `Ctrl+C`.

If using MSVC instead of MinGW, compile each program separately from a Developer Command Prompt:

```bat
cl /std:c++17 /EHsc echo_server.cpp ws2_32.lib
cl /std:c++17 /EHsc echo_client.cpp ws2_32.lib
```

Run `echo_server.exe 5000` in one terminal and `echo_client.exe 127.0.0.1 5000` in another.

## What the screenshots prove

`Screenshots/01` to `03` are genuine output captures from a successful local C++17 test of the included `echo_server.cpp` and `echo_client.cpp`. The test was run in a Linux terminal in the preparation environment, not in the student's VS Code window. They demonstrate the server accepting a connection and the client receiving the exact lines it sent.

`Screenshots/04` and `05` show the source code. `Screenshots/06` shows the complete `net.hpp` source split into readable parts.

For a submission that specifically requires screenshots from your own VS Code session, open the project using the commands above and capture your two integrated terminals with `Win + Shift + S`. Do not label the included Linux execution captures as VS Code screenshots.

## TCP echo behaviour

The server does not add the text `Echo:`. It sends back the exact bytes received. The client adds the `Echo:` label only when displaying the reply. This is why the expected client output is `Echo: hello`, not `Echo: Echo: hello`.

## GitHub upload

Upload this folder's contents to your public GitHub repository. Include both `.cpp` files, `net.hpp`, `README.md`, and the `Screenshots` folder. Do not upload generated `.exe` files unless your instructor specifically asks for binaries.
