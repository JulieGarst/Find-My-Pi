#include "../inc/soegerController.h"
#include <iostream>
#include <unistd.h>
#include <chrono>

void soegerController::startClient()
{
    // Start klienten, som lytter efter browseren
    client.clientRun();
}

void soegerController::found()
{
    session.setStatus(game_session::FOUND);
}

double soegerController::calculateTime() const
{
    double startTime = session.getStartTime();
    double endTime = session.getEndTime();

    if (startTime == 0.0)
    {
        std::cout << "Failed: Time not started \n";
        return 0;
    }

    if (session.getStatus() == game_session::FOUND)
    {
        return endTime - startTime; // Returnere tiden det tog i sekunder
    }

    auto duration = std::chrono::duration<double>(
        std::chrono::steady_clock::now().time_since_epoch());

    double currentTime = duration.count();

    return currentTime - startTime; // Returnere tiden det har taget foreløbigt
}

void soegerController::startThreads()
{
    uwbRunning = true;
    uwbThread = std::thread([this]
                            { uwb.UWBRun(uwbRunning); });
}

void soegerController::run()
{
    if (!uwb.init())
    {
        std::cerr << "UWB init fejlede :(\n";
        return;
    }

    bool clientFlag = 1;

    while (clientFlag)
    {
        if (client.m_gameStarted)
        {
            client.m_gameStarted = false;

            clientFlag = 0;
            session.activeGameSession = true;
            session.setStatus(game_session::RUNNING);
        }
        std::this_thread::sleep_for(std::chrono::seconds(1));
    }

    while (session.activeGameSession)
    {

        startThreads();

        // While løkke kører mens game status er running
        while (session.getStatus() == game_session::RUNNING)
        {
            if (client.m_foundButtonPressed)
            {
                client.m_foundButtonPressed = false;
                found();

                client.m_foundTime.store(calculateTime());
            }
            std::this_thread::sleep_for(std::chrono::seconds(1));
        }

        uwbRunning = false;

        if (uwbThread.joinable())
        {
            uwbThread.join();
        }

        while (!client.m_playAgainAnswered)
        {
            std::this_thread::sleep_for(std::chrono::milliseconds(100));
        }

        if (client.m_playAgain)
        {
            session.activeGameSession = true;
            session.setStatus(game_session::RUNNING);
        }
        else
        {
            session.activeGameSession = false;
        }

        client.m_playAgain = false;
        client.m_playAgainAnswered = false;
    }
}
