#pragma once

#include "companion/profile/CachedPlayerProfile.h"

#include <atomic>
#include <filesystem>
#include <ll/api/Expected.h>
#include <memory>
#include <mutex>
#include <unordered_map>

namespace ll::data {

class KeyValueDB;
}

namespace companion {

class PlayerProfileStore final {
public:
    static PlayerProfileStore& getInstance();

    ~PlayerProfileStore();

    ll::Expected<> open(std::filesystem::path const& dataDir);

    void close();

    ll::Expected<> put(CachedPlayerProfile const& profile);

    ll::Expected<std::string> createSnapshot(CachedPlayerProfile const& profile);

    std::shared_ptr<CachedPlayerProfile const> findById(std::string_view id);
    std::shared_ptr<CachedPlayerProfile const> findByName(std::string_view name);
    std::shared_ptr<CachedPlayerProfile const> findByTexture(std::string_view alias);

    uint64_t getRevision() const { return mRevision.load(); }

private:
    PlayerProfileStore() = default;

    std::shared_ptr<CachedPlayerProfile const> lookup(std::string key);
    std::shared_ptr<CachedPlayerProfile const> readId(std::string const& id);

    void remember(std::string key, std::shared_ptr<CachedPlayerProfile const> const& record);

    std::unique_ptr<ll::data::KeyValueDB>                                       mDatabase;
    std::mutex                                                                  mMutex;
    std::unordered_map<std::string, std::shared_ptr<CachedPlayerProfile const>> mCache;
    std::atomic<uint64_t>                                                       mRevision{0};
};

} // namespace companion
