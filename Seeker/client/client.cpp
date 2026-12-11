#include <arpa/inet.h>
#include <cerrno>
#include <cstdio>
#include <iostream>
#include <sys/socket.h>
#include <unistd.h>
#include <string>
#include <strings.h>
// ik mere i brug #include <json_dto/pub.hpp>
#include <thread>
#include <chrono>

#include "client.h"

// SØGER! med HTTP

// Kør PÅ SERVER "ip -br addr" for at se wifi ip adresser
//  ret IP-adressen i h filen!!!

// byg igen ( cmake --build build --target client )

int Client::connectToServer() 
{
    int clientSocket = socket(AF_INET, SOCK_STREAM, 0);                         // 1. Opret en TCP-socket til IPv4
    if (clientSocket < 0)
    {
        perror("socket");
        return -1;
    }
    sockaddr_in serverAddress{};                                                // 2. Angiv den server, vi vil forbinde til
    serverAddress.sin_family = AF_INET;
    serverAddress.sin_port = htons(gemmer::port);

    if (inet_pton(AF_INET, gemmer::wifiIp, &serverAddress.sin_addr) != 1)       // Omdan IP-adressen fra tekst til binær form og tjek, om adressens format er gyldigt
    {
        std::cerr << "Ugyldig wi-fi-IP adresse til gemmeren\n";
        close(clientSocket);
        return -1;
    }
    std::cout << "Prøver at forbinde til gemmeren på "
          << gemmer::wifiIp << ":" << gemmer::port << std::endl;

    if (connect(clientSocket, reinterpret_cast<sockaddr*>(&serverAddress),         // 3. Opret forbindelse til serveren
                sizeof(serverAddress)) < 0) {
        perror("connect to gemmeren");
        close(clientSocket);
        return -1;
    }
    std::cout << "TCP-forbindelse til gemmeren oprettet" << std::endl;
    return clientSocket;
}

bool Client::startGameOnGemmer()
{
    const int gemmerSocket = connectToServer();
    if (gemmerSocket < 0)
    {
        return false;
    }
    const std::string request =
        "POST /gamestart HTTP/1.1\r\n"
        "Host: " + std::string(gemmer::wifiIp) + ":" + std::to_string(gemmer::port) + "\r\n"
        "Content-Length: 0\r\n"
        "Connection: close\r\n"
        "\r\n";
    ssize_t sendt = 0;
    while (sendt < request.size())
    {
        const ssize_t n = send(gemmerSocket, request.data() + sendt, 
                    request.size() - sendt, MSG_NOSIGNAL);

        if (n < 0 && errno == EINTR)
            continue;

        if (n <= 0)
        {
            std::cerr << "Kunne ikke sende POST /gamestart til gemmeren\n";
            close(gemmerSocket);
            return false;
        }

        sendt += static_cast<std::size_t>(n);
    }

    std::string responseHeader;
    char buffer[1024];

    while(responseHeader.find("\r\n\r\n") == std::string::npos && responseHeader.size() < 8192)
    {
        const ssize_t n = recv(gemmerSocket, buffer, sizeof(buffer), 0);
        if (n < 0 && errno == EINTR)
        {
            continue;
        }
        if (n <= 0)
        {
            std::cerr << "Kunne ikke læse svar fra gemmeren\n";
            close(gemmerSocket);
            return false;
        }

        responseHeader.append(buffer, static_cast<std::size_t>(n));
    }

    close(gemmerSocket);

    const std::size_t firstLineEnd = responseHeader.find("\r\n");

    if(firstLineEnd == std::string::npos)
    {
        std::cerr << "Ugyldigt svar fra gemmeren: " << responseHeader << "\n";
        return false;
    }
    const std::string statusLine = responseHeader.substr(0, firstLineEnd);
    std::cout << "Svar fra gemmeren: " << statusLine << std::endl;
    return statusLine.find(" 204 ") != std::string::npos;
}


// Læs fra den ene forbindelse og send videre på den anden.
void Client::forward(int fra, int til)
{
    char buffer[4096];
    while (true)
    {
        ssize_t antal = recv(fra, buffer, sizeof(buffer), 0);
        if (antal < 0 && errno == EINTR)
            continue;

        if (antal == 0) {
            shutdown(til, SHUT_WR);
            return;
        }
        if (antal < 0)
            break;
        ssize_t sendt = 0;
        while (sendt < antal)
        {
            ssize_t n = send(til, buffer + sendt, antal - sendt, MSG_NOSIGNAL);
            if (n < 0 && errno == EINTR)
                continue;

            if (n <= 0)
            {
                shutdown(fra, SHUT_RDWR);
                shutdown(til, SHUT_RDWR);
                return;
            }
            sendt += n;
        }
    }

    shutdown(fra, SHUT_RDWR);
    shutdown(til, SHUT_RDWR);
}

void Client::handle_browser(int browserSocket)
{
    std::cout << "Browseren har forbundet til søgeren" << std::endl;                // Læs præcis frem til den tomme linje, der afslutter HTTP-headeren.
    std::string header;                                                              // Eventuelle efterfølgende bytes bliver i socketen til forward().
    constexpr std::size_t maxHeaderSize = 8192;
    while (header.size() < maxHeaderSize)
    {
        char c;
        const ssize_t n = recv(browserSocket, &c, 1, 0);
        if (n < 0 && errno == EINTR)
            continue;
        if (n <= 0) {
            std::cerr << "Browseren lukkede forbindelsen før headeren var færdig\n";
            close(browserSocket);
            return;
        }
        header += c;
        if (header.size() >= 4 && header.compare(
                        header.size() - 4, 4, "\r\n\r\n") == 0) {
            break;
        }
    }   
    const std::size_t headerSlut = header.find("\r\n\r\n");
    if (headerSlut == std::string::npos)
    {
        std::cerr << "Headeren er for lang\n";
        close(browserSocket);
        return;
    }
    const std::size_t foersteLinjeSlut = header.find("\r\n");
    const std::string foersteLinje = header.substr(0, foersteLinjeSlut);
    const std::size_t metodeSlut = foersteLinje.find(' ');                               // HTTP-versionen står efter det andet mellemrum.
    const std::size_t stiSlut = foersteLinje.rfind(' ');        

    if(metodeSlut == std::string::npos || metodeSlut == stiSlut)
    {
        std::cerr << "Ugyldig HTTP-foerste-linje: " << foersteLinje << "\n";
        close(browserSocket);
        return;
    }
    const std::string metode = foersteLinje.substr(0, metodeSlut);
    const std::string sti = foersteLinje.substr(metodeSlut + 1, stiSlut - metodeSlut - 1);
    auto sendAlt = [](int socket, const std::string& data) {
        std::size_t sendt = 0;
        while (sendt < data.size())
        {
            const ssize_t antal = send(socket, data.data() + sendt,
                                       data.size() - sendt, MSG_NOSIGNAL);

            if (antal < 0 && errno == EINTR)
                continue;

            if (antal <= 0)
                return false;

            sendt += antal;
        }
        return true;
    };

    auto sendHttpSvar = [&sendAlt] (int socket, 
                const std::string& status, const std::string& body = "") 
    {
        const std::string response =
            "HTTP/1.1 " + status + "\r\n"
           "Access-Control-Allow-Origin: http://172.16.15.2:8000\r\n"
            "Access-Control-Allow-Methods: POST, OPTIONS\r\n"
            "Access-Control-Allow-Headers: Content-Type\r\n"
            "Content-Type: text/plain; charset=utf-8\r\n"
            "Content-Length: " + std::to_string(body.size()) + "\r\n"
            "Connection: close\r\n"
            "\r\n" +
        body;

        return sendAlt(socket, response);
    };
    
    std::cout << "Browser-request: " << metode << " " << sti << std::endl;



    if (metode == "OPTIONS")
    {
        sendHttpSvar(browserSocket, "204 No Content");
        close(browserSocket);
        return;
    }

    // De her tre POST-kald håndteres på søger-Pi'en.
    std::atomic<bool>* flag = nullptr;

    if (metode == "POST")
    {
        if (sti == "/client/game-started")
            flag = &m_gameStarted;
        else if (sti == "/client/found")
        {
            m_foundTime.store(-1.0);
            m_foundButtonPressed.store(true);

            const auto deadline =
            std::chrono::steady_clock::now() +
            std::chrono::seconds(5);

            while (m_foundTime.load() == -1.0 && std::chrono::steady_clock::now() < deadline)
            {
                std::this_thread::sleep_for(
                    std::chrono::milliseconds(20)
                );
            }
            const double seconds = m_foundTime.load();
            if (seconds < 0.0){
                sendHttpSvar(browserSocket,"504 Gateway Timeout","Tiden kunne ikke beregnes");
            } else {
                sendHttpSvar(browserSocket,"200 OK", std::to_string(seconds));
            }
            close(browserSocket);
            return;
        }  
        else if (sti == "/client/play-again") {
            m_playAgain = true;
            flag = &m_playAgainAnswered;
        } else if (sti == "/client/stop-playing") {
            m_playAgain = false;
            flag = &m_playAgainAnswered;
        }
    }

    if (flag != nullptr)
    {
        flag->store(true);
        std::cout << "Lokal spilhændelse registreret: " << sti << std::endl;

        sendHttpSvar(browserSocket, "204 No Content");

        close(browserSocket);
        return;
    }

    // Luk HTTP-forbindelsen efter /gamestart, så browseren åbner
    // en ny forbindelse til sit næste lokale POST-kald.
    if(metode == "POST" && sti == "/gamestart")
    {
        std::cout << "Sender spil start til gemmeren\n";

        if (startGameOnGemmer())
        {
            m_gameStarted.store(true);
            std::cout << "Søger controller får game started\n";
            sendHttpSvar(browserSocket, "204 No Content");
        } else 
        {
            sendHttpSvar(browserSocket, "502 Bad Gateway", 
                "Kunne ikke starte spillet korrekt på gemmeren");
        }
        close(browserSocket);
        return;
    }

    if (metode != "GET" || sti!= "/chat")
    {
        sendHttpSvar(browserSocket, "404 Not Found", "Ukendt sti: " + sti);
        close(browserSocket);
        return;
    }

    const int gemmerSocket = connectToServer();

    if(gemmerSocket < 0)
    {
        sendHttpSvar(browserSocket, "502 Bad Gateway", "kunne ikke ofrbinde til gemmeren");
        close (browserSocket);
        return;
    }

    if (!sendAlt(gemmerSocket, header))
    {
        close(browserSocket);
        close(gemmerSocket);
        return;
    }

    std::cout << "WebSocket-tunnel til gemmeren er oprettet"
            << std::endl;

    std::thread tilGemmer(
        &Client::forward,
        this,
        browserSocket,
        gemmerSocket
    );
    forward(gemmerSocket, browserSocket);
    tilGemmer.join();
    close(browserSocket);
    close(gemmerSocket);
}


void Client::clientRun()
{
    int lytteSocket = socket(AF_INET, SOCK_STREAM, 0);
    if (lytteSocket < 0)
    {
        perror("socket");
        return;
    }
    int ja = 1;
    setsockopt(lytteSocket, SOL_SOCKET, SO_REUSEADDR, &ja, sizeof(ja));
    sockaddr_in lokalAdresse{};
    lokalAdresse.sin_family = AF_INET;
    lokalAdresse.sin_port = htons(9000);                                     // Lyt på søger-Pi  adrr, som browseren bruger.
    inet_pton(AF_INET, "172.16.15.2", &lokalAdresse.sin_addr);
    if (bind(lytteSocket, reinterpret_cast<sockaddr*>(&lokalAdresse),
             sizeof(lokalAdresse)) < 0)
    {
        perror("bind på søger-Pi");
        close(lytteSocket);
        return;
    }
    if (listen(lytteSocket, 8) < 0)
    {
        perror("listen");
        close(lytteSocket);
        return;
    }
    std::cout << "Søger lytter på 172.16.15.2:9000\n";
    while (true)
    {
        int browserSocket = accept(lytteSocket, nullptr, nullptr);
        if (browserSocket < 0)
        {
            if (errno == EINTR)
                continue;
            perror("accept");
            break;
        }
        std::thread(&Client::handle_browser, this, browserSocket).detach();         // Browseren kan sende POST, mens WebSocket stadig er åben.
    }
    std::cout << "Søger lukker lytte-socket\n";
    close(lytteSocket);
}