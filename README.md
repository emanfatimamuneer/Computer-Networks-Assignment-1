# Network Programming – Computer Networks Lab

## Overview

This repository contains my work for the Network Programming lab, where I explored how computers communicate using C++ and TCP sockets.

The tasks build on one another, starting with basic client-server communication and gradually moving towards reusable socket functions, message framing, handling multiple clients, and finally building a web server.

## Requirements

- C++17
- MinGW-w64 g++ or Visual Studio
- Windows 10/11
- VS Code or PowerShell

For Windows builds using MinGW, `-lws2_32` is required for Winsock.

---

## 01. Daytime Server and Client (Tutorials 1 & 2)

This was my introduction to TCP communication. The server listens on port `1313` and sends the current date and time whenever a client connects. The client receives and displays that information.

**Files:** `Daytime_server.cpp`, `Daytime_client.cpp`

**Compile and run the server:**

```powershell
g++ -std=c++17 Daytime_server.cpp -o daytime_server.exe -lws2_32
.\daytime_server.exe
```

**Compile and run the client in another terminal:**

```powershell
g++ -std=c++17 Daytime_client.cpp -o daytime_client.exe -lws2_32
.\daytime_client.exe 127.0.0.1 1313
```

Tested using both `127.0.0.1` and `localhost`.

## 02. Portable Socket Layer

After understanding basic socket communication, the next step was making socket operations reusable.

The Portable Socket Layer, implemented in `net.hpp`, provides a common interface for Windows and Linux. It handles socket initialization, cleanup, and data transmission, so the same socket functionality can be used in different programs.

**Files:**
- `net.hpp` – Shared socket implementation.
- `test_net.cpp` – Tests socket initialization.
- `test_server.cpp` – Tests server functionality.
- `test_client.cpp` – Tests client functionality.

**Compile:**

```powershell
g++ -std=c++17 -Wall -Wextra test_server.cpp -o test_server.exe -lws2_32
g++ -std=c++17 -Wall -Wextra test_client.cpp -o test_client.exe -lws2_32
```

Run the server first, followed by the client in another terminal.

This layer is also used in the following projects.

## 03. TCP Echo Server and Client (Assignment 1)

Using the portable socket layer, I built a more interactive client-server application.

Unlike the daytime server, which sends a fixed response, the echo server returns whatever message it receives from the client. The client takes keyboard input, sends it, and displays the response.

**Files:** `echo_server.cpp`, `echo_client.cpp`, `net.hpp`, `Screenshots/`

**Compile:**

```powershell
g++ -std=c++17 -Wall -Wextra echo_server.cpp -o echo_server.exe -lws2_32
g++ -std=c++17 -Wall -Wextra echo_client.cpp -o echo_client.exe -lws2_32
```

**Run the server:**

```powershell
.\echo_server.exe 5000
```

**Run the client in another terminal:**

```powershell
.\echo_client.exe 127.0.0.1 5000
```

For example, sending `hello` produces:

```text
Echo: hello
```

The server returns the original message, while the client adds the `Echo:` label when displaying it.

The server handles one client at a time, which introduces the need to improve how connections are handled.

## 04. Web Server (Tutorial 5)

This task applies socket programming to something more familiar: serving webpages.

The web server listens on port `8080`, receives HTTP requests, and serves the requested files from the `www` directory. Instead of using a separate client program, I can access the server directly through a browser.

**Files:**
- `web_server.cpp` – Handles HTTP requests.
- `net.hpp` – Provides socket functionality.
- `www/` – Contains `index.html`, `about.html`, and `style.css`.
- `Testing_Screenshots_and_explanation.pdf` – Contains testing screenshots and explanations.

**Run in Visual Studio:**

1. Open the `NetLab` solution and select `WebServer` as the startup project.
2. Set the C++ standard to C++17.
3. Set Command Arguments to `8080 www`.
4. Set the Working Directory to the folder containing `www`.
5. Build the solution and press `Ctrl+F5`.

Open the following address in a browser:

```text
http://localhost:8080/
```

**Testing:**

| Test | Expected response |
|---|---|
| Open homepage | 200 OK |
| Open about page | 200 OK |
| Request missing page | 404 Not Found |
| Send POST request | 405 Method Not Allowed |
| Request CSS file | 200 OK |
| Attempt path traversal | 400 Bad Request |

## 05. Message Framing (FrameClient)

While working with TCP, I learned that it treats data as a continuous stream of bytes rather than separate messages. This means that sending multiple messages does not guarantee that the receiver will receive them separately.

Message framing solves this problem by attaching the message length before the actual data.

This project uses length-prefixed messages, where the receiver first reads the message size and then reads the exact amount of data.

**Files:**
- `frame_client.cpp` – Sends framed messages and displays replies.
- `frame_server.cpp` – Receives framed messages and responds.
- `net.hpp` – Provides `send_msg()` and `recv_msg()`.
- `Screenshots/` – Contains client and server output.

**Compile:**

```powershell
g++ -std=c++17 -Wall -Wextra frame_server.cpp -o frame_server.exe -lws2_32
g++ -std=c++17 -Wall -Wextra frame_client.cpp -o frame_client.exe -lws2_32
```

**Run the server:**

```powershell
.\frame_server.exe 5001
```

**Run the client in another terminal:**

```powershell
.\frame_client.exe 127.0.0.1 5001 one two three
```

**Expected client output:**

```text
Reply: ONE
Reply: TWO
Reply: THREE
```

The server receives each message separately and responds in uppercase.

The message size is sent as a 4-byte value in network byte order. A maximum message size of 1 MB is also enforced to prevent excessively large allocations.

## 06. Multithreaded Server (ThreadServer)

The original echo server could handle one client at a time. This version improves that by creating a separate thread for every connected client.

This allows multiple clients to communicate with the server simultaneously without waiting for one another.

**Files:**
- `thread_server.cpp` – Handles multiple clients using separate threads.
- `echo_client.cpp` – Used to test client connections.
- `net.hpp` – Shared socket functions.
- `Screenshots/` – Shows the server and two connected clients.

**Compile:**

```powershell
g++ -std=c++17 -Wall -Wextra thread_server.cpp -o thread_server.exe -lws2_32
g++ -std=c++17 -Wall -Wextra echo_client.cpp -o echo_client.exe -lws2_32
```

**Run the server:**

```powershell
.\thread_server.exe 5000
```

Open two separate terminals and run the client in each:

```powershell
.\echo_client.exe 127.0.0.1 5000
```

Both clients can send messages and receive their own responses.

The server uses `std::mutex` to prevent mixed console output and `std::atomic` to keep track of active clients.

## 07. Select Server

After exploring multithreading, this task introduces another way of handling multiple client connections.

Instead of creating a separate thread for every client, the Select Server uses the `select()` function to monitor multiple sockets within a single event loop.

It can detect when a client connects or sends data and respond without needing a separate thread for each connection.

**How it works:**

1. Initializes networking and creates a listening socket.
2. Uses `select()` to monitor the listening socket and connected clients.
3. Accepts new client connections.
4. Receives data from clients using `recv_some()`.
5. Sends the received data back using `send_all()`.
6. Removes disconnected clients and continues monitoring the remaining connections.

**Compile:**

```powershell
g++ -std=c++17 -Wall -Wextra -o select_server.exe select_server.cpp -lws2_32
```

**Run:**

```powershell
.\select_server.exe 5000
```

Expected startup message:

```text
Select Server started on port 5000
```

**Testing:**

The server was tested using two separate PowerShell TCP clients connected to `127.0.0.1` on port `5000`.

Both clients sent messages and received their respective echoed responses successfully.

**Screenshots:** The `Screenshots/` folder contains the compilation output, server execution, and client testing results.

---

## Problems Faced

A few issues came up during development:

- **Wrong directory:** The compiler couldn't find source files because commands were being run from the wrong folder. Navigating to the correct directory fixed this.
- **Ncat not recognized:** Ncat was unavailable in PowerShell, so I used my own client programs and PowerShell's built-in `TcpClient` for testing.
- **Client compilation:** Using the correct source filename and linking `ws2_32` resolved the Windows compilation issue.

## What I Learned

Through these tasks, I gained practical experience with TCP sockets and how clients and servers communicate.

I learned how to establish connections, send and receive data, handle message boundaries, reuse socket functionality, and manage multiple clients using both multithreading and `select()`.

I also explored how the same networking concepts can be used to build an HTTP server that delivers webpages to a browser.
