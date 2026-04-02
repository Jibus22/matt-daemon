#include "Tintin_reporter.hpp"
#include <ctime>
#include <filesystem>
#include <ios>
#include <iostream>

Tintin_reporter::Tintin_reporter()
    : _filePath("/var/log/matt_daemon/matt_daemon.log") {
    std::filesystem::path dir("/var/log/matt_daemon");
    std::error_code ec;

    if (!std::filesystem::exists(dir)) {
        std::filesystem::create_directories(dir, ec);
    }

    // Open file in append mode so we don't overwrite existing logs
    _logFile.open(_filePath, std::ios::app);
}

Tintin_reporter::Tintin_reporter(const Tintin_reporter &other)
    : _filePath(other._filePath) {
    // We cannot copy an std::ofstream, so we open a new stream to the same path
    _logFile.open(_filePath, std::ios::app);
}

Tintin_reporter &Tintin_reporter::operator=(const Tintin_reporter &other) {
    // Protect against self-assignment (e.g., logger = logger;)
    if (this != &other) {
        _filePath = other._filePath;

        if (_logFile.is_open()) {
            _logFile.close();
        }
        // Re-open stream for the new path
        _logFile.open(_filePath, std::ios::app);
    }
    return *this;
}

Tintin_reporter::~Tintin_reporter() {
    if (_logFile.is_open()) {
        _logFile.close();
    }
}

// Public Helpers
void Tintin_reporter::debug(const std::string &message) {
    log("DEBUG", message);
}
void Tintin_reporter::info(const std::string &message) { log("INFO", message); }
void Tintin_reporter::warning(const std::string &message) {
    log("WARNING", message);
}
void Tintin_reporter::error(const std::string &message) {
    log("ERROR", message);
}

// Private core logging mechanism
void Tintin_reporter::log(const std::string &level,
                          const std::string &message) {
    if (!_logFile.is_open()) {
        return; // Fail silently if we can't write to the file
    }

    // Get current time
    std::time_t now = std::time(nullptr);
    char timeBuffer[80];

    std::strftime(timeBuffer, sizeof(timeBuffer), "%d/%m/%Y-%H:%M:%S",
                  std::localtime(&now));

    _logFile << "[" << timeBuffer << "] [ " << level
             << " ] - Matt_daemon: " << message << std::endl;
}
