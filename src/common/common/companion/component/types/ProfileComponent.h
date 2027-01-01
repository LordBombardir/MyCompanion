#pragma once

#include "companion/component/ItemComponent.h"
#include "companion/component/structs/Profile.h"

namespace companion {

/**
 * @brief Player profile component `minecraft:profile`.
 *
 * @details Provides player head skins resolved by the server from its local NBT/LevelDB store.
 * The client receives resolved images from that server and keeps them only in session memory.
 * Profiles are captured from server gameplay data; no requests to Mojang or texture servers are made.
 * Named heads use "name's Head" as their base name. Dynamic profiles follow the latest
 * cached player appearance without adding a tooltip line.
 *
 * ### Supported parameters:
 * - `name` (string, optional):
 *   Username of 0-16 non-whitespace printable ASCII characters. A string component value
 *   is shorthand for this field. Used for local lookup when `id` and `properties` are absent.
 * - `id` (UUID int array, optional):
 *   Player UUID as four integers. UUID strings and four-element integer lists are also accepted.
 *   Used for local lookup when `name` and `properties` are absent.
 * - `properties` (list<object>, optional):
 *   Entries with `name:"textures"`, a base64 JSON `value`, and an optional `signature`.
 *   Texture identifiers are looked up exclusively in the server cache. URLs are never downloaded.
 *   A non-empty list disables lookup by `name`/`id`; an empty list is removed.
 * - `model` (string, optional):
 *   `wide` or `slim`. Overrides the resolved model type; both use the same head geometry.
 *   The cached skin's head bone and its descendants supply the head geometry when available.
 * - `sync` (boolean, optional, default: true):
 *   Follows updates to a profile resolved by `name` or `id`. If false, applying the
 *   component captures the currently cached appearance as an immutable server-side
 *   texture property, including geometry and animation frames. If no cached player
 *   exists, the head keeps its default appearance. Explicit properties remain static.
 *
 * ### Unsupported parameters:
 * - `texture`, `cape`, `elytra` (string):
 *   Resource-pack texture overrides.
 *   - **Status**: [No plans to support]. Preserved in NBT for round-trip compatibility;
 *     these fields do not load textures or change the cached player appearance.
 *
 * ### Command examples:
 * @code
 * /give @s skull[profile="LordBombardir"] 1 3
 * /give @s skull[profile={name:"LordBombardir"}] 1 3
 * /give @s skull[profile={name:"LordBombardir",sync:false}] 1 3
 * /give @s skull[profile={id:[I;306070887,-820361344,-1837812196,739287108]}] 1 3
 * /give @s diamond[profile="LordBombardir"]
 * @endcode
 */
class ProfileComponent final : public ItemComponent {
public:
    static constexpr std::string_view Id = "profile";

    [[nodiscard]] std::string_view getId() const override { return Id; }

    MYCOMPANION_NDAPI ll::Expected<CompoundTagVariant> normalize(CompoundTagVariant const& raw) const override;

    MYCOMPANION_API void apply(ItemStackBase& stack, CompoundTagVariant const& value) const override;

    MYCOMPANION_NDAPI static std::optional<Profile> get(ItemStackBase const& stack);

    MYCOMPANION_NDAPI static std::optional<Profile> decode(CompoundTagVariant const& value);

    MYCOMPANION_NDAPI static CompoundTag encode(Profile const& profile);
};

} // namespace companion
