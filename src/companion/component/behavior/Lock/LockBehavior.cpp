#include "companion/component/behavior/Lock/LockBehavior.h"

#include "companion/component/behavior/Lock/LockBlockData.h"
#include "companion/component/behavior/Lock/LockKeyMatcher.h"
#include "companion/component/structs/ItemPredicate.h"

#include <mc/network/packet/PlaySoundPacket.h>
#include <mc/network/packet/SetTitlePacket.h>
#include <mc/world/DataDrivenBlockContainer.h>
#include <mc/world/actor/player/Player.h>
#include <mc/world/item/ItemStack.h>
#include <mc/world/level/BlockSource.h>
#include <mc/world/level/GameType.h>
#include <mc/world/level/block/actor/BlockActor.h>
#include <mc/world/level/block/actor/ChestBlockActor.h>
#include <mc/world/level/block/actor/component/ContainerBlockActorComponent.h>
#include <mc/world/level/block/actor/component/IVanillaMainBlockActorComponent.h>

#include <cmath>
#include <limits>

namespace companion {
namespace {

bool rejects(BlockActor const& actor, ItemStackBase const& key) {
    auto raw = LockBlockData::get(&actor);
    if (!raw) return false;

    auto predicate = ItemPredicate::parse(*raw);
    return !predicate || !LockKeyMatcher::matches(*predicate, key);
}

void sendDenial(Player& player) {
    // This stock key is just "Locked" in the Bedrock 26.51 locale files.
    // TextObject translation happens on the receiving client's own locale.
    SetTitlePacket title(
        SetTitlePacketPayload::TitleType::ActionbarTextObject,
        std::string{R"({"rawtext":[{"text":"§c"},{"translate":"chalkboardScreen.locked"}]})"},
        std::nullopt
    );
    title.mSerializationMode = SerializationMode::ManualOnly;

    player.sendNetworkPacket(title);

    auto const& position = player.getPosition();

    auto encode = [](float value) -> std::optional<int> {
        double const scaled = static_cast<double>(value) * 8.0;
        if (!std::isfinite(scaled) || scaled < std::numeric_limits<int>::min()
            || scaled > std::numeric_limits<int>::max()) {
            return std::nullopt;
        }

        return static_cast<int>(scaled);
    };

    auto const x = encode(position.x), y = encode(position.y), z = encode(position.z);
    if (!x || !y || !z) return;

    PlaySoundPacket sound;
    sound.mName                     = "random.click";
    sound.mPos                      = BlockPos{*x, *y, *z};
    sound.mVolume                   = 1.0f;
    sound.mPitch                    = 0.5f;
    sound.mLoopCount                = 0;
    sound.mBypassListenerRangeCheck = false;
    sound.mSerializationMode        = SerializationMode::ManualOnly;
    player.sendNetworkPacket(sound);
}

} // namespace

bool LockBehavior::isContainer(BlockActor const& actor) {
    if (auto const* component = actor._getMainComponent(); component && component->getContainer()) return true;
    return actor.mContainer && actor.mContainer->mContainer;
}

bool LockBehavior::blocksInteraction(Player& player, BlockPos const& position) {
    if (player.mRemoved || player.getPlayerGameType() == GameType::Spectator) return false;

    auto const* actor = player.getDimensionBlockSource().getBlockEntity(position);
    if (!actor || !isContainer(*actor)) return false;

    bool denied = false;
    try {
        auto const& key = player.getSelectedItem(); // Always the main hand, including offhand interactions.

        denied = rejects(*actor, key);
        if (actor->getType() == BlockActorType::Chest) {
            auto const* paired = static_cast<ChestBlockActor const&>(*actor).mLargeChestPaired;
            if (paired && paired != actor) {
                denied = rejects(*paired, key) || denied;
            }
        }
    } catch (...) {
        denied = true;
    }

    if (denied && !player.isClientSide()) {
        try {
            sendDenial(player);
        } catch (...) { /* Feedback failure must not grant access. */
        }
    }

    return denied;
}

} // namespace companion
