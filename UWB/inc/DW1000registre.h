#pragma once
#include <cstdint>

// Registre, sub-adresser og bit i DW1000 (UWB Click).
// Kilde: DW1000 User Manual. REG_ = registernummer, SUB_ = offset inde i registret.

// ---------- Projektets netværk ----------
constexpr uint16_t PAN_ID = 0xDECA; // fælles netværks-ID for Gemmer og Søger

// ---------- Registre ----------
constexpr uint8_t REG_DEV_ID = 0x00;            // Device ID
constexpr uint8_t REG_PANADR = 0x03;            // PAN-ID og UWB chippens short address
constexpr uint8_t REG_SYS_CFG = 0x04;           // System config (styrer bl.a. frame check, auto-ack og auto-retry)
constexpr uint8_t REG_TX_FCTRL = 0x08;          // Transmit frame control (indstillinger for UWB frames)
constexpr uint8_t REG_TX_BUFFER = 0x09;         // Transmit frame buffer (indeholder valideringsdata)
constexpr uint8_t REG_SYS_CTRL = 0x0D;          // System control (se længere nede)
constexpr uint8_t REG_SYS_STATUS = 0x0F;        // System status (se længere nede)
constexpr uint8_t REG_RX_FINFO = 0x10;          // Receive frame info (hvor lang modtagen frame er)
constexpr uint8_t REG_RX_BUFFER = 0x11;         // Receive frame buffer (indeholder valideringsdata)
constexpr uint8_t REG_RX_TIME = 0x15;           // Receive time (tidsstempler for receive)
constexpr uint8_t REG_TX_TIME = 0x17;           // Transmit time (tidsstempler for transmit)
constexpr uint8_t REG_TX_ANTD = 0x18;           // Register for antenne delay 
constexpr uint8_t REG_TX_POWER = 0x1E;          // Transmit power control (signal intensitet)
constexpr uint8_t REG_CHAN_CTRL = 0x1F;         // Channel control (styrer kanal)

constexpr uint8_t REG_AGC_CTRL = 0x23;          // Automatic gain control config (styrer gain)
constexpr uint16_t SUB_AGC_TUNE1 = 0x04;        // tuning register 1 (afhænger af PRF)
constexpr uint16_t SUB_AGC_TUNE2 = 0x0C;        // tuning register 2 (skal have en bestemt værdi)

constexpr uint8_t REG_DRX_CONF = 0x27;          // Digital receiver config (leder efter preamble og synkroniserer derefter)
constexpr uint16_t SUB_DRX_TUNE2 = 0x08;        // tuning register 1 (afhænger af PRF)
constexpr uint16_t SUB_DRX_TUNE0b = 0x02;       // tuning register 0b (afhænger af data rate)
constexpr uint16_t SUB_DRX_TUNE1a = 0x04;       // tuning register 1a (afhænger af PRF)
constexpr uint16_t SUB_DRX_TUNE1b = 0x06;       // tuning register 1b (afhænger af preamblelængde)
constexpr uint16_t SUB_DRX_SFDTOC = 0x20;       // SFD timeout count (hvor mange symbolers tid der går før timeout)
constexpr uint16_t SUB_DRX_TUNE4H = 0x26;       // afhænger af preamblelængde (64 eller længere)

constexpr uint8_t REG_RF_CONF = 0x28;           // Analog RF config (sender og modtager radiosignaler)
constexpr uint16_t SUB_RF_TXCTRL = 0x0C;        // RF transmit control (afhænger af channel)

constexpr uint8_t REG_TX_CAL = 0x2A;            // Transmit calibration (kalibrerer for bredden af pulser)
constexpr uint16_t SUB_TC_PGDELAY = 0x0B;       // Transmitter calibration pulse generator delay (afhænger af channel)

constexpr uint8_t REG_FS_CTRL = 0x2B;           // Frequency synthesizer control (ganger krystallens frekvens op)
constexpr uint16_t SUB_FS_PLLTUNE = 0x0B;       // Frequency synthesizer phase locked loop tuning register (afhænger af channel)

constexpr uint8_t REG_OTP_IF = 0x2D;            // One time programmable memory interface (styrer chippenns programerbare hukommelse)
constexpr uint16_t SUB_OTP_CTRL = 0x06;         // One time programmable memory control (bit 15 sættes - kører LDE-algoritme)

constexpr uint8_t REG_LDE_CTRL = 0x2E;          // Leading edge detection control block (finder tidspunkt for signalankomst)
constexpr uint16_t SUB_LDE_CFG1 = 0x0806;       // LDE config register 1 (behandler signalstøj)
constexpr uint16_t SUB_LDE_RXANTD = 0x1804;     // LDE Receive antenna delay config (skal bruge antenne delay)
constexpr uint16_t SUB_LDE_CFG2 = 0x1806;       // LDE config register 2 (afhænger af PRF)
constexpr uint16_t SUB_LDE_REPC = 0x2804;       // LDE replica coefficient config (afhænger af preamble)

constexpr uint8_t REG_PMSC = 0x36;              // Power management and system control block 
constexpr uint16_t SUB_PMSC_CTRL0 = 0x00;       // Control register 0 (styrer krystallen og urene)
constexpr uint16_t SUB_PMSC_SOFTRESET = 0x03;   // øverste byte af PMSC_CTRL0 (bruges til soft reset)

// ---------- SYS_CTRL (0x0D): kommandoer til sender og modtager ----------
constexpr uint8_t SYS_CTRL_TXSTRT = 0x02;               // bit 1: start sending
constexpr uint8_t SYS_CTRL_TRXOFF = 0x40;               // bit 6: sluk sender og modtager
constexpr uint8_t SYS_CTRL_WAIT4RESP = 0x80;            // bit 7: tænd modtageren efter sending
constexpr uint16_t SYS_CTRL_RXENAB = 0x0100;            // bit 8: tænd modtageren

// ---------- SYS_STATUS (0x0F): hvad der er sket ----------
constexpr uint32_t SYS_STATUS_TXFRS = 0x00000080;       // bit 7:  frame sendt
constexpr uint32_t SYS_STATUS_LDEDONE = 0x00000400;     // bit 10: modtagetidsstemplet er klar
constexpr uint32_t SYS_STATUS_RXFCG = 0x00004000;       // bit 14: frame modtaget, CRC ok
constexpr uint32_t SYS_STATUS_ALL_TX = 0x000000F8;      // alle sende-flag (bit 3-7)
constexpr uint32_t SYS_STATUS_ALL_RX_GOOD = 0x00006F00; // alle flag ved en god modtagelse
constexpr uint32_t SYS_STATUS_ALL_RX_ERR = 0x24059000;  // alle modtagefejl (CRC, header, SFD ...)
constexpr uint32_t SYS_STATUS_ALL_RX_TO = 0x00220000;   // alle modtage-timeouts
constexpr uint32_t SYS_STATUS_ALL_RX = SYS_STATUS_ALL_RX_GOOD | SYS_STATUS_ALL_RX_ERR |
                                       SYS_STATUS_ALL_RX_TO;