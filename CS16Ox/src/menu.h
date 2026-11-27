#pragma once
#include "sdk.h"
namespace menu {
    void Init();
    void Draw(const sdk::Screen& s);
    bool WantsInput();
}
