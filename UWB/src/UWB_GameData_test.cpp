// Test af UWB (UWBModule) sammen med gameData.
// Start Søger først:  ./uwb_test soeger
// Derefter:           ./uwb_test gemmer

#include "UWBModule.h"
#include "gameData.h"
#include <atomic>
#include <chrono>
#include <iostream>
#include <string>
#include <thread>

int main(int argc, char *argv[])
{
    using namespace std::chrono_literals;

    if (argc != 2)
    {
        std::cerr << "Brug: " << argv[0] << " gemmer | soeger" << std::endl;
        return 1;
    }

    const UWBRole role = (std::string(argv[1]) == "gemmer") ? UWBRole::Gemmer
                                                            : UWBRole::Soeger;

    UWBModule uwb(role);
    if (!uwb.init())
    {
        std::cerr << "UWB init fejlede" << std::endl;
        return 1;
    }

    std::atomic<bool> running{true};
    std::thread uwbThread([&] { uwb.UWBRun(running); });

    // Gemmer: hent seneste måling og regn afstanden ud
    gameData game;
    while (role == UWBRole::Gemmer)
    {
        Timestamps ts;
        uwb.getLatest(ts);
        game.ProcessData(ts);
        std::cout << game.getDistanceData() << " m" << std::endl;
        std::this_thread::sleep_for(100ms);
    }

    uwbThread.join(); // Søger: kører, indtil programmet stoppes med Ctrl+C
}