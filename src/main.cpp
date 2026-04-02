#include "Tintin_reporter.hpp"
#include <chrono>
#include <cstdlib>
#include <fcntl.h>
#include <iostream>
#include <sys/stat.h>
#include <sys/types.h>
#include <syslog.h>
#include <thread>
#include <unistd.h>

int main() {
    // Fork the parent process
    pid_t pid = fork();

    if (pid < 0) {
        std::cerr << "First fork failed." << std::endl;
        exit(EXIT_FAILURE);
    }
    if (pid > 0) { // Parent
        exit(EXIT_SUCCESS);
    }

    // Create a new session to detach from the terminal.
    if (setsid() < 0) {
        exit(EXIT_FAILURE);
    }

    // Ensures the daemon can never re-acquire a controlling terminal.
    // By making it not owner of the session
    pid = fork();
    if (pid < 0) {
        exit(EXIT_FAILURE);
    }
    if (pid > 0) {
        exit(EXIT_SUCCESS); // First child exits
    }

    // unrestrict file permissions
    umask(0);

    // Prevents the daemon from blocking the unmounting of the directory it
    // was started in.
    if (chdir("/") < 0) {
        exit(EXIT_FAILURE);
    }

    // Redirect standard file descriptors to /dev/null
    // as we shouldn't read from or write to the terminal.
    int fd = open("/dev/null", O_RDWR);
    if (fd != -1) {
        dup2(fd, STDIN_FILENO);
        dup2(fd, STDOUT_FILENO);
        dup2(fd, STDERR_FILENO);
        if (fd > STDERR_FILENO) {
            close(fd);
        }
    }

    Tintin_reporter logger;

    logger.info("MattDaemon successfully started in the background.");

    while (true) {
        logger.info("MattDaemon is alive and working...");
        std::this_thread::sleep_for(std::chrono::seconds(5));
    }

    // This will logically never be reached
    closelog();
    return EXIT_SUCCESS;
}
