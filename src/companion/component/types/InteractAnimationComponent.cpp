#include "companion/component/types/InteractAnimationComponent.h"

namespace companion {

ll::Expected<CompoundTagVariant> InteractAnimationComponent::normalize(CompoundTagVariant const& raw) const {
    auto animation = InteractAnimation::parse(raw);
    if (!animation) return ll::forwardError(animation.error());

    return CompoundTagVariant{animation->toNbt()};
}

std::optional<InteractAnimation> InteractAnimationComponent::get(ItemStackBase const& stack) {
    auto const* raw = read(stack, kId);
    if (!raw) return std::nullopt;

    auto animation = InteractAnimation::parse(*raw);
    return animation ? std::optional<InteractAnimation>{std::move(*animation)} : std::nullopt;
}

} // namespace companion
