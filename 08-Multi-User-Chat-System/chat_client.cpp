
#include <atomic>
#include <iostream>
#include <string>
#include <thread>

#include "net.hpp"

int main(int argc, char** argv) {

    // Server IP address and port.
    const char* host =
        (argc > 1) ? argv[1] : "127.0.0.1";

    const char* port =
        (argc > 2) ? argv[2] : "6000";

    try {

        // Initialize networking.
        net::Runtime runtime;

        // Connect to the chat server.
        net::Socket s = net::tcp_connect(host, port);

        std::cout << "Connected to chat server at "
                  << host << ":" << port << std::endl;

        std::atomic<bool> running(true);


        // --------------------------------
        // RECEIVER THREAD
        // --------------------------------

        std::thread receiver([&]() {

            char buffer[1024];

            while (true) {

                // Receive data from server.
                long long n = net::recv_some(
                    s.get(),
                    buffer,
                    sizeof(buffer)
                );

                // Server disconnected or error occurred.
                if (n <= 0) {
                    break;
                }

                // Display received message immediately.
                std::cout.write(
                    buffer,
                    static_cast<std::streamsize>(n)
                );

                std::cout.flush();
            }

            running = false;

            std::cout
                << "\n[Disconnected from server. Press Enter to exit.]"
                << std::endl;
        });


        // --------------------------------
        // MAIN THREAD
        // --------------------------------

        std::string line;

        while (running && std::getline(std::cin, line)) {

            // Add newline to make a complete message.
            std::string output = line + "\n";

            // Send message to server.
            if (!net::send_all(
                    s.get(),
                    output.data(),
                    output.size())) {

                break;
            }

            // Exit if user enters /quit.
            if (line == "/quit") {
                break;
            }
        }

if (!std::cin) {
    std::cerr << "\nDEBUG: Standard input has closed or reached EOF.\n";
}
        // Tell server that client will send no more data.
        net::shutdown_send(s.get());

        // Wait for receiver thread to finish.
        receiver.join();

    }
    catch (const std::exception& e) {

        std::cerr << "Error: "
                  << e.what() << "\n";

        return 1;
    }

    return 0;
}

