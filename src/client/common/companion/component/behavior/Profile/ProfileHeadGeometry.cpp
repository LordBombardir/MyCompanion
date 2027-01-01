#include "companion/component/behavior/Profile/ProfileHeadGeometry.h"

#include "companion/component/behavior/Profile/ProfileGuiGeometry.h"
#include "companion/component/behavior/Profile/ProfileWorldGeometry.h"
#include "companion/interop/GeometryHandle.h"
#include "companion/profile/ProfileGeometry.h"

#include <ll/api/base/Containers.h>
#include <mc/client/model/GeometryGroup.h>
#include <mc/client/model/GeometryInfo.h>
#include <mc/client/model/geom/ModelPart.h>
#include <mc/client/model/models/SkeletonHeadModel.h>
#include <mc/resources/MinEngineVersion.h>

#include <limits>
#include <mutex>

namespace companion {

static std::mutex                                                      sProfileGeometryMutex;
static ll::DenseMap<std::string, std::shared_ptr<ProfileHeadGeometry>> sProfileGeometryModels;
static constexpr size_t                                                MaxProfileGeometryModels = 32;

static std::shared_ptr<ProfileHeadGeometry> compileGeometry(std::string const& data, bool gui) {
    auto document = ProfileGeometry::read(data);
    if (!document) {
        return {};
    }

    auto result = std::make_shared<ProfileHeadGeometry>();

    result->mGroup = createProfileGeometryGroup();
    if (!result->mGroup) return {};
    result->mGroup->loadModelPackFromStringSync(
        "mycompanion_profile_head",
        document->toStyledString(),
        MinEngineVersion::fromString("1.12.0")
    );

    // The synchronous loader is complete. The native lookup takes its own map
    // access guard; its legacy lock argument is unused in client 26.51.1.
    Bedrock::Threading::UniqueLock<std::mutex> unused;

    auto info = result->mGroup->_findOrAddGeometryInfo(HashedString("geometry.mycompanion.profile_head"), unused);
    if (!info || !info->mPtr.get()) {
        return {};
    }

    GeometryHandle source(std::move(info));
    result->mModel = createProfileSkeletonModel(source);
    if (!result->mModel) return {};

    ll::SmallDenseMap<std::string, ModelPart*> parents{
        {"head", &result->mModel->mHead.get()}
    };
    auto const& bones = (*document)["minecraft:geometry"][0]["bones"];

    // Load parents before their children, independent of their order in the skin.
    for (size_t pass = 0; pass < bones.size() && parents.size() < bones.size(); ++pass) {
        bool progress = false;
        for (unsigned int i = 0; i < bones.size(); ++i) {
            auto const& bone = bones[i];

            auto name = bone["name"].asString("");
            if (parents.contains(name)) {
                continue;
            }

            auto parent = parents.find(bone["parent"].asString(""));
            if (parent == parents.end()) {
                continue;
            }

            auto part = createProfileModelPart();
            if (!part || !loadProfileModelPart(*part, source, name, parent->second)) {
                return {};
            }
            if (!gui && !prepareProfileWorldGeometry(*part)) {
                return {};
            }

            if (auto const& scale = bone["scale"]; scale.isArray()) {
                part->mScale = Vec3(
                    static_cast<float>(scale[0].asDouble(1)),
                    static_cast<float>(scale[1].asDouble(1)),
                    static_cast<float>(scale[2].asDouble(1))
                );
            }

            if (name == "mycompanion_profile_head") {
                float const limit = std::numeric_limits<float>::max();

                AABB bounds(Vec3(limit, limit, limit), Vec3(-limit, -limit, -limit));
                expandProfileModelBounds(*part, bounds);

                if (bounds.min.x <= bounds.max.x && bounds.min.y <= bounds.max.y && bounds.min.z <= bounds.max.z) {
                    result->mCenter = Vec3(
                        (bounds.min.x + bounds.max.x) * .5f,
                        (bounds.min.y + bounds.max.y) * .5f,
                        (bounds.min.z + bounds.max.z) * .5f
                    );
                }
            }

            parents.emplace(name, part.get());

            result->mModel->mAllParts->push_back(part.get());
            result->mChildren.push_back(std::move(part));

            progress = true;
        }

        if (!progress) {
            return {};
        }
    }

    if (parents.size() != bones.size()) {
        return {};
    }

    result->mModel->mAABB = result->mModel->buildAABB();
    if (gui && !prepareProfileGuiGeometry(*result->mModel)) {
        return {};
    }

    return result;
}

ProfileHeadGeometry::ProfileHeadGeometry()  = default;
ProfileHeadGeometry::~ProfileHeadGeometry() = default;

std::shared_ptr<ProfileHeadGeometry> getProfileHeadGeometry(ResolvedProfileTexture const& skin, bool gui) {
    if (!skin.mPlayer || skin.mPlayer->mGeometry.empty()) {
        return {};
    }

    std::scoped_lock lock(sProfileGeometryMutex);

    auto const key = skin.mKey + (gui ? "/gui" : "/world");
    if (auto found = sProfileGeometryModels.find(key); found != sProfileGeometryModels.end()) {
        return found->second;
    }

    std::shared_ptr<ProfileHeadGeometry> model;
    try {
        model = compileGeometry(skin.mPlayer->mGeometry, gui);
    } catch (std::exception const&) {
        // Keep the regular head if the engine cannot build this geometry.
        // Cache the failure as well, rather than retrying it every frame.
    }

    if (sProfileGeometryModels.size() >= MaxProfileGeometryModels) {
        sProfileGeometryModels.erase(sProfileGeometryModels.begin());
    }

    sProfileGeometryModels.emplace(key, model);
    return model;
}

void clearProfileHeadGeometries() {
    std::scoped_lock lock(sProfileGeometryMutex);
    sProfileGeometryModels.clear();
}

} // namespace companion
