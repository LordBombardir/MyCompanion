#pragma once

#include "companion/profile/ProfileResolver.h"
#include "companion/profile/ProfileTransfer.h"

#include <ll/api/Expected.h>
#include <ll/api/base/Containers.h>
#include <mc/network/NetworkIdentifier.h>

#include <atomic>
#include <chrono>
#include <mutex>

class NetEventCallback;

namespace companion {

class ProfileResponsePacket;

// Session memory only.
class ClientProfileCache final {
public:
    static ClientProfileCache& getInstance();

    ResolvedProfile resolve(Profile const& profile);

    void beginConnection(NetworkIdentifier const& source, NetEventCallback& callback);
    void endConnection();

    void tick();
    void receive(NetworkIdentifier const& source, NetEventCallback& callback, ProfileResponsePacket const& response);

    uint64_t getRevision() const { return mRevision.load(); }

private:
    struct Pending {
        std::string                           mKey;
        std::chrono::steady_clock::time_point mCreated;
        bool                                  mDynamic        = false;
        bool                                  mSent           = false;
        uint64_t                              mServerRevision = 0;
        ProfileTransfer                       mTransfer;
    };

    struct Entry {
        ResolvedProfile mProfile;
        size_t          mBytes          = 0;
        uint64_t        mServerRevision = 0;
        bool            mDynamic        = false;
    };

    std::mutex                            mMutex;
    std::optional<NetworkIdentifier>      mServer;
    NetEventCallback*                     mCallback       = nullptr;
    uint64_t                              mNextRequest    = 0;
    uint64_t                              mServerRevision = 0;
    std::chrono::steady_clock::time_point mLastRequest;
    ll::DenseNodeMap<uint64_t, Pending>   mPending;
    ll::StringMap<Entry>                  mEntries;
    size_t                                mCacheBytes = 0;
    std::atomic<uint64_t>                 mRevision{0};
};

ll::Expected<> enableClientProfiles();

void disableClientProfiles();

} // namespace companion
