#include "companion/component/behavior/JukeboxPlayable/JukeboxPlayableBehavior.h"

#include "companion/component/behavior/JukeboxPlayable/JukeboxPlayableRuntime.h"
#include "companion/component/types/JukeboxPlayableComponent.h"

#include <mc/world/item/Item.h>
#include <mc/world/item/ItemStack.h>
#include <mc/world/item/components/RecordItemComponent.h>

namespace companion {

namespace {

RecordItemComponent const* nativeRecord(ItemStackBase const* stack) {
    if (!stack || stack->isNull() || !stack->mItem || !stack->mItem->isComponentBased()) return nullptr;
    static HashedString const kRecordComponent{"minecraft:record"};
    return static_cast<RecordItemComponent const*>(stack->mItem->getComponent(kRecordComponent));
}

ItemStack makeRecordStack(JukeboxSong const& song) {
    ItemStack record;
    record.reinit(song.mRecordItemId, 1, 0);
    return record;
}

RecordItemComponent const* resolveRecord(JukeboxSong const& song) {
    // The returned component belongs to the native Item, not to this temporary stack.
    ItemStack const record = makeRecordStack(song);
    return nativeRecord(&record);
}

std::optional<JukeboxSong> songOverride(ItemStackBase const* stack) {
    if (!isJukeboxPlayableRuntimeEnabled() || !stack || stack->isNull() || !stack->mItem) return std::nullopt;
    return JukeboxPlayableComponent::get(*stack);
}

} // namespace

std::optional<bool> JukeboxPlayableBehavior::canInsert(ItemStackBase const& stack) {
    auto const song = songOverride(&stack);
    return song ? std::optional<bool>{resolveRecord(*song) != nullptr} : std::nullopt;
}

std::optional<ItemStack> JukeboxPlayableBehavior::playbackStack(ItemStackBase const& stack) {
    if (auto const song = songOverride(&stack)) return makeRecordStack(*song);
    return std::nullopt;
}

RecordItemComponent const* JukeboxPlayableBehavior::recordForTooltip(ItemStackBase const& stack) {
    if (auto const song = songOverride(&stack)) return resolveRecord(*song);
    return nullptr;
}

bool readJukeboxMusicDisk(ItemStackBase const* stack) {
    if (auto const song = songOverride(stack)) return resolveRecord(*song) != nullptr;
    return stack && !stack->isNull() && stack->mItem && stack->mItem->isMusicDisk();
}

} // namespace companion
