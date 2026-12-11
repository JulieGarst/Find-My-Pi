#include "../inc/soegerController.h"

int main()
{
    soegerController control;

    std::thread clientThread([&control]
                             { control.startClient(); });
    
    control.run();

    clientThread.join();

    return 0;
}
