#pragma once
// ik mere #include <string>
// ik mere #include <json_dto/pub.hpp>
#include <atomic>

// søger h fil
namespace gemmer
{
    constexpr char wifiIp[] = "172.20.10.6";        // Ret til gemmerens Wi-Fi-IP
    constexpr int port = 9000;
}

class Client
{

public:
    // ikke efter ws /chat impl. bool startGame(int clientSocket);
    // ikke efter ws /chat impl.  double getData(int clientSocket);
    void clientRun();
    std::atomic<bool> m_gameStarted{false};
    std::atomic<bool> m_foundButtonPressed{false};
    std::atomic<bool> m_playAgain{false};
    std::atomic<bool> m_playAgainAnswered{false};
    std::atomic<double> m_foundTime{-1.0};

private:
    bool startGameOnGemmer();
    void forward(int fra, int til);
    void handle_browser(int browserSocket);
    int connectToServer();
};
