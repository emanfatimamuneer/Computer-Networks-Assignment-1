# TCP Echo Server and Client — Amna
Tutorial 4, Assignment 1. Source extracted from course manual; PDF line wrap in client string repaired.

Linux: `g++ -std=c++17 -Wall -Wextra -o echo_server echo_server.cpp` and `g++ -std=c++17 -Wall -Wextra -o echo_client echo_client.cpp`.
Run `./echo_server 5000` first, then `./echo_client 127.0.0.1 5000` in another terminal. Type text and press Enter. Ctrl+D ends client input. Test with `nc 127.0.0.1 5000`.
Windows MSVC: compile separately with `cl /std:c++17 /EHsc echo_server.cpp` and `cl /std:c++17 /EHsc echo_client.cpp`. Run corresponding .exe files with same arguments.
Captured output is from Linux report preparation environment; capture your own VM screenshots before submission.
