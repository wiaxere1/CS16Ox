#pragma once
#include "sdk.h"
namespace features {
    void OnCreateMove(sdk::UserCmd* cmd, bool& sendPacket);
    void OnPlayerMove(void* ppmove, int server);
    void OnDraw(const sdk::Screen& s);
    int LastPlayerCount();
    int LocalIndex();
    int LocalTeam();
    bool CreateMoveActive();
    float LastPunchX();
    float LastPunchY();
}
