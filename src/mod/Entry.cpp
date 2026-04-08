#include "mod/Entry.h"

#include "Command/ModCommandRegistrar.h"
#include "Config/ConfigManager.h"
#include "Event/EventRegistrar.h"
#include "I18n/I18n.h"
#include "ll/api/mod/RegisterHelper.h"
#include <filesystem>

namespace my_mod {
ll::io::Logger& logger = Entry::getInstance().getSelf().getLogger();
Config&         config = ConfigManager::getInstance().get();

namespace {

[[nodiscard]] char const* getDimensionName(int dimensionId) {
    switch (dimensionId) {
    case 1:
        return "nether";
    case 2:
        return "the_end";
    default:
        return "overworld";
    }
}

void logDimensionRule(int dimensionId, RedstoneDimensionRule const& rule) {
    if (!rule.enable) {
        logger.info(tr("redstone.dimension_limit_disabled", getDimensionName(dimensionId)));
        return;
    }

    if (rule.activeTicks >= rule.intervalTicks || rule.intervalTicks <= 1) {
        logger.info(tr("redstone.dimension_limit_unlimited", getDimensionName(dimensionId)));
        return;
    }

    if (rule.activeTicks <= 0) {
        logger.info(tr("redstone.dimension_limit_fully_blocked", getDimensionName(dimensionId)));
        return;
    }

    if (rule.intervalTicks > 1) {
        logger.info(
            tr(
                "redstone.dimension_limit_enabled",
                getDimensionName(dimensionId),
                rule.activeTicks,
                rule.intervalTicks,
                rule.phaseOffset
            )
        );
    }
}

} // namespace

Entry& Entry::getInstance() {
    static Entry instance;
    return instance;
}

bool Entry::load() {
    getSelf().getLogger().debug("Loading...");

    // 先初始化 I18n（使用默认语言）
    auto langPath = getSelf().getLangDir();
    if (!I18n::getInstance().load(langPath.string(), "zh_CN")) {
        logger.warn(tr("i18n.load_partial"));
    }

    if (!reloadConfig()) {
        getSelf().getLogger().error(tr("config.load_error"));
        return false;
    }

    if (!ModCommandRegistrar::getInstance().registerAll()) {
        return false;
    }

    logger.info(tr("plugin.loaded"));
    return true;
}

bool Entry::reloadConfig() {
    auto configPath = getSelf().getConfigDir();
    if (!std::filesystem::exists(configPath)) {
        std::filesystem::create_directories(configPath);
    }
    configPath /= "config.json";
    configPath.make_preferred();

    if (!ConfigManager::getInstance().load(configPath.string())) {
        return false;
    }

    I18n::getInstance().setLanguage(config.language);
    return true;
}

bool Entry::enable() {
    getSelf().getLogger().debug("Enabling...");
    if (!EventRegistrar::getInstance().registerAll()) {
        return false;
    }
    logDimensionRule(0, config.redstoneDimensions.overworld);
    logDimensionRule(1, config.redstoneDimensions.nether);
    logDimensionRule(2, config.redstoneDimensions.theEnd);
    logger.info(tr("plugin.enabled"));
    return true;
}

bool Entry::disable() {
    getSelf().getLogger().debug("Disabling...");
    EventRegistrar::getInstance().unregisterAll();
    ModCommandRegistrar::getInstance().unregisterAll();
    logger.info(tr("plugin.unloaded"));
    return true;
}

} // namespace my_mod

LL_REGISTER_MOD(my_mod::Entry, my_mod::Entry::getInstance());
