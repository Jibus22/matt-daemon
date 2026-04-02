#ifndef LOGGER_HPP
#define LOGGER_HPP

#include <fstream>
#include <string>

class Tintin_reporter {
  public:
    Tintin_reporter();

    Tintin_reporter(const Tintin_reporter &other);

    Tintin_reporter &operator=(const Tintin_reporter &other);

    ~Tintin_reporter();

    void debug(const std::string &message);
    void info(const std::string &message);
    void warning(const std::string &message);
    void error(const std::string &message);

  private:
    void log(const std::string &level, const std::string &message);

    std::ofstream _logFile;
    std::string _filePath;
};

#endif
