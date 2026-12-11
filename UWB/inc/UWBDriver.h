#pragma once
#include "SPIDriver.h"
#include <chrono>
#include <cstddef>
#include <cstdint>

class UWBDriver
{
private:
    SPIDriver &spi;

    // læser/skriver direkte i registre med evt. subadresse offset i registret
    bool readRegister(uint8_t reg, uint8_t *dataOut, size_t len, uint16_t subAddr);
    bool writeRegister(uint8_t reg, const uint8_t *dataIn, size_t len, uint16_t subAddr);

    // template for at oversættelsen kan fungere for forskellige uint-størrelser
    // oversætter little endian format til tal - array af bytes med least significant først sammensættes til enkelt tal
    template <typename T>
    bool readValue(uint8_t reg, uint16_t subAddr, T &value, size_t bytes = sizeof(T));

    // oversætter et tal til little endian - tal deles op i array af bytes med least significant først 
    template <typename T>
    bool writeValue(uint8_t reg, uint16_t subAddr, T value);
    
    // Polling: læser SYS_STATUS, indtil en af bittene i mask er sat, eller tiden er gået
    bool waitForStatus(uint32_t mask, std::chrono::microseconds timeout, uint32_t &status);

    void stopReceive();   // sluk sender/modtager og nulstil modtageren
    void resetReceiver(); // nulstil modtageren efter fejl

public:
    static constexpr size_t MAX_FRAME_LEN = 125; // data-bytes i en frame (uden de 2 CRC-bytes)

    explicit UWBDriver(SPIDriver &spi_driver) : spi(spi_driver) {}

    // copy constructor og copy assignment operator forbydes,
    // så et UWBDriver-objekt ikke kopieres ved en fejl, fx hvis & glemmes i en parameter
    UWBDriver(const UWBDriver &) = delete;
    UWBDriver &operator=(const UWBDriver &) = delete;

    // Sætter chippen op. Kaldes hver gang programmet starter.
    // shortAddr = modulets egen adresse (fx 1 på Gemmer, 2 på Søger)
    bool init(uint16_t shortAddr);

    // Sender en frame med UWB og venter, til den er sendt.
    // expectResponse = true: chippen tænder selv modtageren lige efter sendingen.
    // txTime = chippens tidsstempel for sendingen (40 bit).
    bool sendFrame(const uint8_t *data, size_t len, bool expectResponse, uint64_t &txTime);

    // Tænder modtageren. Bruges, når man vil lytte uden at have sendt først.
    bool startReceive();

    // Venter på en frame (modtageren skal være tændt). Returnerer true, når en frame
    // med korrekt CRC er modtaget; false ved timeout eller SPI-fejl. Efter kaldet er modtageren slukket.
    // rxTime = chippens tidsstempel for modtagelsen (40 bit).
    bool receiveFrame(uint8_t *data, size_t maxLen, size_t &len, uint64_t &rxTime,
                      std::chrono::milliseconds timeout);
};