#include "companion/profile/PlayerProfileStore.h"

#include "companion/component/util/NbtUtils.h"

#include <fmt/format.h>
#include <ll/api/data/KeyValueDB.h>
#include <ll/api/utils/HashUtils.h>
#include <mc/platform/UUID.h>

namespace companion {

namespace {

std::string nameKey(std::string_view name) {
    std::string key = "name/";
    for (unsigned char c : name) {
        key += static_cast<char>(c >= 'A' && c <= 'Z' ? c + ('a' - 'A') : c);
    }

    return key;
}

} // namespace

PlayerProfileStore& PlayerProfileStore::getInstance() {
    static PlayerProfileStore store;
    return store;
}

PlayerProfileStore::~PlayerProfileStore() = default;

ll::Expected<> PlayerProfileStore::open(std::filesystem::path const& dataDir) {
    std::scoped_lock lock(mMutex);
    if (mDatabase) {
        return {};
    }

    std::error_code error;

    auto const path = dataDir / "players";
    std::filesystem::create_directories(path, error);

    if (error) {
        return ll::makeStringError("Could not create local profile database: " + error.message());
    }

    try {
        mDatabase = std::make_unique<ll::data::KeyValueDB>(path, true, false, 10);
    } catch (std::exception const& exception) {
        return ll::makeStringError("Could not open local profile database: " + std::string(exception.what()));
    }

    mCache.clear();

    ++mRevision;
    return {};
}

void PlayerProfileStore::close() {
    std::scoped_lock lock(mMutex);

    mCache.clear();
    mDatabase.reset();

    ++mRevision;
}

ll::Expected<> PlayerProfileStore::put(CachedPlayerProfile const& profile) {
    auto id = mce::UUID::tryFromString(profile.mId);
    if (!id) {
        return ll::makeStringError("Invalid cached player UUID");
    }

    if (!profile.mSkin.isValid()) {
        return ll::makeStringError("Cannot cache an invalid player skin");
    }

    CachedPlayerProfile canonical = profile;

    canonical.mId = id->asString();

    std::scoped_lock lock(mMutex);
    if (!mDatabase) {
        return ll::makeStringError("Local profile database is not open");
    }

    auto const key  = "uuid/" + canonical.mId;
    auto const data = canonical.toNbt().toBinaryNbt();

    auto previous = mDatabase->get(key);
    if (previous && *previous == data) {
        return {};
    }

    ll::data::KeyValueDB::WriteBatch batch;
    batch.set(key, data);

    CompoundTag reference;
    reference["id"] = canonical.mId;

    auto const index = reference.toBinaryNbt();
    batch.set(nameKey(canonical.mName), index);

    if (previous) {
        if (auto tag = CompoundTag::fromBinaryNbt(*previous)) {
            if (auto old = CachedPlayerProfile::fromNbt(*tag); old && nameKey(old->mName) != nameKey(canonical.mName)) {
                auto oldIndex = mDatabase->get(nameKey(old->mName));
                if (oldIndex && *oldIndex == index) {
                    batch.del(nameKey(old->mName));
                }
            }
        }
    }

    // Texture aliases are immutable snapshots: an old resolved property must not
    // silently switch skins when that player later updates their appearance.
    for (auto const& alias : canonical.mSkinAliases) {
        if (!alias.empty() && !mDatabase->get("texture/" + alias)) {
            batch.set("texture/" + alias, data);
        }
    }

    for (auto const& alias : canonical.mCapeAliases) {
        if (!alias.empty() && !mDatabase->get("texture/" + alias)) {
            batch.set("texture/" + alias, data);
        }
    }

    if (!mDatabase->write(batch)) {
        return ll::makeStringError("Could not write local player profile");
    }

    mCache.clear();
    ++mRevision;
    return {};
}

std::shared_ptr<CachedPlayerProfile const> PlayerProfileStore::readId(std::string const& id) {
    auto const key = "uuid/" + id;
    if (auto found = mCache.find(key); found != mCache.end()) {
        return found->second;
    }

    std::shared_ptr<CachedPlayerProfile const> result;
    if (auto data = mDatabase->get(key)) {
        if (auto tag = CompoundTag::fromBinaryNbt(*data)) {
            if (auto record = CachedPlayerProfile::fromNbt(*tag); record && record->mId == id) {
                result = std::make_shared<CachedPlayerProfile const>(std::move(*record));
            }
        }
    }

    remember(key, result);
    return result;
}

ll::Expected<std::string> PlayerProfileStore::createSnapshot(CachedPlayerProfile const& profile) {
    auto id = mce::UUID::tryFromString(profile.mId);
    if (!id) {
        return ll::makeStringError("Invalid snapshot player UUID");
    }

    if (!profile.mSkin.isValid()) {
        return ll::makeStringError("Cannot snapshot an invalid player skin");
    }

    auto snapshot = profile;
    snapshot.mId  = id->asString();
    snapshot.mSkinAliases.clear();
    snapshot.mCapeAliases.clear();

    auto const content = snapshot.toNbt().toBinaryNbt();
    auto const base    = fmt::format("mycompanion:profile_snapshot/{:016x}", ll::hash_utils::doHash(content));

    std::scoped_lock lock(mMutex);
    if (!mDatabase) {
        return ll::makeStringError("Local profile database is not open");
    }

    // Identical appearances reuse a key so otherwise equal frozen heads still stack.
    // Compare full records and use a suffix on collisions; never replace a snapshot.
    for (uint64_t suffix = 0;; ++suffix) {
        auto const alias = suffix == 0 ? base : base + "/" + std::to_string(suffix);

        snapshot.mSkinAliases = {alias};
        if (snapshot.mCape.isValid()) {
            snapshot.mCapeAliases = {alias};
        }

        auto const key  = "texture/" + alias;
        auto const data = snapshot.toNbt().toBinaryNbt();
        if (auto previous = mDatabase->get(key)) {
            if (*previous == data) {
                return alias;
            }

            continue;
        }

        ll::data::KeyValueDB::WriteBatch batch;
        batch.set(key, data);

        if (!mDatabase->write(batch)) {
            return ll::makeStringError("Could not write player profile snapshot");
        }

        mCache.erase(key);
        // A new immutable key changes neither current player records nor existing resolutions.
        return alias;
    }
}

std::shared_ptr<CachedPlayerProfile const> PlayerProfileStore::lookup(std::string key) {
    std::scoped_lock lock(mMutex);
    if (!mDatabase) {
        return {};
    }

    if (auto found = mCache.find(key); found != mCache.end()) {
        return found->second;
    }

    std::shared_ptr<CachedPlayerProfile const> result;
    if (auto data = mDatabase->get(key)) {
        if (auto index = CompoundTag::fromBinaryNbt(*data)) {
            if (auto const* id = nbt::find(*index, "id"); id && id->is_string()) {
                result = readId(id->get<StringTag>());
            }
        }
    }

    remember(std::move(key), result);
    return result;
}

std::shared_ptr<CachedPlayerProfile const> PlayerProfileStore::findById(std::string_view id) {
    auto uuid = mce::UUID::tryFromString(id);
    if (!uuid) {
        return {};
    }

    std::scoped_lock lock(mMutex);
    return mDatabase ? readId(uuid->asString()) : nullptr;
}

std::shared_ptr<CachedPlayerProfile const> PlayerProfileStore::findByName(std::string_view name) {
    return lookup(nameKey(name));
}

std::shared_ptr<CachedPlayerProfile const> PlayerProfileStore::findByTexture(std::string_view alias) {
    std::scoped_lock lock(mMutex);
    if (!mDatabase) {
        return {};
    }

    auto const key = "texture/" + std::string(alias);
    if (auto found = mCache.find(key); found != mCache.end()) {
        return found->second;
    }

    std::shared_ptr<CachedPlayerProfile const> result;
    if (auto data = mDatabase->get(key)) {
        if (auto tag = CompoundTag::fromBinaryNbt(*data)) {
            if (auto record = CachedPlayerProfile::fromNbt(*tag)) {
                result = std::make_shared<CachedPlayerProfile const>(std::move(*record));
            }
        }
    }

    remember(key, result);
    return result;
}

void PlayerProfileStore::remember(std::string key, std::shared_ptr<CachedPlayerProfile const> const& record) {
    // Called under mMutex. Keep both image records and negative lookups bounded.
    constexpr size_t kMaxCachedEntries = 128;
    if (mCache.size() >= kMaxCachedEntries) {
        mCache.clear();
    }

    mCache.insert_or_assign(std::move(key), record);
}

} // namespace companion
