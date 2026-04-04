#include "Server.hpp"
#include "Globals.hpp"
#include <cerrno>
#include <cstdlib>
#include <cstring>
#include <sys/socket.h>
#include <unistd.h>

#define MAX_CLIENTS 3

Server::Server() : _logger(nullptr), _server_fd(-1), _port(0) {};

Server::Server(Tintin_reporter *logger, int port)
    : _logger(logger), _port(port) {
    int opt = 1;
    struct sockaddr_in address;

    if ((_server_fd = socket(AF_INET, SOCK_STREAM, 0)) == 0) {
        _logger->error("Socket creation failed: " +
                       std::string(strerror(errno)));
        exit(EXIT_FAILURE);
    }

    if (setsockopt(_server_fd, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt))) {
        _logger->error("Setsockopt failed: " + std::string(strerror(errno)));
        close(_server_fd);
        exit(EXIT_FAILURE);
    }

    address.sin_family = AF_INET;
    address.sin_addr.s_addr = INADDR_ANY;
    address.sin_port = htons(_port);

    if (bind(_server_fd, (struct sockaddr *)&address, sizeof(address)) < 0) {
        _logger->error("Bind failed on port " + std::to_string(_port) + ": " +
                       std::string(strerror(errno)));
        close(_server_fd);
        exit(EXIT_FAILURE);
    }

    if (listen(_server_fd, 10) < 0) {
        _logger->error("Listen failed: " + std::string(strerror(errno)));
        close(_server_fd);
        exit(EXIT_FAILURE);
    }

    _logger->info("Server created.");
}

Server::Server(const Server &other)
    : _logger(other._logger), _port(other._port) {
    _server_fd = -1;
}

Server &Server::operator=(const Server &other) {
    if (this != &other) {
        cleanUp(); // Safely close our own socket before overwriting
        _logger = other._logger;
        _port = other._port;
        _server_fd = -1;
        _clients.clear();
    }
    return *this;
}

Server::~Server() { cleanUp(); }

void Server::cleanUp() {
    for (auto &client : _clients) {
        close(client.first);
    }
    _clients.clear();
    if (_server_fd >= 0) {
        close(_server_fd);
        _server_fd = -1;
    }
}

void Server::run() {
    while (g_state.running) {
        fd_set readfds;
        FD_ZERO(&readfds);
        FD_SET(_server_fd, &readfds);
        int max_sd = _server_fd;

        for (auto &client : _clients) {
            FD_SET(client.first, &readfds);
            if (client.first > max_sd)
                max_sd = client.first;
        }

        int activity = select(max_sd + 1, &readfds, nullptr, nullptr, nullptr);

        // Signal Interruption Check
        if (activity < 0) {
            if (errno == EINTR) {
                if (g_state.signal_received) {
                    _logger->info("Signal handler.");
                    g_state.signal_received = 0;
                }
                continue;
            }
            _logger->error("Select error: " + std::string(strerror(errno)));
            continue;
        }

        // --- New Connection ---
        if (FD_ISSET(_server_fd, &readfds)) {
            int new_socket;
            struct sockaddr_in client_address;
            socklen_t addrlen = sizeof(client_address);

            if ((new_socket =
                     accept(_server_fd, (struct sockaddr *)&client_address,
                            &addrlen)) < 0) {
                continue;
            }

            if (_clients.size() < MAX_CLIENTS) {
                _clients.insert({new_socket, ""});
            } else {
                close(new_socket);
            }
        }

        // --- Client Data ---
        for (auto it = _clients.begin(); it != _clients.end();) {
            int client_sd = it->first;

            if (FD_ISSET(client_sd, &readfds)) {
                char buffer[1024];
                memset(buffer, 0, sizeof(buffer));

                int valread = read(client_sd, buffer, sizeof(buffer) - 1);

                if (valread <= 0) {
                    _logger->info("Client disconnected.");
                    close(client_sd);
                    it = _clients.erase(it);
                } else {
                    it->second.append(buffer, valread);

                    if (it->second.length() > 4096) {
                        _logger->warning(
                            "Disconnecting abusive client: Line too "
                            "long (> 4096 bytes).");
                        close(client_sd);
                        it = _clients.erase(it);
                        continue;
                    }

                    size_t pos;
                    while ((pos = it->second.find('\n')) != std::string::npos) {
                        std::string message = it->second.substr(0, pos);
                        it->second.erase(0, pos + 1);
                        message.erase(message.find_last_not_of("\r") + 1);

                        if (!message.empty()) {
                            if (message == "quit") {
                                _logger->info("Request quit.");
                                g_state.running = 0; // Trigger graceful exit
                            } else {
                                _logger->info("User input: " + message);
                            }
                        }
                    }
                    ++it;
                }
            } else {
                ++it;
            }
        }
    }
}
