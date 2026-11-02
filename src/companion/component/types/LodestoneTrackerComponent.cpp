#include "companion/component/types/LodestoneTrackerComponent.h"

namespace companion {

ll::Expected<CompoundTagVariant> LodestoneTrackerComponent::normalize(CompoundTagVariant const& raw) const {
    auto data = LodestoneTracker::parse(raw);
    if (!data) return ll::forwardError(data.error());

    return CompoundTagVariant{data->toNbt()};
}

std::optional<LodestoneTracker> LodestoneTrackerComponent::get(ItemStackBase const& stack) {
    auto const* raw = read(stack, kId);
    if (!raw) return std::nullopt;

    auto data = LodestoneTracker::parse(*raw);
    return data ? std::optional<LodestoneTracker>{std::move(*data)} : std::nullopt;
}

} // namespace companion
