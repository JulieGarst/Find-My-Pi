#pragma once
#include "UWBDriver.h"
#include "Timestamps.h"
#include <array>
#include <chrono>
#include <cstddef>
#include <cstdint>

// Modulernes adresser (skrives i chippen med UWBDriver::init)
constexpr uint16_t ADDR_GEMMER = 0x0001;
constexpr uint16_t ADDR_SOEGER = 0x0002;

class UWBRanging
{
private:
    using Frame = std::array<uint8_t, UWBDriver::MAX_FRAME_LEN>;

    UWBDriver &uwb;
    uint16_t myAddr;   // egen adresse
    uint16_t peerAddr; // modpartens adresse
    uint8_t seq = 0;   // sekvensnummer; tælles op for hver måling

    // Skriver de 10 header-bytes og returnerer længden
    size_t buildFrameHeader(Frame &frame, uint8_t type, uint8_t frameSeq) const;

    // Validering af besked
    bool isExpected(const Frame &frame, size_t len, uint8_t type) const;

    // Pakker et 40-bit tidsstempel ind i / ud af 5 bytes i en besked
    static void putTimestamp(Frame &frame, size_t pos, uint64_t t);
    static uint64_t getTimestamp(const Frame &frame, size_t pos);

public:
    UWBRanging(UWBDriver &driver, uint16_t ownAddress, uint16_t peerAddress);

    // Gemmer: kører én hel måling
    bool measure(Timestamps &ts);

    // Søger: venter højst timeout på en POLL frame og gennemfører sin halvdel
    bool respond(std::chrono::milliseconds timeout);
};
