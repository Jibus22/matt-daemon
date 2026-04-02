#ifndef GLOBALS_HPP
#define GLOBALS_HPP

#include <csignal>

struct DaemonState {
    volatile sig_atomic_t running;
    volatile sig_atomic_t signal_received;
};

extern DaemonState g_state;

#endif // GLOBALS_HPP
