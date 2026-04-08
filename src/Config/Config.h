#pragma once

#include "ll/api/io/LogLevel.h"
#include <string>

namespace my_mod {

struct RedstoneDimensionRule {
    bool enable        = true;
    int  intervalTicks = 2;
    int  activeTicks   = 1;
    int  phaseOffset   = 0;
};

struct RedstoneDimensionConfig {
    RedstoneDimensionRule overworld{};
    RedstoneDimensionRule nether{};
    RedstoneDimensionRule theEnd{};
};

struct Config {
    int                     version                  = 3;
    ll::io::LogLevel        logLevel                 = ll::io::LogLevel::Info;
    std::string             language                 = "en_US";
    bool                    exampleJoinMessageEnable = false;
    bool                    exampleJoinLogEnable     = false;
    RedstoneDimensionConfig redstoneDimensions{};
};

} // namespace my_mod
