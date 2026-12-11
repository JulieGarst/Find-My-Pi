#include "gameData.h"
#include <cstdint>
#include <iostream>
#include <cmath>


void gameData::ProcessData(const Timestamps& timestamps){
    //tjekker om tidsværdierne ikke er invalide tal
    if (timestamps.t1 <= 0 || timestamps.t2 <= 0 || timestamps.t3 <= 0 || timestamps.t4 <= 0 || timestamps.t5 <= 0 || timestamps.t6 <= 0)
    {
        std::cout << "Fejl: Alle tidsværdier skal være positive." << std::endl;
        return;
    }

    //40 bit maske
   constexpr uint64_t MASK_40BIT = 0x000000FFFFFFFFFFULL;

    //træk fra i heltal og mask til 40 bit
    uint64_t T_round_G_raw = (timestamps.t4 - timestamps.t1) & MASK_40BIT;
    uint64_t T_reply_G_raw = (timestamps.t5 - timestamps.t4) & MASK_40BIT;
    uint64_t T_round_S_raw = (timestamps.t6 - timestamps.t3) & MASK_40BIT;
    uint64_t T_reply_S_raw = (timestamps.t3 - timestamps.t2) & MASK_40BIT;

    //konverter derefter til double
    double T_round_G = static_cast<double>(T_round_G_raw);
    double T_reply_G = static_cast<double>(T_reply_G_raw);
    double T_round_S = static_cast<double>(T_round_S_raw);
    double T_reply_S = static_cast<double>(T_reply_S_raw);

    //udregner ToF 
    double ToF = (T_round_G * T_round_S - T_reply_G *T_reply_S)/(T_round_G + T_round_S + T_reply_G + T_reply_S);
    
    //speed of light i ps
    constexpr double c = 0.000299792458; // m/ps

    //ganger 15.65ps på for at omregne fra tidstempler til actual distance
    constexpr double TICK_TO_PS = 15.6500400641;

    //distance udregning
    distanceData = c * ToF * TICK_TO_PS;
    //IIR filter
    distanceData = applyIIRFilter(distanceData);
    //sikrer at distance ikke er negativ
    if(distanceData < 0.0){
        distanceData = 0.0;
    }
    
};


double gameData::applyIIRFilter(double input){
    constexpr double cutoffHz = 0.5;
    constexpr double sampleRateHz = 10.0;
    constexpr double pi = 3.14159265358979323846;
    //normaliseret knækfrekvens
    const double normalizedCutoff = cutoffHz / (sampleRateHz / 2.0);
    //Bilineær transformation. [bI, aI] = butter(2, fc / (fs / 2), 'low');
    const double k = std::tan(pi * normalizedCutoff / 2.0);
    const double denominator = 1.0 + std::sqrt(2.0) * k + k * k;

    //Koefficienter for filteret udregnet: [bI, aI] = butter(ordenI, fc/(fs/2), 'low');
    //Giver output: bI = [0.0200833655642112 0.0401667311284225 0.0200833655642112]; aI = [1 -1.56101807580072 0.641351538057563];
    //input koefficienter
    const double b0 = k * k / denominator;
    const double b1 = 2.0 * b0;
    const double b2 = b0;
    //feedback koefficienter
    const double a1 = 2.0 * (k * k - 1.0) / denominator;
    const double a2 = (1.0 - std::sqrt(2.0) * k + k * k) / denominator;

    //returnerer input på første kørsel
    if (!filterInitialized)
    {
        x1 = input;
        x2 = input;
        y1 = input;
        y2 = input;
        filterInitialized = true;
        return input;
    }

    //difference-ligningen: y[n] = bI(1)*x[n] + bI(2)*x[n-1] + bI(3)*x[n-2] - aI(2)*y[n-1] - aI(3)*y[n-2]
    const double output =
        b0 * input + b1 * x1 + b2 * x2
        - a1 * y1 - a2 * y2;

    //opdaterer historik
    x2 = x1;
    x1 = input;
    y2 = y1;
    y1 = output;

    return output;
};

double gameData::getDistanceData(){
    return distanceData;
}