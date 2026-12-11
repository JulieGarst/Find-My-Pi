#ifndef GAME_STATUS_H
#define GAME_STATUS_H
#include <atomic>

class gameStatus
{
public:
    enum Status
    {
        INACTIVE,
        RUNNING,
        FOUND
    };
    gameStatus();
    void setStatus(Status s);
    Status getStatus() const;

    std::atomic<bool> activeGameSession;

private:
    std::atomic<Status> status;

};

#endif