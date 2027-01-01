#include "companion/Main.h"

#include "companion/core/MainManager.h"

#include <ll/api/mod/RegisterHelper.h>

namespace companion {

Main& Main::getInstance() {
    static Main instance;
    return instance;
}

bool Main::load() {
    getSelf().getLogger().info("The mod is loading...");

    if (auto res = MainManager::initModWhileLoading(getSelf()); !res) {
        getSelf().getLogger().error("Failed to initialize the mod during loading:");

        res.error().log(getSelf().getLogger());
        return false;
    }

    getSelf().getLogger().info("The mod has been successfully loaded!");
    return true;
}

bool Main::enable() {
    getSelf().getLogger().info("The mod is enabling...");

    if (auto res = MainManager::initModWhileEnabling(getSelf()); !res) {
        getSelf().getLogger().error("Failed to enable the mod:");

        res.error().log(getSelf().getLogger());
        return false;
    }

    getSelf().getLogger().info("The mod has been successfully enabled!");

    getSelf().getLogger().info("Author: t.me/LordBombardir");
    return true;
}

bool Main::disable() {
    getSelf().getLogger().info("The mod is disabling...");

    if (auto res = MainManager::disableMod(); !res) {
        getSelf().getLogger().error("Failed to disable the mod:");

        res.error().log(getSelf().getLogger());
        return false;
    }

    getSelf().getLogger().info("The mod has been successfully disabled.");
    return true;
}

} // namespace companion

LL_REGISTER_MOD(companion::Main, companion::Main::getInstance());
