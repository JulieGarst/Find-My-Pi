#include "UWBModule.h"
#include <thread>

using namespace std::chrono_literals;

static uint16_t ownAddress(UWBRole role) {
    return (role == UWBRole::Gemmer) ? ADDR_GEMMER : ADDR_SOEGER;
}

static uint16_t peerAddress(UWBRole role) {
    return (role == UWBRole::Gemmer) ? ADDR_SOEGER : ADDR_GEMMER;
}

UWBModule::UWBModule(UWBRole r) :
    role(r),
    driver(spi),
    ranging(driver, ownAddress(r), peerAddress(r))
    {}

bool UWBModule::init() {
    return driver.init(ownAddress(role));
}

bool UWBModule::measurement() {
    Timestamps local;
    if(!ranging.measure(local)) {
        return false;
    }
    std::lock_guard<std::mutex> lock(tsMutex);
    latest = local;
    return true;
}

void UWBModule::getLatest(Timestamps &ts) {
    std::lock_guard<std::mutex> lock(tsMutex);
    ts = latest;
}

// kører den relevante hjælpefunktion afhængigt af modulets rolle
void UWBModule::UWBRun(std::atomic<bool> &runThread) {
    if(role == UWBRole::Gemmer) {
        while(runThread) {
            measurement();
            std::this_thread::sleep_for(100ms);
        }
    }

    if(role == UWBRole::Soeger) {
        while(runThread) {
            ranging.respond(100ms);
        }
    }
}