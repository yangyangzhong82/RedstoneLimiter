#include "ll/api/memory/Hook.h"
#include "mod/Global.h"
#include "mc/_HeaderOutputPredefine.h"
#include "mc/world/level/BlockSource.h"
#include "mc/world/redstone/circuit/CircuitSystem.h"
#include <array>
#include <cstdint>

namespace my_mod {

namespace {

std::array<std::int64_t, 3> gDimensionEvaluateCounters{};

[[nodiscard]] RedstoneDimensionRule const& getDimensionRule(DimensionType dimensionId) {
    if (dimensionId == 1) {
        return config.redstoneDimensions.nether;
    }
    if (dimensionId == 2) {
        return config.redstoneDimensions.theEnd;
    }
    return config.redstoneDimensions.overworld;
}

[[nodiscard]] int getEffectiveInterval(RedstoneDimensionRule const& rule) {
    return rule.intervalTicks <= 1 ? 1 : rule.intervalTicks;
}

[[nodiscard]] int getEffectiveActiveTicks(RedstoneDimensionRule const& rule, int interval) {
    if (rule.activeTicks <= 0) {
        return 0;
    }
    if (rule.activeTicks >= interval) {
        return interval;
    }
    return rule.activeTicks;
}

[[nodiscard]] size_t getDimensionIndex(DimensionType dimensionId) {
    if (dimensionId == 1) {
        return 1;
    }
    if (dimensionId == 2) {
        return 2;
    }
    return 0;
}

[[nodiscard]] bool shouldEvaluate(BlockSource* region) {
    if (region == nullptr) {
        return true;
    }

    auto const  dimensionId = region->getDimensionId();
    auto const& rule        = getDimensionRule(dimensionId);
    const int   interval    = getEffectiveInterval(rule);
    const int   activeTicks = getEffectiveActiveTicks(rule, interval);

    if (!rule.enable || activeTicks >= interval) {
        return true;
    }
    if (activeTicks <= 0) {
        return false;
    }

    auto&      counter = gDimensionEvaluateCounters[getDimensionIndex(dimensionId)];
    const auto current = counter++;
    auto       phase   = static_cast<std::int64_t>(rule.phaseOffset) % interval;
    if (phase < 0) {
        phase += interval;
    }

    const auto slot = (current - phase + interval) % interval;
    return slot < activeTicks;
}

} // namespace

} // namespace my_mod


LL_AUTO_TYPE_INSTANCE_HOOK(
    HookCircuitSystemEvaluate,
    ll::memory::HookPriority::Normal,
    CircuitSystem,
    &CircuitSystem::evaluate,
    void,
    BlockSource* region
) {
    if (!my_mod::shouldEvaluate(region)) {
        return;
    }

    origin(region);
}
