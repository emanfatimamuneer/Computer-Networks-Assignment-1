// bonus_crash_test.cpp
// Bounded, localhost-only TCP reset test for the supplied Windows Winsock
// daytime server. This tests whether reset clients terminate the server;
// it does not attempt to exhaust resources or target remote hosts.

#define WIN32_LEAN_AND_MEAN
#include <winsock2.h>
#include <ws2tcpip.h>
#include <iostream>
#include <string>

#pragma comment(lib, "Ws2_32.lib")

static bool connect_to_daytime(SOCKET& s, const char* host, unsigned short port) {
    s = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
    if (s == INVALID_SOCKET) return false;

    sockaddr_in addr{};
    addr.sin_family = AF_INET;
    addr.sin_port = htons(port);

    if (InetPtonA(AF_INET, host, &addr.sin_addr) != 1) {
        closesocket(s);
        s = INVALID_SOCKET;
        return false;
    }

    // Keep each attempt bounded if the server is unavailable.
    DWORD timeoutMs = 1500;
    setsockopt(s, SOL_SOCKET, SO_RCVTIMEO,
               reinterpret_cast<const char*>(&timeoutMs), sizeof(timeoutMs));
    setsockopt(s, SOL_SOCKET, SO_SNDTIMEO,
               reinterpret_cast<const char*>(&timeoutMs), sizeof(timeoutMs));

    if (connect(s, reinterpret_cast<sockaddr*>(&addr), sizeof(addr)) == SOCKET_ERROR) {
        closesocket(s);
        s = INVALID_SOCKET;
        return false;
    }
    return true;
}

int main() {
    constexpr const char* HOST = "127.0.0.1";
    constexpr unsigned short PORT = 1313;
    constexpr int RESET_ATTEMPTS = 200; // deliberately bounded

    WSADATA wsa{};
    if (WSAStartup(MAKEWORD(2, 2), &wsa) != 0) {
        std::cerr << "WSAStartup failed.\n";
        return 1;
    }

    std::cout << "Daytime reset test: " << HOST << ":" << PORT << "\n";
    std::cout << "This program only connects to localhost.\n";

    int connected = 0;
    for (int i = 0; i < RESET_ATTEMPTS; ++i) {
        SOCKET s = INVALID_SOCKET;
        if (!connect_to_daytime(s, HOST, PORT)) {
            std::cerr << "Connection failed at attempt " << (i + 1)
                      << " (WSA error " << WSAGetLastError() << ").\n";
            continue;
        }

        // Abortive close: send an RST rather than a normal FIN.
        LINGER lingerOption{};
        lingerOption.l_onoff = 1;
        lingerOption.l_linger = 0;
        if (setsockopt(s, SOL_SOCKET, SO_LINGER,
                       reinterpret_cast<const char*>(&lingerOption),
                       sizeof(lingerOption)) == SOCKET_ERROR) {
            std::cerr << "SO_LINGER failed (WSA error "
                      << WSAGetLastError() << ").\n";
        }

        closesocket(s);
        ++connected;

        if ((i + 1) % 25 == 0) {
            std::cout << "Completed " << (i + 1) << " reset attempts\n";
        }
    }

    std::cout << "\nReset attempts connected: " << connected
              << " / " << RESET_ATTEMPTS << "\n";

    // A successful ordinary request is evidence that the server is still
    // accepting clients and sending its daytime response.
    SOCKET verifySocket = INVALID_SOCKET;
    if (!connect_to_daytime(verifySocket, HOST, PORT)) {
        std::cout << "VERIFICATION FAILED: could not reconnect to the server.\n";
        std::cout << "This alone does not prove a crash; inspect the server process/log.\n";
        WSACleanup();
        return 2;
    }

    char buffer[256]{};
    int received = recv(verifySocket, buffer, sizeof(buffer) - 1, 0);
    if (received > 0) {
        buffer[received] = '\0';
        std::cout << "VERIFICATION PASSED: server returned: " << buffer;
        std::cout << "Conclusion: server survived this reset test.\n";
    } else {
        std::cout << "Server accepted verification connection but returned no data"
                  << " (recv result " << received
                  << ", WSA error " << WSAGetLastError() << ").\n";
        std::cout << "Inspect the server process before concluding it crashed.\n";
    }

    closesocket(verifySocket);
    WSACleanup();
    return 0;
}
