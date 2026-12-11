#include "UWBDriver.h"
#include "DW1000registre.h"
#include <array>
#include <cstring>
#include <iostream>
#include <thread>
#include <type_traits>

using namespace std::chrono_literals;

constexpr uint32_t DEV_ID = 0xDECA0130;      // standard ID for alle DW1000-chips 
// constexpr uint16_t PAN_ID = 0xDECA;          // fælles netværks-ID. Sættes ens på moduler, der skal snakke sammen
constexpr uint16_t ANTENNA_DELAY = 16472;    // tid mellem antenne fanger signal og chip reagerer. Kalibreres mod en kendt afstand
constexpr size_t MAX_DATA_LEN = 128;         // største antal data-bytes i en SPI-overførsel
constexpr size_t MAX_HEADER_LEN = 3;         // SPI-headeren er 1-3 bytes
constexpr auto POLL_INTERVAL = 100us;        // pause mellem to læsninger af SYS_STATUS
constexpr auto TX_TIMEOUT = 30ms;            // en frame er sendt på under 1 ms

// SPI: header på 1-3 bytes efterfulgt af data
//   byte 0: bit 7 = skriv, bit 6 = sub-adresse følger, bit 5-0 = register
//   byte 1: bit 7 = en byte mere følger, bit 6-0 = sub-adressens 7 laveste bit
//   byte 2: sub-adressens 8 højeste bit
static size_t buildHeader(uint8_t *header, uint8_t reg, uint16_t subAddr, bool write)
{
    header[0] = (write ? 0b10000000 : 0b00000000) | (reg & 0b00111111);
    if (subAddr == 0)
        return 1;

    header[0] |= 0b01000000;
    header[1] = subAddr & 0b01111111;
    if (subAddr < 128)
        return 2;

    header[1] |= 0b10000000;
    header[2] = (subAddr >> 7) & 0b11111111;
    return 3;
}

bool UWBDriver::readRegister(uint8_t reg, uint8_t *dataOut, size_t len, uint16_t subAddr)
{
    if (dataOut == nullptr || len == 0 || len > MAX_DATA_LEN)
        return false;

    std::array<uint8_t, MAX_HEADER_LEN + MAX_DATA_LEN> tx{}, rx{};
    const size_t headerLen = buildHeader(tx.data(), reg, subAddr, false);

    if (!spi.transfer(tx.data(), rx.data(), headerLen + len))
        return false;

    std::memcpy(dataOut, rx.data() + headerLen, len);
    return true;
}

bool UWBDriver::writeRegister(uint8_t reg, const uint8_t *dataIn, size_t len, uint16_t subAddr)
{
    if (dataIn == nullptr || len == 0 || len > MAX_DATA_LEN)
        return false;

    std::array<uint8_t, MAX_HEADER_LEN + MAX_DATA_LEN> tx{}, rx{};
    const size_t headerLen = buildHeader(tx.data(), reg, subAddr, true);
    std::memcpy(tx.data() + headerLen, dataIn, len);

    return spi.transfer(tx.data(), rx.data(), headerLen + len);
}

// Samler bytes til et tal. bytes kan være mindre end sizeof(T), fx 5 til et tidsstempel
template <typename T>
bool UWBDriver::readValue(uint8_t reg, uint16_t subAddr, T &value, size_t bytes)
{
    static_assert(std::is_unsigned<T>::value, "readValue kræver en unsigned type");

    std::array<uint8_t, sizeof(T)> raw{};
    if (bytes > raw.size() || !readRegister(reg, raw.data(), bytes, subAddr))
        return false;

    value = 0;
    for (size_t i = 0; i < bytes; ++i)
        value |= static_cast<T>(raw[i]) << (8 * i);
    return true;
}

// Deler et tal op i bytes, mindste byte først
template <typename T>
bool UWBDriver::writeValue(uint8_t reg, uint16_t subAddr, T value)
{
    static_assert(std::is_unsigned<T>::value, "writeValue kræver en unsigned type");

    std::array<uint8_t, sizeof(T)> raw{};
    for (size_t i = 0; i < raw.size(); ++i)
        raw[i] = static_cast<uint8_t>(value >> (8 * i));
    return writeRegister(reg, raw.data(), raw.size(), subAddr);
}

// Polling: spørg chippen, til der er sket noget
// ønskede hændelser:   er frame sendt? læs t1 | t3 | t5 (sendframe())
//                      er der modtaget noget? fejl eller timeout (receiveframe())
//                      er modtagetidsstempel klar? læs t2 | t4 | t6 (receiveframe())
bool UWBDriver::waitForStatus(uint32_t mask, std::chrono::microseconds timeout, uint32_t &status)
{
    const auto deadline = std::chrono::steady_clock::now() + timeout;

    while (true)
    {
        if (!readValue<uint32_t>(REG_SYS_STATUS, 0, status))
            return false;   // SPI-fejl
        if (status & mask)
            return true;    // en af de ønskede hændelser er sket
        if (std::chrono::steady_clock::now() >= deadline)
            return false;   // timeout

        std::this_thread::sleep_for(POLL_INTERVAL);
    }
}

// init: køres hver gang programmet starter
bool UWBDriver::init(uint16_t shortAddr)
{
    // 1. Tjek at chippen svarer
    uint32_t devId = 0;
    if (!readValue<uint32_t>(REG_DEV_ID, 0, devId) || devId != DEV_ID)
    {
        std::cerr << "UWB init: forkert eller intet Device ID (laeste 0x" << std::hex
                  << devId << std::dec << ", forventede 0xdeca0130)." << std::endl;
        return false;
    }

    // 2. Software-reset
    bool ok = true;
    ok &= writeValue<uint8_t>(REG_PMSC, SUB_PMSC_CTRL0, 0x01);     // systemur på krystallen
    ok &= writeValue<uint8_t>(REG_PMSC, SUB_PMSC_SOFTRESET, 0x00); // nulstil alt
    std::this_thread::sleep_for(1ms);
    ok &= writeValue<uint8_t>(REG_PMSC, SUB_PMSC_SOFTRESET, 0xF0); // slip reset
    std::this_thread::sleep_for(5ms);

    // 3. Indlæs LDE-mikrokoden (kræves for gyldige modtage-tidsstempler)
    ok &= writeValue<uint16_t>(REG_PMSC, SUB_PMSC_CTRL0, 0x0301);
    ok &= writeValue<uint16_t>(REG_OTP_IF, SUB_OTP_CTRL, 0x8000);
    std::this_thread::sleep_for(1ms);
    ok &= writeValue<uint16_t>(REG_PMSC, SUB_PMSC_CTRL0, 0x0200);

    // 4. Ret standardværdier (User Manual afsnit 2.5.5): kanal 5, 16 MHz PRF, 6,8 Mbit/s
    ok &= writeValue<uint32_t>(REG_CHAN_CTRL, 0, 0x21040055);
    ok &= writeValue<uint16_t>(REG_AGC_CTRL, SUB_AGC_TUNE1, 0x8870);
    ok &= writeValue<uint32_t>(REG_AGC_CTRL, SUB_AGC_TUNE2, 0x2502A907);

    // DRF_CONF tunet til 110 kbit/s + 4096 præambel (PAC 64)
    ok &= writeValue<uint16_t>(REG_DRX_CONF, SUB_DRX_TUNE0b, 0x000A);
    ok &= writeValue<uint16_t>(REG_DRX_CONF, SUB_DRX_TUNE1a, 0x0087);
    ok &= writeValue<uint16_t>(REG_DRX_CONF, SUB_DRX_TUNE1b, 0x0064);
    ok &= writeValue<uint32_t>(REG_DRX_CONF, SUB_DRX_TUNE2, 0x371A011D);
    ok &= writeValue<uint16_t>(REG_DRX_CONF, SUB_DRX_SFDTOC, 0x1001);
    ok &= writeValue<uint16_t>(REG_DRX_CONF, SUB_DRX_TUNE4H, 0x0028);

    // LDE (Leading Edge Detection) præambel kode 4, 16 MHz PRF
    ok &= writeValue<uint8_t>(REG_LDE_CTRL, SUB_LDE_CFG1, 0x6D);
    ok &= writeValue<uint16_t>(REG_LDE_CTRL, SUB_LDE_REPC, 0x0851);
    ok &= writeValue<uint16_t>(REG_LDE_CTRL, SUB_LDE_CFG2, 0x1607);
    ok &= writeValue<uint32_t>(REG_TX_POWER, 0, 0x48484848);
    ok &= writeValue<uint32_t>(REG_RF_CONF, SUB_RF_TXCTRL, 0x001E3FE3);
    ok &= writeValue<uint8_t>(REG_TX_CAL, SUB_TC_PGDELAY, 0xB5);
    ok &= writeValue<uint8_t>(REG_FS_CTRL, SUB_FS_PLLTUNE, 0xBE);

    //Slå smart TX Power fra (bit 18) og sæt RXM110K til (bit 22) for 110 kbit/s modtagelse
    uint32_t sysCfg = 0;
    ok &= readValue<uint32_t>(REG_SYS_CFG, 0, sysCfg);
    sysCfg |= (1u << 18) | (1u << 22); // DIS_STXP = 1, RXM110K = 1
    ok &= writeValue<uint32_t>(REG_SYS_CFG, 0, sysCfg);

    // 5. Egen adresse: bit 0-15 = short address, bit 16-31 = PAN ID
    const uint32_t panAdr = (static_cast<uint32_t>(PAN_ID) << 16) | shortAddr;
    ok &= writeValue<uint32_t>(REG_PANADR, 0, panAdr);

    // 6. Antenne-delay på sende- og modtagesiden
    ok &= writeValue<uint16_t>(REG_TX_ANTD, 0, ANTENNA_DELAY);
    ok &= writeValue<uint16_t>(REG_LDE_CTRL, SUB_LDE_RXANTD, ANTENNA_DELAY);

    // 7. Ryd gamle flag (skriv 1 for at rydde)
    ok &= writeValue<uint32_t>(REG_SYS_STATUS, 0, 0xFFFFFFFF);

    // 8. Bekræft at adressen sidder i chippen
    uint32_t readBack = 0;
    if (!ok || !readValue<uint32_t>(REG_PANADR, 0, readBack) || readBack != panAdr)
    {
        std::cerr << "UWB init: opsaetningen blev ikke gemt i chippen." << std::endl;
        return false;
    }
    return true;
}

// Sender radiosignal med UWB
// sender en frame og henter sendetidsstemplet
bool UWBDriver::sendFrame(const uint8_t *data, size_t len, bool expectResponse, uint64_t &txTime)
{
    if (data == nullptr || len == 0 || len > MAX_FRAME_LEN)
        return false;

    // 1. Læg framen i sendebufferen, og skriv længden (inkl. 2 CRC-bytes) i de
    //    10 nederste bit af TX_FCTRL. Resten af registret bevares.
    uint32_t fctrl = 0;
    if (!writeRegister(REG_TX_BUFFER, data, len, 0) ||
        !readValue<uint32_t>(REG_TX_FCTRL, 0, fctrl))
        return false;

    // Ryd længde (bit 0-9), bitrate (bit 13-14) og præambellængde (bit 18-21)
    fctrl &= ~(0x3FFu | (0x03u << 13) | (0x0Fu << 18));

    // Sæt længde + 110 kbit/s (0 << 13) + 4096 præambel (0x0C << 18)
    fctrl |= static_cast<uint32_t>(len + 2) | (0x00u << 13) | (0x03u << 18);

    if (!writeValue<uint32_t>(REG_TX_FCTRL, 0, fctrl))
        return false;

    // 2. Ryd gamle flag, og start sendingen
    const uint8_t command = expectResponse ? (SYS_CTRL_TXSTRT | SYS_CTRL_WAIT4RESP)
                                           : SYS_CTRL_TXSTRT;
    if (!writeValue<uint32_t>(REG_SYS_STATUS, 0, SYS_STATUS_ALL_TX | SYS_STATUS_ALL_RX) ||
        !writeValue<uint8_t>(REG_SYS_CTRL, 0, command))
        return false;

    // 3. Poll, til framen er sendt
    uint32_t status = 0;
    if (!waitForStatus(SYS_STATUS_TXFRS, TX_TIMEOUT, status))
    {
        stopReceive();
        return false;
    }

    // 4. Ryd sende-flagene, og hent tidsstemplet (5 bytes)
    return writeValue<uint32_t>(REG_SYS_STATUS, 0, SYS_STATUS_ALL_TX) &&
           readValue<uint64_t>(REG_TX_TIME, 0, txTime, 5);
}

// Tænder modtagerens antenne og rydder gamle modtageflag og tænder modtageren
bool UWBDriver::startReceive()
{
    return writeValue<uint32_t>(REG_SYS_STATUS, 0, SYS_STATUS_ALL_RX) && // ryd gamle flag
           writeValue<uint16_t>(REG_SYS_CTRL, 0, SYS_CTRL_RXENAB);
}

// Efter en modtagefejl skal modtageren nulstilles, ellers kan næste tidsstempel blive forkert
void UWBDriver::resetReceiver()
{
    writeValue<uint8_t>(REG_PMSC, SUB_PMSC_SOFTRESET, 0xE0); // nulstil kun modtageren
    writeValue<uint8_t>(REG_PMSC, SUB_PMSC_SOFTRESET, 0xF0); // slip reset
    writeValue<uint32_t>(REG_SYS_STATUS, 0, SYS_STATUS_ALL_RX);
}

// Slukker modtagerens antenne
void UWBDriver::stopReceive()
{
    writeValue<uint8_t>(REG_SYS_CTRL, 0, SYS_CTRL_TRXOFF);
    resetReceiver();
}

// Henter data fra UWB måling
// venter på en frame og henter dens indhold og modtagetidsstempel
bool UWBDriver::receiveFrame(uint8_t *data, size_t maxLen, size_t &len, uint64_t &rxTime,
                             std::chrono::milliseconds timeout)
{
    if (data == nullptr || maxLen == 0)
        return false;

    const auto deadline = std::chrono::steady_clock::now() + timeout;

    while (true)
    {
        // 1. Poll, til der er modtaget en frame, sket en fejl, eller tiden er gået
        const auto remaining = std::chrono::duration_cast<std::chrono::microseconds>(
            deadline - std::chrono::steady_clock::now());

        uint32_t status = 0;
        if (remaining.count() <= 0 ||
            !waitForStatus(SYS_STATUS_RXFCG | SYS_STATUS_ALL_RX_ERR | SYS_STATUS_ALL_RX_TO,
                           remaining, status))
        {
            stopReceive();
            return false; // timeout
        }

        // 2. God frame: hent længde, indhold og tidsstempel
        if (status & SYS_STATUS_RXFCG)
        {
            // Tidsstemplet er først gyldigt, når LDEDONE er sat
            if (!(status & SYS_STATUS_LDEDONE))
                waitForStatus(SYS_STATUS_LDEDONE, 2ms, status);

            uint32_t finfo = 0;
            bool ok = (status & SYS_STATUS_LDEDONE) && readValue<uint32_t>(REG_RX_FINFO, 0, finfo);

            const size_t frameLen = finfo & 0x7F; // inkl. 2 CRC-bytes
            ok = ok && frameLen > 2 && frameLen - 2 <= maxLen;

            if (ok)
            {
                len = frameLen - 2;
                ok = readRegister(REG_RX_BUFFER, data, len, 0) &&
                     readValue<uint64_t>(REG_RX_TIME, 0, rxTime, 5);
            }

            writeValue<uint32_t>(REG_SYS_STATUS, 0, SYS_STATUS_ALL_RX_GOOD);
            if (ok)
                return true;
        }

        // 3. Fejl eller ubrugelig frame: nulstil modtageren, og lyt videre
        resetReceiver();
        if (!startReceive())
            return false;
    }
}