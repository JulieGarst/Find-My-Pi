#pragma once

#include "SPIDriver.h"
#include "UWBDriver.h"
#include "UWBRanging.h"

#include <chrono>
#include <cstdint>
#include <mutex>
#include <atomic>

// forskellige roller til de to RPier
enum class UWBRole {
    Gemmer,
    Soeger
};

// boundary klasse til interaktion med UWB systemet
class UWBModule {
    private:
        UWBRole role;
        SPIDriver spi;
        UWBDriver driver;
        UWBRanging ranging;
        std::mutex tsMutex; // mutex til aflæsning og skrivning af tidsstempler
        Timestamps latest;  // lokal kopi af timestamps structen til

        bool measurement();                                     // hjælpefunktion til run() for gemmere

    public:
        explicit UWBModule(UWBRole role);       // instantierer alle underklasser

        bool init();                            // initialiserer UWB systemet
        void UWBRun(std::atomic<bool> &runThread); // begynd afstandsmåling (skal kaldes på nyt thread)
        void getLatest(Timestamps &ts);         // opdaterer timestamp struct i parameter med nyeste værdier
};
