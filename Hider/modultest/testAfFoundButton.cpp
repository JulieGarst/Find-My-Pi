#include "../inc/foundButton.h"

#include <iostream>
#include <stdexcept>

int main()
{
    try
    {
        foundButton button;   // konstruktør: open + ioctl

        // Vent på 3 tryk – tester at waitforButtonPressed() kan kaldes flere gange
        for (int i = 1; i <= 3; ++i)
        {
            std::cout << "Tryk " << i << " af 3 – tryk på knappen...\n";

            if (button.waitforButtonPressed())
            {
                std::cout << "OK: tryk " << i << " registreret\n\n";
            }
            else
            {
                std::cout << "FEJL: waitforButtonPressed() returnerede false\n";
                return 1;
            }
        }

        std::cout << "Test bestået\n";
    }   // destruktør kaldes her: close(req.fd) + close(fd)
    catch (const std::exception& e)
    {
        std::cout << "FEJL i konstruktør: " << e.what() << "\n";
        return 1;
    }

    return 0;
}