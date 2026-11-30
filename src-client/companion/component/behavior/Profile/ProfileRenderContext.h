#pragma once

#include "companion/component/structs/Profile.h"

#include <ll/api/Expected.h>
#include <optional>

class ItemStackBase;

namespace companion {

enum class ProfileRenderSpace {
    Inherit,
    Inventory,
    Hand,
    Equipped,
    World,
    Dropped,
    Displayed,
};

// Each render entry replaces the context, including vanilla items, so nested
// rendering cannot borrow the profile of an unrelated outer item.
class ProfileRenderContext final {
    std::optional<Profile> mPrevious;
    ProfileRenderSpace     mPreviousSpace;

public:
    explicit ProfileRenderContext(ItemStackBase const& stack, ProfileRenderSpace space = ProfileRenderSpace::Inherit);
    explicit ProfileRenderContext(
        std::optional<Profile> profile,
        ProfileRenderSpace     space = ProfileRenderSpace::Inherit
    );

    ~ProfileRenderContext();

    ProfileRenderContext(ProfileRenderContext const&)            = delete;
    ProfileRenderContext& operator=(ProfileRenderContext const&) = delete;

    static Profile const* current();

    static ProfileRenderSpace space();
};

void clearProfileTextures();
void tickProfileTextures();
ll::Expected<> registerProfileSkullRenderHooks();
void           unregisterProfileSkullRenderHooks();

} // namespace companion
