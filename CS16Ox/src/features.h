#pragma once
#include "sdk.h"
namespace features {
    void OnCreateMove(sdk::UserCmd* cmd, bool& sendPacket);
    void OnDraw(const sdk::Screen& s);
}
