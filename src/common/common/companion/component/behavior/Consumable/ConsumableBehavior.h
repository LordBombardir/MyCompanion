#pragma once

#include <optional>

class ItemStack;
class ItemStackBase;
class Player;
struct ItemOnUseResult;
enum class HandSlot : unsigned char;
enum class ItemUseMethod : int;

namespace companion {

enum class ConsumeUseResult { Unhandled, Blocked, Used };

class ConsumableBehavior final {
public:
    [[nodiscard]] static ConsumeUseResult
                              tryUse(ItemStack& item, Player& player, HandSlot hand, bool nativeFood = false);
    static void               afterNativeUse(ItemStack const& before, ItemStack& item, Player& player, HandSlot hand);
    [[nodiscard]] static bool tryFoodUse(ItemOnUseResult& result, ItemStack& item, Player& player, HandSlot hand);
    [[nodiscard]] static bool               canStartFallback(ItemStackBase const& item);
    [[nodiscard]] static int                nativeDuration(ItemStack const& item);
    [[nodiscard]] static bool               isReadingNativeDuration(ItemStack const& item);
    [[nodiscard]] static std::optional<int> durationOverride(ItemStack const& item, int nativeDuration);
    [[nodiscard]] static ItemUseMethod      finishFallback(ItemStack& item, Player* player, ItemUseMethod nativeMethod);
};

} // namespace companion
