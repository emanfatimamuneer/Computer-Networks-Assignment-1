
#include <cctype>
#include <cstring>
#include <iostream>
#include <map>
#include <string>
#include <vector>

#include "net.hpp"

constexpr size_t MAX_CLIENTS = 60;
constexpr size_t MAX_LINE = 1024;

struct Client {
    net::Socket sock;
    std::string name;
    std::string inbuf;
    bool closing = false;
};

static std::map<socket_t, Client> g_clients;


// Check whether a username follows the rules.
static bool valid_name(const std::string& name) {
    if (name.empty() || name.size() > 16) {
        return false;
    }

    for (unsigned char ch : name) {
        if (!std::isalnum(ch) && ch != '_') {
            return false;
        }
    }

    return true;
}


// Check whether another client is already using this name.
static bool name_in_use(const std::string& name,
                        const Client* self) {
    for (auto& kv : g_clients) {
        if (&kv.second != self &&
            kv.second.name == name) {
            return true;
        }
    }

    return false;
}


// Assign the lowest available default username.
static std::string default_name() {
    for (int i = 1; ; ++i) {
        std::string name = "user" + std::to_string(i);

        if (!name_in_use(name, nullptr)) {
            return name;
        }
    }
}


// Send one complete line to a client.
static void send_line(Client& client,
                      const std::string& message) {
    std::string output = message + "\n";

    if (!net::send_all(client.sock.get(),
                       output.data(),
                       output.size())) {
        client.closing = true;
    }
}


// Send a message to every client except an optional sender.
static void broadcast(const std::string& message,
                      const Client* except = nullptr) {
    for (auto& kv : g_clients) {
        Client& client = kv.second;

        if (&client != except && !client.closing) {
            send_line(client, message);
        }
    }
}


// Process a complete line received from a client.
static void handle_line(Client& client,
                        const std::string& line) {

    if (line.empty()) {
        return;
    }

    if (line.size() > MAX_LINE) {
        send_line(client, "Error: line too long");
        return;
    }

    // Commands begin with '/'.
    if (line[0] == '/') {

        size_t space = line.find(' ');

        std::string command = line.substr(0, space);

        std::string argument =
            (space == std::string::npos)
                ? ""
                : line.substr(space + 1);

        while (!argument.empty() &&
               argument.front() == ' ') {
            argument.erase(0, 1);
        }

        while (!argument.empty() &&
               argument.back() == ' ') {
            argument.pop_back();
        }


        // /nick NAME
        if (command == "/nick") {

            if (!valid_name(argument)) {
                send_line(
                    client,
                    "Error: name must be 1 to 16 letters, digits or _"
                );
            }
            else if (name_in_use(argument, &client)) {
                send_line(
                    client,
                    "Error: that name is in use"
                );
            }
            else {
                std::string old_name = client.name;

                client.name = argument;

                broadcast(
                    old_name + " is now " + argument
                );
            }
        }


        // /who
        else if (command == "/who") {

            std::string users = "Users:";

            for (auto& kv : g_clients) {
                if (!kv.second.closing) {
                    users += " " + kv.second.name;
                }
            }

            send_line(client, users);
        }


        // /quit
        else if (command == "/quit") {

            send_line(client, "Goodbye");

            client.closing = true;
        }


        // Unknown command
        else {
            send_line(client, "Error: unknown command");
        }

        return;
    }


    // Normal chat message: send to everyone except sender.
    broadcast(client.name + ": " + line, &client);
}


// Remove disconnected clients and notify everyone.
static void remove_closed() {

    bool found = true;

    while (found) {

        found = false;

        for (auto it = g_clients.begin();
             it != g_clients.end();
             ++it) {

            if (it->second.closing) {

                std::string name = it->second.name;

                // Erasing the Client destroys its socket.
                g_clients.erase(it);

                std::cout << name << " left" << std::endl;

                broadcast(name + " left");

                found = true;

                break;
            }
        }
    }
}


int main(int argc, char** argv) {

    const char* port =
        (argc > 1) ? argv[1] : "6000";

    try {

        net::Runtime runtime;

        net::Socket listener = net::tcp_listen(port);

        std::cout << "Chat server on port "
                  << port << std::endl;


        // Main server loop: only one thread.
        for (;;) {

            fd_set read_set;

            FD_ZERO(&read_set);

            FD_SET(listener.get(), &read_set);

            socket_t maxfd = listener.get();


            // Add all connected clients to the set.
            for (auto& kv : g_clients) {

                FD_SET(kv.first, &read_set);

                if (kv.first > maxfd) {
                    maxfd = kv.first;
                }
            }


            // Wait until a socket is ready.
            int ready = select(
                static_cast<int>(maxfd) + 1,
                &read_set,
                nullptr,
                nullptr,
                nullptr
            );

            if (ready < 0) {
                net::fail("select");
            }


            // Handle a new connection.
            if (FD_ISSET(listener.get(), &read_set)) {

                sockaddr_storage peer{};

                sock_len peer_len = sizeof peer;

                socket_t fd = accept(
                    listener.get(),
                    reinterpret_cast<sockaddr*>(&peer),
                    &peer_len
                );

                if (fd != INVALID_SOCK) {

                    if (g_clients.size() >= MAX_CLIENTS) {

                        const char* message =
                            "Error: server full\n";

                        net::send_all(
                            fd,
                            message,
                            std::strlen(message)
                        );

                        net::close_socket(fd);
                    }
                    else {

                        Client& client = g_clients[fd];

                        client.sock = net::Socket(fd);

                        client.name = default_name();

                        std::cout << client.name
                                  << " joined from "
                                  << net::peer_name(
                                         reinterpret_cast<sockaddr*>(&peer),
                                         peer_len
                                     )
                                  << std::endl;

                        send_line(
                            client,
                            "Welcome! You are " + client.name +
                            ". Commands: /nick NAME, /who, /quit"
                        );

                        broadcast(
                            client.name + " joined",
                            &client
                        );
                    }
                }
            }


            // Collect ready client sockets first.
            std::vector<socket_t> ready_fds;

            for (auto& kv : g_clients) {

                if (FD_ISSET(kv.first, &read_set)) {
                    ready_fds.push_back(kv.first);
                }
            }


            // Receive and process client data.
            for (socket_t fd : ready_fds) {

                auto it = g_clients.find(fd);

                if (it == g_clients.end() ||
                    it->second.closing) {
                    continue;
                }

                Client& client = it->second;

                char buffer[2048];

                long long n = net::recv_some(
                    fd,
                    buffer,
                    sizeof(buffer)
                );

                if (n <= 0) {
                    client.closing = true;
                    continue;
                }

                client.inbuf.append(
                    buffer,
                    static_cast<size_t>(n)
                );


                // Process every complete line.
                size_t position;

                while (
                    !client.closing &&
                    (position = client.inbuf.find('\n'))
                        != std::string::npos
                ) {

                    std::string line =
                        client.inbuf.substr(0, position);

                    client.inbuf.erase(0, position + 1);

                    // Support Windows-style CRLF.
                    if (!line.empty() &&
                        line.back() == '\r') {
                        line.pop_back();
                    }

                    handle_line(client, line);
                }


                // Prevent an excessively long unfinished line.
                if (client.inbuf.size() > MAX_LINE) {

                    send_line(
                        client,
                        "Error: line too long"
                    );

                    client.closing = true;
                }
            }


            // Remove clients that disconnected.
            remove_closed();
        }

    }
    catch (const std::exception& e) {

        std::cerr << "Error: "
                  << e.what() << "\n";

        return 1;
    }

    return 0;
}
