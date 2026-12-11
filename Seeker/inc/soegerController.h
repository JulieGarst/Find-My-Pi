#pragma once
#include "game_session.h"
#include "../client/client.h"
#include "../../UWB/inc/Timestamps.h"
#include "../../UWB/inc/UWBModule.h"
#include <thread>

class soegerController
{
public:
    void startClient();
    void startThreads();
    void found();
    double calculateTime() const; // Returnerer tiden for den nuværende session

    void run();

private:
    // UWB
    std::atomic<bool> uwbRunning{false};
    std::thread uwbThread;
    UWBRole role = UWBRole::Soeger;
    UWBModule uwb{role};

    // Instanser af klasser:
    game_session session;
    Client client;
};
