#ifndef GAME_DATA_H
#define GAME_DATA_H

#include "../../UWB/inc/Timestamps.h"

class gameData{
    private:
    double distanceData = 0.0;
    double x1 = 0.0;
    double x2 = 0.0;
    double y1 = 0.0;
    double y2 = 0.0;
    bool filterInitialized = false;

    double applyIIRFilter(double input);

    public:
    void ProcessData(const Timestamps& timestamps);
    double getDistanceData();
};

#endif