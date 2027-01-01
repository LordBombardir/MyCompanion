#include "companion/component/behavior/KineticWeapon/KineticSoundBehavior.h"

#include "companion/component/types/KineticWeaponComponent.h"
#include "companion/network/sound/ServerRangedSoundSession.h"

#include <mc/deps/ecs/WeakEntityRef.h>
#include <mc/network/packet/PlaySoundPacket.h>
#include <mc/world/actor/ActorSoundIdentifier.h>
#include <mc/world/actor/player/Player.h>
#include <mc/world/item/ItemStack.h>
#include <mc/world/level/Level.h>
#include <mc/world/level/dimension/Dimension.h>

#include <algorithm>
#include <cmath>
#include <limits>
#include <vector>

namespace companion {

std::optional<SoundEvent> KineticSoundBehavior::hitSound(Actor& owner) noexcept {
    try {
        if (owner.isClientSide() || owner.mRemoved) return std::nullopt;

        auto const  ownerRef = owner.getEntityContext().getWeakRef();
        auto const& stack = owner.isPlayer() ? *static_cast<Player&>(owner).mItemInUse->mItem : owner.getCarriedItem();

        auto alive = ownerRef.tryUnwrap();
        if (!alive || &*alive != &owner || alive->mRemoved || stack.isNull()) return std::nullopt;

        auto const config = KineticWeaponComponent::get(stack);
        return config ? config->mHitSound : std::nullopt;
    } catch (...) {
        return std::nullopt;
    }
}

std::optional<std::string> KineticSoundBehavior::resourceName(SoundEvent const& sound) {
    if (auto const* text = std::get_if<std::string>(&sound.mSoundId)) {
        std::string_view name = *text;

        if (name.starts_with("minecraft:")) name.remove_prefix(10);
        // Bedrock's vanilla_1.17.0/sounds.json uses these resource event IDs.
        if (name == "block.amethyst_block.hit") return "hit.amethyst_block";
        if (name == "block.amethyst_block.chime") return "chime.amethyst_block";
        if (name == "entity.generic.eat") return "random.eat";
        if (name == "entity.generic.drink") return "random.drink";
        if (name == "entity.generic.burp") return "random.burp";
        return name.empty() ? std::nullopt : std::optional<std::string>{name};
    }

    auto const* event = std::get_if<SharedTypes::Legacy::LevelSoundEvent>(&sound.mSoundId);
    if (!event) return std::nullopt;

    using Event = SharedTypes::Legacy::LevelSoundEvent;
    // Vanilla 1.26.0 maps all metal/stone spear use events to item.spear.use.
    switch (*event) {
    case Event::SpearUse:
    case Event::StoneSpearUse:
    case Event::IronSpearUse:
    case Event::CopperSpearUse:
    case Event::GoldenSpearUse:
    case Event::DiamondSpearUse:
    case Event::NetheriteSpearUse:
        return "item.spear.use";
    case Event::WoodenSpearUse:
        return "item.wooden_spear.use";
    case Event::SpearAttackHit:
    case Event::StoneSpearAttackHit:
    case Event::IronSpearAttackHit:
    case Event::CopperSpearAttackHit:
    case Event::GoldenSpearAttackHit:
    case Event::DiamondSpearAttackHit:
    case Event::NetheriteSpearAttackHit:
        return "item.spear.attack_hit";
    case Event::WoodenSpearAttackHit:
        return "item.wooden_spear.attack_hit";
    case Event::AmethystBlockChime:
        return "chime.amethyst_block";
    case Event::Eat:
        return "random.eat";
    case Event::Drink:
        return "random.drink";
    case Event::Burp:
        return "random.burp";
    default:
        return std::nullopt;
    }
}

void KineticSoundBehavior::play(Actor& owner, SoundEvent const& sound, Vec3 const& position) noexcept {
    try {
        if (owner.isClientSide() || owner.mRemoved || sound.empty()) return;
        if (sound.mRange && (!std::isfinite(*sound.mRange) || *sound.mRange <= 0.0f)) return;

        Vec3 const sourcePosition(position);
        if (!std::isfinite(sourcePosition.x) || !std::isfinite(sourcePosition.y) || !std::isfinite(sourcePosition.z)) {
            return;
        }

        auto const name = resourceName(sound);
        if (!name) {
            if (auto const* event = std::get_if<SharedTypes::Legacy::LevelSoundEvent>(&sound.mSoundId)) {
                if (sound.mRange) {
                    ServerRangedSoundSession::play(owner, *event, sourcePosition, *sound.mRange);
                    return;
                }

                // Native events can depend on actor/block sound definitions. Do
                // not treat an event-map key as a raw resource-pack sound name.
                owner.getLevel().broadcastSoundEvent(
                    owner.getDimensionBlockSource(),
                    *event,
                    sourcePosition,
                    -1,
                    ActorSoundIdentifier{owner},
                    false,
                    std::nullopt
                );
            }

            return;
        }

        auto encode = [](float coordinate) -> std::optional<int> {
            double const scaled = static_cast<double>(coordinate) * 8.0;
            if (!std::isfinite(scaled) || scaled < std::numeric_limits<int>::min()
                || scaled > std::numeric_limits<int>::max()) {
                return std::nullopt;
            }
            return static_cast<int>(scaled);
        };

        auto const x = encode(sourcePosition.x), y = encode(sourcePosition.y), z = encode(sourcePosition.z);
        if (!x || !y || !z) return;

        float const range = sound.mRange.value_or(16.0f);

        PlaySoundPacket packet{};
        packet.mName                     = *name;
        packet.mPos                      = BlockPos{*x, *y, *z};
        packet.mVolume                   = std::max(range / 16.0f, std::numeric_limits<float>::min());
        packet.mPitch                    = 1.0f;
        packet.mLoopCount                = 0;
        packet.mBypassListenerRangeCheck = true;
        packet.mSerializationMode        = SerializationMode::ManualOnly;

        auto const  ownerRef    = owner.getEntityContext().getWeakRef();
        auto const* level       = &owner.getLevel();
        auto const  dimensionId = owner.getDimensionId();

        std::vector<WeakEntityRef> recipients;
        owner.getDimension().forEachPlayer([&](Player& player) {
            recipients.push_back(player.getEntityContext().getWeakRef());
            return true;
        });

        double const rangeSquared = static_cast<double>(range) * range;
        for (auto const& recipient : recipients) {
            auto aliveOwner = ownerRef.tryUnwrap();
            if (!aliveOwner || &*aliveOwner != &owner || owner.mRemoved || &owner.getLevel() != level
                || owner.getDimensionId() != dimensionId) {
                break;
            }

            auto live = recipient.tryUnwrap();
            if (!live || live->mRemoved || !live->isPlayer() || live->isClientSide() || &live->getLevel() != level
                || live->getDimensionId() != dimensionId) {
                continue;
            }

            auto const& listener = live->getPosition();

            double const dx = static_cast<double>(listener.x) - sourcePosition.x;
            double const dy = static_cast<double>(listener.y) - sourcePosition.y;
            double const dz = static_cast<double>(listener.z) - sourcePosition.z;

            double const distanceSquared = dx * dx + dy * dy + dz * dz;
            if (!std::isfinite(distanceSquared) || distanceSquared > rangeSquared) {
                continue;
            }

            packet.sendTo(static_cast<Player&>(*live));
        }
    } catch (...) {
        // Sound delivery must not interrupt native damage, effects or hit caching.
    }
}

} // namespace companion
