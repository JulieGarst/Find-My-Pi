#include "gameStatus.h"
#include <iostream>

// Oversætter status til tekst, så outputtet er læsbart
const char* statusTilTekst(gameStatus::Status s)
{
    switch (s)
    {
    case gameStatus::INACTIVE: return "INACTIVE";
    case gameStatus::RUNNING:  return "RUNNING";
    case gameStatus::FOUND:    return "FOUND";
    }
    return "UKENDT";
}

int main()
{
    gameStatus status;

    // Konstruktøren
    std::cout << "Efter konstruktoer:\n";
    std::cout << "  Status - forventet: INACTIVE, test: " << statusTilTekst(status.getStatus()) << "\n";
    std::cout << "  activeGameSession - forventet: false, test: " << std::boolalpha << status.activeGameSession << "\n\n";

    // setStatus() og getStatus()
    std::cout << "\nTest af setStatus() og getStatus():\n";
    status.setStatus(gameStatus::RUNNING);
    std::cout << " setStatus(RUNNING) - forventet: RUNNING, test: " << statusTilTekst(status.getStatus()) << "\n";

    status.setStatus(gameStatus::FOUND);
    std::cout << " setStatus(FOUND) - forventet: FOUND, test: " << statusTilTekst(status.getStatus()) << "\n";

    status.setStatus(gameStatus::INACTIVE);
    std::cout << " setStatus(INACTIVE) - forventet: INACTIVE, test: " << statusTilTekst(status.getStatus()) << "\n\n";

    return 0;
}