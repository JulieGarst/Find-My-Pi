#pragma once

#include <cstdint>

// forskellige startværdier, så der ikke divideres med 0 i processData()
struct Timestamps
{
    uint64_t t1 = 1; // POLL sendt         (Gemmer)
    uint64_t t2 = 2; // POLL modtaget      (Søger)
    uint64_t t3 = 3; // RESPONSE sendt     (Søger)
    uint64_t t4 = 4; // RESPONSE modtaget  (Gemmer)
    uint64_t t5 = 5; // FINAL sendt        (Gemmer)
    uint64_t t6 = 6; // FINAL modtaget     (Søger)
};