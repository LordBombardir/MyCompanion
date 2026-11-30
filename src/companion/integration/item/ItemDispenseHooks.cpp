#include "companion/component/behavior/EntityData/EntityDataSpawnContext.h"
#include "companion/runtime/SignatureHooks.h"

#include <ll/api/memory/Hook.h>
#include <mc/world/Container.h>
#include <mc/world/item/ActorPlacerItem.h>
#include <mc/world/item/ArrowItem.h>
#include <mc/world/item/BoatItem.h>
#include <mc/world/item/BucketItem.h>
#include <mc/world/item/EggItem.h>
#include <mc/world/item/ExperiencePotionItem.h>
#include <mc/world/item/FireChargeItem.h>
#include <mc/world/item/FireworksItem.h>
#include <mc/world/item/IceBombItem.h>
#include <mc/world/item/Item.h>
#include <mc/world/item/ItemStack.h>
#include <mc/world/item/MinecartItem.h>
#include <mc/world/item/PotionItem.h>
#include <mc/world/item/SnowballItem.h>
#include <mc/world/item/SplashPotionItem.h>
#include <mc/world/item/TridentItem.h>
#include <mc/world/item/components/ComponentItem.h>
#include <mc/world/level/BlockSource.h>
#include <mc/world/level/Level.h>
#include <mc/world/level/block/TntBlock.h>

#include <array>
#include <atomic>

namespace companion {
namespace {

std::atomic_bool sEnabled{false};

template <class Dispense>
bool dispenseWithEntityData(BlockSource& region, Container& container, int slot, Dispense dispense) {
    auto const& source =
        slot >= 0 && slot < container.getContainerSize() ? container.getItem(slot) : ItemStack::EMPTY_ITEM();
    EntityDataSpawnContext entityData(
        source,
        nullptr,
        region.getLevel().isClientSide(),
        nullptr,
        EntityDataSpawnContext::ApplicationPoint::OperationComplete
    );
    bool const result = dispense();
    entityData.finish();
    return result;
}

} // namespace

// Each override is a separate native entry point. In 26.51, the lingering-potion
// implementation shares ExperiencePotionItem::dispense and is hooked only once.
#define COMPANION_HOOK_ITEM_DISPENSE(Type)                                                                             \
    LL_AUTO_TYPE_INSTANCE_HOOK(                                                                                        \
        Type##DispenseComponentsHook,                                                                                  \
        ll::memory::HookPriority::Normal,                                                                              \
        Type,                                                                                                          \
        &Type::$dispense,                                                                                              \
        bool,                                                                                                          \
        BlockSource& region,                                                                                           \
        Container&   container,                                                                                        \
        int          slot,                                                                                             \
        Vec3 const&  position,                                                                                         \
        uchar        face                                                                                              \
    ) {                                                                                                                \
        return dispenseWithEntityData(region, container, slot, [&] {                                                   \
            return origin(region, container, slot, position, face);                                                    \
        });                                                                                                            \
    }

COMPANION_HOOK_ITEM_DISPENSE(Item)
COMPANION_HOOK_ITEM_DISPENSE(BucketItem)
COMPANION_HOOK_ITEM_DISPENSE(ComponentItem)
COMPANION_HOOK_ITEM_DISPENSE(FireChargeItem)
#undef COMPANION_HOOK_ITEM_DISPENSE

#define COMPANION_HOOK_NATIVE_DISPENSE(Type)                                                                           \
    namespace {                                                                                                        \
    void* s##Type##Target = nullptr;                                                                                   \
    }                                                                                                                  \
    LL_STATIC_HOOK(                                                                                                    \
        Type##DispenseComponentsHook,                                                                                  \
        ll::memory::HookPriority::Normal,                                                                              \
        reinterpret_cast<std::uintptr_t>(s##Type##Target),                                                             \
        bool,                                                                                                          \
        Type const&  item,                                                                                             \
        BlockSource& region,                                                                                           \
        Container&   container,                                                                                        \
        int          slot,                                                                                             \
        Vec3 const&  position,                                                                                         \
        uchar        face                                                                                              \
    ) {                                                                                                                \
        auto const dispense = [&] { return origin(item, region, container, slot, position, face); };                   \
        return sEnabled ? dispenseWithEntityData(region, container, slot, dispense) : dispense();                      \
    }

COMPANION_HOOK_NATIVE_DISPENSE(ActorPlacerItem)
COMPANION_HOOK_NATIVE_DISPENSE(ArrowItem)
COMPANION_HOOK_NATIVE_DISPENSE(BoatItem)
COMPANION_HOOK_NATIVE_DISPENSE(EggItem)
COMPANION_HOOK_NATIVE_DISPENSE(ExperiencePotionItem)
COMPANION_HOOK_NATIVE_DISPENSE(FireworksItem)
COMPANION_HOOK_NATIVE_DISPENSE(IceBombItem)
COMPANION_HOOK_NATIVE_DISPENSE(MinecartItem)
COMPANION_HOOK_NATIVE_DISPENSE(PotionItem)
COMPANION_HOOK_NATIVE_DISPENSE(SnowballItem)
COMPANION_HOOK_NATIVE_DISPENSE(SplashPotionItem)
COMPANION_HOOK_NATIVE_DISPENSE(TridentItem)
COMPANION_HOOK_NATIVE_DISPENSE(TntBlock)
#undef COMPANION_HOOK_NATIVE_DISPENSE

namespace {
using namespace ll::memory_literals;

// TODO: Request MCAPI for the dispense overrides listed below.
constexpr std::array kHooks{
    SignatureHook::bind<ActorPlacerItemDispenseComponentsHook>(
        "ActorPlacerItem::dispense",
        "55 41 57 41 56 41 55 41 54 56 57 53 48 81 EC 88 02 00 00 48 8D AC 24 80 00 00 00 44 0F 29 9D F0 01 00 00 44 0F 29 95 E0 01 00 00 44 0F 29 8D D0 01 00 00 44 0F 29 85 C0 01 00 00 0F 29 BD B0 01 00 00 0F 29 B5 A0 01 00 00 48 C7 85 98 01 00 00 FE FF FF FF 44 89 CF"_sig,
        sActorPlacerItemTarget
    ),
    SignatureHook::bind<ArrowItemDispenseComponentsHook>(
        "ArrowItem::dispense",
        "55 41 57 41 56 56 57 53 48 81 EC B8 00 00 00 48 8D AC 24 80 00 00 00 0F 29 75 20 48 C7 45 18 FE FF FF FF 45 89 CE 4D 89 C7 48 89 D6 48 89 CB 0F B6 85 98 00 00 00 48 8D 04 40 48 8D 0D ?? ?? ?? ?? 0F 57 C0 F3 0F 58 44 81 08 48 8B BD 90 00 00 00 F2 0F 10 0C 81 0F 58 0D ?? ?? ?? ?? 0F 13 4D D8 F3 0F 11 45 E0 49 8B 00"_sig,
        sArrowItemTarget
    ),
    SignatureHook::bind<BoatItemDispenseComponentsHook>(
        "BoatItem::dispense",
        "55 41 57 41 56 41 55 41 54 56 57 53 48 81 EC C8 01 00 00 48 8D AC 24 80 00 00 00 44 0F 29 85 30 01 00 00 0F 29 BD 20 01 00 00 0F 29 B5 10 01 00 00 48 C7 85 08 01 00 00 FE FF FF FF 45 89 CD"_sig,
        sBoatItemTarget
    ),
    SignatureHook::bind<EggItemDispenseComponentsHook>(
        "EggItem::dispense",
        "41 57 41 56 56 57 53 48 83 EC 50 44 89 CF 4D 89 C6 48 89 D6 0F B6 84 24 A8 00 00 00"_sig,
        sEggItemTarget
    ),
    SignatureHook::bind<ExperiencePotionItemDispenseComponentsHook>(
        "ExperiencePotionItem::dispense",
        "41 57 41 56 56 57 53 48 83 EC 50 44 89 CF 4D 89 C6 48 89 D6 49 89 CF 0F B6 84 24 A8 00 00 00"_sig,
        sExperiencePotionItemTarget
    ),
    SignatureHook::bind<FireworksItemDispenseComponentsHook>(
        "FireworksItem::dispense",
        "55 41 57 41 56 41 55 41 54 56 57 53 48 81 EC F8 01 00 00 48 8D AC 24 80 00 00 00 44 0F 29 9D 60 01 00 00 44 0F 29 95 50 01 00 00 44 0F 29 8D 40 01 00 00 44 0F 29 85 30 01 00 00 0F 29 BD 20 01 00 00 0F 29 B5 10 01 00 00 48 C7 85 08 01 00 00 FE FF FF FF 4C 89 C7"_sig,
        sFireworksItemTarget
    ),
    SignatureHook::bind<IceBombItemDispenseComponentsHook>(
        "IceBombItem::dispense",
        "55 41 57 41 56 41 55 41 54 56 57 53 48 81 EC 38 01 00 00 48 8D AC 24 80 00 00 00 44 0F 29 BD A0 00 00 00 44 0F 29 B5 90 00 00 00 44 0F 29 AD 80 00 00 00 44 0F 29 65 70 44 0F 29 5D 60 44 0F 29 55 50 44 0F 29 4D 40 66 44 0F 29 45 30"_sig,
        sIceBombItemTarget
    ),
    SignatureHook::bind<MinecartItemDispenseComponentsHook>(
        "MinecartItem::dispense",
        "55 41 57 41 56 41 55 41 54 56 57 53 48 81 EC E8 00 00 00 48 8D AC 24 80 00 00 00 44 0F 29 45 50 0F 29 7D 40 0F 29 75 30 48 C7 45 28 FE FF FF FF 44 89 4D 14"_sig,
        sMinecartItemTarget
    ),
    SignatureHook::bind<PotionItemDispenseComponentsHook>(
        "PotionItem::dispense",
        "55 41 57 41 56 41 55 41 54 56 57 53 48 81 EC 58 01 00 00 48 8D AC 24 80 00 00 00 44 0F 29 85 C0 00 00 00 0F 29 BD B0 00 00 00 0F 29 B5 A0 00 00 00 48 C7 85 98 00 00 00 FE FF FF FF 45 89 CF"_sig,
        sPotionItemTarget
    ),
    SignatureHook::bind<SnowballItemDispenseComponentsHook>(
        "SnowballItem::dispense",
        "41 57 41 56 56 57 53 48 83 EC 50 44 89 CF 4C 89 C3 48 89 D6 0F B6 84 24 A8 00 00 00 48 8B 15 ?? ?? ?? ??"_sig,
        sSnowballItemTarget
    ),
    SignatureHook::bind<SplashPotionItemDispenseComponentsHook>(
        "SplashPotionItem::dispense",
        "41 57 41 56 41 54 56 57 55 53 48 83 EC 50 44 89 CF 4C 89 C3 48 89 D6 49 89 CE 48 8B 05 ?? ?? ?? ??"_sig,
        sSplashPotionItemTarget
    ),
    SignatureHook::bind<TridentItemDispenseComponentsHook>(
        "TridentItem::dispense",
        "55 41 57 41 56 41 55 41 54 56 57 53 48 81 EC 38 02 00 00 48 8D AC 24 80 00 00 00 0F 29 B5 A0 01 00 00 48 C7 85 98 01 00 00 FE FF FF FF 45 89 CF 4D 89 C4"_sig,
        sTridentItemTarget
    ),
    SignatureHook::bind<TntBlockDispenseComponentsHook>(
        "TntBlock::dispense",
        "55 41 57 41 56 41 55 41 54 56 57 53 48 81 EC B8 01 00 00 48 8D AC 24 80 00 00 00 44 0F 29 85 20 01 00 00 0F 29 BD 10 01 00 00 0F 29 B5 00 01 00 00 48 C7 85 F8 00 00 00 FE FF FF FF 44 89 8D F4 00 00 00"_sig,
        sTntBlockTarget
    ),
};
} // namespace

ll::Expected<> registerDispenseHooks() {
    if (sEnabled) return {};
    if (auto result = installSignatureHooks(kHooks); !result) return result;
    sEnabled = true;
    return {};
}

void unregisterDispenseHooks() {
    sEnabled = false;
    (void)removeSignatureHooks(kHooks);
}

} // namespace companion
