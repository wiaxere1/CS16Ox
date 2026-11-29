#pragma once
#include "sdk.h"
namespace hooks {
    bool Install();
    void Remove();
    bool CreateMoveInstalled();
    bool PlayerMoveInstalled();
    bool ProcessEntityInstalled();
    void* SwapBuffersTarget();
}
