#include "companion/component/behavior/CustomModelData/CustomModelDataRuntime.h"

#include "companion/component/behavior/CustomModelData/CustomModelDataRenderContext.h"

#include "companion/component/types/CustomModelDataComponent.h"

#include <mc/deps/core/string/HashedString.h>
#include <mc/util/MolangQueryFunction.h>
#include <mc/util/molang/ExpressionNode.h>
#include <mc/world/actor/RenderParams.h>
#include <mc/world/item/ItemStackBase.h>

#include <array>
#include <atomic>
#include <cmath>
#include <limits>
#include <mutex>
#include <stdexcept>
#include <variant>

namespace companion {
using CustomModelDataQueryAccessor = MolangScriptArg const& (*)(RenderParams&, std::vector<ExpressionNode> const&);

static constexpr std::string_view CustomModelDataQueryDocs = "MyCompanion custom_model_data item query, protocol 1";
static std::atomic_bool           sCustomModelDataEnabled  = false;
static std::mutex                 sCustomModelDataMutex;
static bool                       sCustomModelDataRegistryReady = false;

enum class CustomModelDataQueryKind { Float, Flag, String, Color };

static MolangScriptArg const& evaluateArgument(ExpressionNode const& node, RenderParams& params) {
    // LL 26.51.7 evalGeneric calls get<0> before inspecting the variant index,
    // so numeric literals throw bad_variant_access. Handle both SDK alternatives
    // explicitly, keeping constants typed as Float, like native Molang does.
    auto const& impl = node.mImpl.get();
    if (auto const* literal = std::get_if<float>(&impl)) {
        MolangScriptArg& result = params.mScratchValue;

        result.mType = MolangScriptArgType::Float;
        result.mPOD  = MolangScriptArgPOD{*literal};
        return result;
    }

    if (auto const* expression = std::get_if<0>(&impl); expression && *expression) {
        return (*expression)->evalGeneric(params);
    }

    return MolangScriptArg::mDefaultReturnValue_float0();
}

template <CustomModelDataQueryKind K, bool Has>
static MolangScriptArg const& query(RenderParams& params, std::vector<ExpressionNode> const& arguments) {
    if (!sCustomModelDataEnabled.load() || arguments.empty() || arguments.size() > (Has ? 1 : 2)) {
        return MolangScriptArg::mDefaultReturnValue_float0();
    }

    try {
        // Capture the exact rendered stack before evaluating arguments: another
        // query may replace actor equipment or evaluate a nested item model.
        auto const  data     = CustomModelDataRenderContext::snapshot(params);
        auto const& argument = evaluateArgument(arguments[0], params);
        float const index    = argument.mType == MolangScriptArgType::Float ? argument.mPOD.mFloat : -1;
        bool const  validIndex =
            std::isfinite(index) && index >= 0 && std::floor(index) == index
            && static_cast<double>(index) < static_cast<double>(std::numeric_limits<std::size_t>::max());

        std::size_t const i = validIndex ? static_cast<std::size_t>(index) : 0;

        bool present = false;
        if (data && validIndex) {
            if constexpr (K == CustomModelDataQueryKind::Float) present = i < data->mFloats.size();
            if constexpr (K == CustomModelDataQueryKind::Flag) present = i < data->mFlags.size();
            if constexpr (K == CustomModelDataQueryKind::String) present = i < data->mStrings.size();
            if constexpr (K == CustomModelDataQueryKind::Color) present = i < data->mColors.size();
        }

        float number = K == CustomModelDataQueryKind::Color ? 16777215.0f : 0.0f;

        std::uint64_t text = HashedString::computeHash("");
        if constexpr (!Has) {
            if (arguments.size() == 2) {
                auto const& fallback = evaluateArgument(arguments[1], params);
                if constexpr (K == CustomModelDataQueryKind::String) {
                    if (fallback.mType == MolangScriptArgType::HashType64) text = fallback.mPOD.mHashType64;
                } else if (fallback.mType == MolangScriptArgType::Float && std::isfinite(fallback.mPOD.mFloat)) {
                    number = fallback.mPOD.mFloat;
                }
            }
        }

        if (!sCustomModelDataEnabled.load()) return MolangScriptArg::mDefaultReturnValue_float0();
        if constexpr (Has) number = present ? 1.0f : 0.0f;
        else if (present) {
            if constexpr (K == CustomModelDataQueryKind::Float) number = data->mFloats[i];
            if constexpr (K == CustomModelDataQueryKind::Flag) number = data->mFlags[i] ? 1.0f : 0.0f;
            if constexpr (K == CustomModelDataQueryKind::Color) number = static_cast<float>(data->mColors[i]);
            if constexpr (K == CustomModelDataQueryKind::String) text = HashedString::computeHash(data->mStrings[i]);
        }

        MolangScriptArg& result = params.mScratchValue;
        if constexpr (K == CustomModelDataQueryKind::String && !Has) {
            result.mType = MolangScriptArgType::HashType64;
            result.mPOD  = MolangScriptArgPOD{text};
        } else {
            result.mType = MolangScriptArgType::Float;
            result.mPOD  = MolangScriptArgPOD{number};
        }

        return result;
    } catch (...) {
        return MolangScriptArg::mDefaultReturnValue_float0();
    }
}

struct CustomModelDataQueryDefinition {
    std::string_view              mName;
    CustomModelDataQueryAccessor  mAccessor;
    MolangQueryFunctionReturnType mReturn;
    bool                          mHas;
};

static constexpr std::array CustomModelDataQueryDefinitions{
    CustomModelDataQueryDefinition{
                                   "query.mycompanion_model_float",      &query<CustomModelDataQueryKind::Float,  false>,
                                   MolangQueryFunctionReturnType::Float,
                                   false
    },
    CustomModelDataQueryDefinition{
                                   "query.mycompanion_model_flag",       &query<CustomModelDataQueryKind::Flag,   false>,
                                   MolangQueryFunctionReturnType::Float,
                                   false
    },
    CustomModelDataQueryDefinition{
                                   "query.mycompanion_model_string",     &query<CustomModelDataQueryKind::String, false>,
                                   MolangQueryFunctionReturnType::HashType64,
                                   false
    },
    CustomModelDataQueryDefinition{
                                   "query.mycompanion_model_color",      &query<CustomModelDataQueryKind::Color,  false>,
                                   MolangQueryFunctionReturnType::Float,
                                   false
    },
    CustomModelDataQueryDefinition{
                                   "query.mycompanion_model_has_float",  &query<CustomModelDataQueryKind::Float,  true>,
                                   MolangQueryFunctionReturnType::Float,
                                   true
    },
    CustomModelDataQueryDefinition{
                                   "query.mycompanion_model_has_flag",   &query<CustomModelDataQueryKind::Flag,   true>,
                                   MolangQueryFunctionReturnType::Float,
                                   true
    },
    CustomModelDataQueryDefinition{
                                   "query.mycompanion_model_has_string", &query<CustomModelDataQueryKind::String, true>,
                                   MolangQueryFunctionReturnType::Float,
                                   true
    },
    CustomModelDataQueryDefinition{
                                   "query.mycompanion_model_has_color",  &query<CustomModelDataQueryKind::Color,  true>,
                                   MolangQueryFunctionReturnType::Float,
                                   true
    },
};

static MolangQueryFunction* find(CustomModelDataQueryDefinition const& definition) {
    auto& entries = ExpressionNode::mQueryFunctionAccessors();

    auto [begin, end] = entries.equal_range(HashedString{definition.mName});
    if (begin == end) return nullptr;

    auto first = begin++;
    if (begin != end) {
        throw std::runtime_error("Duplicate custom_model_data query registration");
    }

    return &first->second;
}

static bool isOurs(MolangQueryFunction const& function, CustomModelDataQueryDefinition const& definition) {
    auto const* target = function.mAccessor->target<CustomModelDataQueryAccessor>();
    return target && *target == definition.mAccessor;
}

static void detach() {
    // Compiled MolangQueryFunctionPtr objects retain pointers to mAccessor.
    // Erasing a query would invalidate them. Keep native map nodes and replace
    // only our callbacks with a COPY of the engine's own fallback, whose callable
    // and std::function manager remain valid after unloading this DLL.
    auto const& fallback = ExpressionNode::_defaultUnknownQueryFunction();
    for (auto const& definition : CustomModelDataQueryDefinitions) {
        auto [begin, end] = ExpressionNode::mQueryFunctionAccessors().equal_range(HashedString{definition.mName});
        for (; begin != end; ++begin) {
            if (isOurs(begin->second, definition)) begin->second.mAccessor.get() = fallback;
        }
    }
}

static ll::Expected<> refresh() {
    try {
        auto const& fallback = ExpressionNode::_defaultUnknownQueryFunction();
        for (auto const& definition : CustomModelDataQueryDefinitions) {
            if (auto* existing = find(definition)) {
                if (isOurs(*existing, definition)) {
                    continue;
                }

                auto const* nativePointer    = fallback.target<CustomModelDataQueryAccessor>();
                auto const* installedPointer = existing->mAccessor->target<CustomModelDataQueryAccessor>();

                if (existing->mDocumentation.get() != CustomModelDataQueryDocs
                    || existing->mAccessor->target_type() != fallback.target_type()
                    || (nativePointer && (!installedPointer || *installedPointer != *nativePointer))) {
                    throw std::runtime_error("custom_model_data Molang query name is already in use");
                }
                existing->mAccessor.get() = definition.mAccessor;
            } else {
                // Native _initializeMolangQueries uses the "default" query set
                // for query.get_equipped_item_name and other item queries.
                ExpressionNode::registerQueryFunction(
                    definition.mName,
                    definition.mAccessor,
                    CustomModelDataQueryDocs,
                    definition.mReturn,
                    HashedString{"default"},
                    1,
                    definition.mHas ? 1 : 2,
                    {}
                );
            }
        }

        return {};
    } catch (std::exception const& error) {
        detach();
        return ll::makeStringError(error.what());
    }
}

ll::Expected<> enableCustomModelDataRuntime() {
    std::lock_guard lock(sCustomModelDataMutex);
    if (sCustomModelDataEnabled.load()) return {};

    // Mods load before the game's dynamic initializers. Its global Molang
    // containers are not constructed until the native initialization hook runs.
    if (!sCustomModelDataRegistryReady) {
        sCustomModelDataEnabled.store(true);
        return {};
    }

    auto result = refresh();

    sCustomModelDataEnabled.store(static_cast<bool>(result));
    return result;
}

void disableCustomModelDataRuntime() {
    std::lock_guard lock(sCustomModelDataMutex);
    sCustomModelDataEnabled.store(false);

    if (sCustomModelDataRegistryReady) detach();
}

ll::Expected<> onMolangQueriesInitialized() {
    std::lock_guard lock(sCustomModelDataMutex);
    sCustomModelDataRegistryReady = true;
    if (!sCustomModelDataEnabled.load()) return {};

    auto result = refresh();
    if (!result) sCustomModelDataEnabled.store(false);

    return result;
}

} // namespace companion
