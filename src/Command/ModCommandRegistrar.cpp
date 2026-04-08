#include "Command/ModCommandRegistrar.h"

#include "I18n/I18n.h"
#include "ll/api/command/CommandHandle.h"
#include "ll/api/command/CommandRegistrar.h"
#include "ll/api/event/EventBus.h"
#include "ll/api/event/command/ServerCommandRegisterEvent.h"
#include "mc/server/commands/CommandOrigin.h"
#include "mc/server/commands/CommandOutput.h"
#include "mc/server/commands/CommandPermissionLevel.h"
#include "mod/Entry.h"
#include "mod/Global.h"

namespace my_mod {

ModCommandRegistrar& ModCommandRegistrar::getInstance() {
    static ModCommandRegistrar instance;
    return instance;
}

bool ModCommandRegistrar::registerAll() {
    if (mServerCommandRegisterListener) {
        return true;
    }

    auto& bus = ll::event::EventBus::getInstance();
    mServerCommandRegisterListener =
        bus.emplaceListener<ll::event::ServerCommandRegisterEvent>([this](ll::event::ServerCommandRegisterEvent&) {
            if (!registerCommands()) {
                logger.error(tr("command.register_failed", "redstonelimiter"));
            }
        });

    if (!mServerCommandRegisterListener) {
        logger.error(tr("command.register_failed", "ServerCommandRegisterEvent"));
        return false;
    }

    logger.info(tr("event.registered", "ServerCommandRegisterEvent"));
    return true;
}

void ModCommandRegistrar::unregisterAll() {
    if (!mServerCommandRegisterListener) {
        return;
    }

    ll::event::EventBus::getInstance().removeListener<ll::event::ServerCommandRegisterEvent>(
        mServerCommandRegisterListener
    );
    mServerCommandRegisterListener.reset();
    mCommandsRegistered = false;
    logger.info(tr("event.unregistered", "ServerCommandRegisterEvent"));
}

bool ModCommandRegistrar::registerCommands() {
    if (mCommandsRegistered) {
        return true;
    }

    auto& registrar = ll::command::CommandRegistrar::getServerInstance();
    auto& command   = registrar.getOrCreateCommand(
        "redstonelimiter",
        "Manage RedstoneLimiter",
        CommandPermissionLevel::GameDirectors
    );

    command.alias("rsl");

    command.overload().text("reload").execute([](CommandOrigin const&, CommandOutput& output) {
        if (!Entry::getInstance().reloadConfig()) {
            output.error(tr("command.reload.failed"));
            return;
        }

        output.success(tr("command.reload.success"));
    });

    command.overload().execute([](CommandOrigin const&, CommandOutput& output) {
        output.success(tr("command.reload.usage"));
    });

    mCommandsRegistered = true;
    logger.info(tr("command.registered", "redstonelimiter"));
    return true;
}

} // namespace my_mod
