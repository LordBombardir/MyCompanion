#include "companion/component/types/CustomNameComponent.h"

#include "companion/component/util/TextFormatter.h"

#include <mc/safety/RedactableString.h>
#include <mc/world/item/ItemStackBase.h>

namespace companion {

void CustomNameComponent::apply(ItemStackBase& stack, CompoundTagVariant const& value) const {
    stack.setCustomName(Bedrock::Safety::RedactableString{TextFormatter::toLegacy(value)});
}

void CustomNameComponent::remove(ItemStackBase& stack) const { stack.resetHoverName(); }

} // namespace companion
