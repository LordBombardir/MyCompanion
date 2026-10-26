#pragma once

#include "companion/component/structs/Profile.h"
#include "companion/profile/CachedPlayerProfile.h"

#include <memory>

namespace companion {

struct ResolvedProfileTexture {
    std::string                                mKey;
    std::shared_ptr<CachedPlayerProfile const> mPlayer;
    bool                                       mIsCape = false;

    ProfileImage const* getImage() const;
};

struct ResolvedProfile {
    ResolvedProfileTexture mSkin;
    ResolvedProfileTexture mCape;
    ResolvedProfileTexture mElytra;
    std::string            mModel = "slim";
};

class ProfileResolver final {
public:
    static ResolvedProfile resolve(Profile const& profile);
};

} // namespace companion
