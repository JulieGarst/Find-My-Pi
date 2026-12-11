#ifndef RPI2_CONTROLLER
#define RPI2_CONTROLLER
#include <iostream>
#include <atomic>
#include <thread>
#include "gameData.h"
#include "gameStatus.h"
#include "foundButton.h"
#include "../../server/server.h"
#include "../../UWB/inc/Timestamps.h"
#include "../../UWB/inc/UWBModule.h"

class gemmerController
{
public:
    gemmerController();

    void startGame();
    void buttonPressed();
    void run();
    void startThreads();
    void setPlayAgain(bool answer);

    void startServer();
    Timestamps t;

private:
    gameStatus gamestatus;
    gameData gamedata;
    GameHandler handler{gamestatus, *this};
    
    //UWB module
    std::atomic<bool> uwbRunning{false};
    std::thread uwbThread;
    UWBRole role = UWBRole::Gemmer;
    UWBModule uwb{role};    

    //Found button
    foundButton button;
    std::thread buttonThread;

    // play again 
    std::atomic<bool> playAgain{false};
    std::atomic<bool> playAgainAnswered{false};
};

#endif