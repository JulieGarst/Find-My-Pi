#include "inc/gemmerController.h"
#include <chrono>
#include <thread>

gemmerController::gemmerController()
{
}

void gemmerController::startServer()
{
    handler.run();
}

void gemmerController::startGame()
{
    uwb.init();
    gamestatus.setStatus(gameStatus::Status::RUNNING);
    run();
}

// PLAY AGAIN FUNC
void gemmerController::setPlayAgain(bool answer)
{
    playAgain.store(answer);
    playAgainAnswered.store(true);
}


void gemmerController::buttonPressed()
{
    handler.sendData("FOUND");
    gamestatus.setStatus(gameStatus::Status::FOUND);
}


void gemmerController::startThreads()
{
    uwbRunning = true;
    button.pressed.store(false);
    
    uwbThread = std::thread([this]
                            { uwb.UWBRun(uwbRunning); });
    buttonThread = std::thread([this]
                               { button.waitforButtonPressed(); });
}

void gemmerController::run()
{
    gamestatus.activeGameSession = true;

    while (gamestatus.activeGameSession)
    {

        startThreads();

        // While løkke kører mens game status er running
        while (gamestatus.getStatus() == gameStatus::Status::RUNNING)
        {
            uwb.getLatest(t);

            gamedata.ProcessData(t);
            handler.sendData(gamedata.getDistanceData());

            if (button.pressed == true)
            { // Kigger om button er pressed
                buttonPressed();
                std::cout << "BUTTON PRESSED FUNKTION";
            }

            std::this_thread::sleep_for(std::chrono::seconds(1));
        }

        uwbRunning = false;

        if (uwbThread.joinable())
        {
            uwbThread.join();
        }

        if (buttonThread.joinable())
        {
            buttonThread.join();
        }

        std::cout << "Venter på play again svar\n";

        while (!playAgainAnswered.load())
        {
            std::this_thread::sleep_for(
                std::chrono::seconds(1)
            );
        }

        if (playAgain.load()) // hvis svaret var ja 
        {
            gamestatus.activeGameSession = true;
            gamestatus.setStatus(gameStatus::Status::RUNNING);
            // Nulstiller browseren til næste spil.
            handler.sendData("Spillet starter nu");
            

        } else {
            gamestatus.activeGameSession = false;
        }
        playAgain.store(false);
        playAgainAnswered.store(false);
    }
}
