#include "companion/component/types/JukeboxPlayableComponent.h"

#include "companion/component/util/NbtUtils.h"

namespace companion {

ll::Expected<CompoundTagVariant> JukeboxPlayableComponent::normalize(CompoundTagVariant const& raw) const {
    auto id = nbt::toString(raw, kId);
    if (!id) return ll::forwardError(id.error());

    auto song = JukeboxSong::parseId(*id);
    if (!song) return ll::makeStringError("jukebox_playable: expected a built-in Bedrock jukebox song ID");

    return CompoundTagVariant{std::move(song->mId)};
}

std::optional<JukeboxSong> JukeboxPlayableComponent::get(ItemStackBase const& stack) {
    auto const* value = read(stack, kId);
    if (!value || !value->is_string()) return std::nullopt;

    return JukeboxSong::parseId(std::string_view{value->get<StringTag>()});
}

} // namespace companion
