#pragma once

#include "ll/api/event/ListenerBase.h"

namespace my_mod {

class ModCommandRegistrar {
public:
    static ModCommandRegistrar& getInstance();

    bool registerAll();
    void unregisterAll();

private:
    bool registerCommands();

private:
    ll::event::ListenerPtr mServerCommandRegisterListener;
    bool                   mCommandsRegistered = false;
};

} // namespace my_mod
