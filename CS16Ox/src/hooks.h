#pragma once
namespace hooks {
    bool Install();
    void Remove();
    bool CreateMoveInstalled();
    bool PlayerMoveInstalled();
    void* SwapBuffersTarget();
}
