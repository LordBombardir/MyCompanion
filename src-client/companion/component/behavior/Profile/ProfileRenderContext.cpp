#include "companion/component/behavior/Profile/ProfileRenderContext.h"

#include "companion/component/behavior/Profile/ProfileBehavior.h"
#include "companion/component/types/ProfileComponent.h"

namespace companion {

namespace {

thread_local std::optional<Profile> sProfile;
thread_local ProfileRenderSpace     sSpace = ProfileRenderSpace::Inherit;
} // namespace

ProfileRenderContext::ProfileRenderContext(ItemStackBase const& stack, ProfileRenderSpace space)
: ProfileRenderContext(ProfileBehavior::isPlayerHead(stack) ? ProfileComponent::get(stack) : std::nullopt, space) {}

ProfileRenderContext::ProfileRenderContext(std::optional<Profile> profile, ProfileRenderSpace space)
: mPrevious(std::move(sProfile)),
  mPreviousSpace(sSpace) {
    sProfile = std::move(profile);
    if (space != ProfileRenderSpace::Inherit) {
        sSpace = space;
    }
}

ProfileRenderContext::~ProfileRenderContext() {
    sProfile = std::move(mPrevious);
    sSpace   = mPreviousSpace;
}

Profile const* ProfileRenderContext::current() { return sProfile ? &*sProfile : nullptr; }

ProfileRenderSpace ProfileRenderContext::space() { return sSpace; }

} // namespace companion
