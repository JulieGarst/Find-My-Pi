#include "../inc/gemmerController.h"
#include "../inc/foundButton.h"

#include <thread>

//Tilføjet til gemmercontroller under test af server uden rigtige UWB målinger
Timestamps lavFalskeTimestamps(double distance_m)
{
    constexpr double c = 0.000299792458;        // m/ps
    constexpr uint64_t reply = 19'169'280;   // 300 µs i ticks (ikke 300'000'000)
    uint64_t tof = static_cast<uint64_t>(std::llround(distance_m / c / 15.6500400641));

    Timestamps ts;
    ts.t1 = 1'000'000;
    ts.t2 = ts.t1 + tof;
    ts.t3 = ts.t2 + reply;
    ts.t4 = ts.t3 + tof;
    ts.t5 = ts.t4 + reply;
    ts.t6 = ts.t5 + tof;
    return ts;

}

//Den indre while-løkke i gameController run() ved denne test:
while (gamestatus.getStatus() == gameStatus::Status::RUNNING)
{
    t = lavFalskeTimestamps(fakeDistance);   // i stedet for readNewTimestamps(t)
    gamedata.ProcessData(t);
    handler.sendData(gamedata.getDistanceData());

    fakeDistance -= 0.5;                     // søgeren kommer tættere på
    if (fakeDistance < 0.5) fakeDistance = 10.0;

    std::this_thread::sleep_for(std::chrono::seconds(1));
}


int main() {
    gemmerController control;

    std::thread serverThread([&control] {
        control.startServer();
    });

    serverThread.join();
    return 0;
}

