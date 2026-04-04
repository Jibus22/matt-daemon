#ifndef SERVER_HPP
#define SERVER_HPP

#include "Tintin_reporter.hpp"
#include <netinet/in.h>
#include <string>
#include <sys/select.h>
#include <unordered_map>

class Server {
  public:
    Server();
    Server(Tintin_reporter *logger, int port);
    ~Server();

    Server(const Server &other);
    Server &operator=(const Server &other);

    void run();

  private:
    Tintin_reporter *_logger;
    int _server_fd;
    int _port;
    std::unordered_map<int, std::string> _clients;

    void cleanUp();
};

#endif
