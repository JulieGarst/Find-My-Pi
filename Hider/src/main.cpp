#include "../inc/gemmerController.h"

int main() {
    gemmerController control;

    std::thread serverThread([&control] {
        control.startServer();
    });

    serverThread.join();
    return 0;
}
