#include "Globals.hpp"
#include "Server.hpp"
#include "Tintin_reporter.hpp"
#include <csignal>
#include <cstdlib>
#include <fcntl.h>
#include <iostream>
#include <sys/file.h>
#include <sys/stat.h>
#include <unistd.h>

DaemonState g_state = {1, 0};

void signal_handler(int signum) {
    (void)signum;
    g_state.signal_received = 1;
    g_state.running = 0;
}

int main() {
    if (getuid() != 0) {
        std::cerr << "Error: MattDaemon must be run as root (sudo)."
                  << std::endl;
        return EXIT_FAILURE;
    }

    std::filesystem::path lockFilePath("/var/lock/matt_daemon.lock");
    std::filesystem::path lockDir = lockFilePath.parent_path();
    std::error_code ec;

    // Safely create the parent directory if it somehow doesn't exist
    if (!std::filesystem::exists(lockDir)) {
        std::filesystem::create_directories(lockDir, ec);
        if (ec) {
            std::cerr << "Critical Error: Could not create lock directory: "
                      << ec.message() << std::endl;
            return EXIT_FAILURE;
        }
    }

    Tintin_reporter logger;
    logger.info("Started.");

    int lock_fd = open(lockFilePath.c_str(), O_RDWR | O_CREAT, 0644);

    if (lock_fd < 0 || flock(lock_fd, LOCK_EX | LOCK_NB) < 0) {
        std::cout << "Can't open :" << lockFilePath.string() << std::endl;
        logger.error("Error file locked.");
        if (lock_fd >= 0)
            close(lock_fd);
        logger.info("Quitting.");
        exit(EXIT_FAILURE);
    }

    logger.info("Creating server.");
    Server server(&logger, 4242);

    logger.info("Entering Daemon mode.");

    pid_t pid = fork();
    if (pid < 0)
        exit(EXIT_FAILURE);
    if (pid > 0)
        exit(EXIT_SUCCESS);

    if (setsid() < 0)
        exit(EXIT_FAILURE);

    pid = fork();
    if (pid < 0)
        exit(EXIT_FAILURE);
    if (pid > 0)
        exit(EXIT_SUCCESS);

    umask(0);
    if (chdir("/") < 0)
        exit(EXIT_FAILURE);

    ftruncate(lock_fd, 0);
    std::string pid_str = std::to_string(getpid()) + "\n";
    write(lock_fd, pid_str.c_str(), pid_str.length());

    logger.info("started. PID: " + std::to_string(getpid()) + ".");

    signal(SIGINT, signal_handler);
    signal(SIGTERM, signal_handler);
    signal(SIGQUIT, signal_handler);

    int fd = open("/dev/null", O_RDWR);
    if (fd != -1) {
        dup2(fd, STDIN_FILENO);
        dup2(fd, STDOUT_FILENO);
        dup2(fd, STDERR_FILENO);
        if (fd > STDERR_FILENO)
            close(fd);
    }

    server.run();

    logger.info("Quitting.");

    unlink("/var/lock/matt_daemon.lock");
    close(lock_fd);

    return EXIT_SUCCESS;
}
