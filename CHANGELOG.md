# Changelog

All notable changes to this project will be documented in this file.

The format is based on [Keep a Changelog](https://keepachangelog.com/en/1.0.0/),
and this project adheres to [Semantic Versioning](https://semver.org/spec/v2.0.0.html).

## v26.60.0 - 2027-01-01

### Added

- Public C++20 developer API (`companion/api/CompanionApi.h`, `MyCompanion.lib`, `MYCOMPANION_API`) with typed `get*`/`set*` accessors for all 40 built-in components, fluent `companion::api::edit(stack)` builder, universal NBT/SNBT/JSON access, atomic patches, `createItemStack`/`giveItem`, custom component registration with third-party namespaces (`CustomComponentDescriptor` + RAII `ComponentRegistration` and `ItemComponent` subclassing), `ll::event::EventBus` component lifecycle events, and text/SNBT/JSON utilities.
- Optional header-only `companion::api::CompanionService` (`v1`) via `ll::service::ServiceManager` for soft-dependency integration without linking `MyCompanion.lib`.
- Bilingual developer API documentation (`docs/API.md` and `docs/API.ru.md`) linked from `README.md` and `README.ru.md`.
- Automated SDK staging in `xmake.lua` (`after_build`) outputting `bin/lib/MyCompanion.lib` and public headers under `bin/include/companion/`.
- `lip.toml` (format v4) manifest for server and client installation (`mods/MyCompanion/`).

### Changed

- Ported MyCompanion to LeviLamina `26.60.14` (Minecraft Bedrock Client `26.60.5` and BDS `26.60.6`).
- Migrated custom networking to LeviLamina's native custom packet API (6 optional packets with automatic capability discovery and `PacketVersion = 2`, removing manual `hello`/`welcome` wire handshakes).
- Replaced signature-scanned hooks and native calls with exported `MCAPI` bindings wherever available in LeviLamina `26.60.14`.
- Reorganized source layout to `src/<side>/<platform>/companion/` with `source_roots("src")` in `xmake.lua`, migrated internal associative containers to `ll/api/base/Containers.h`, removed obsolete empty hook stubs, and deduplicated command-syntax parsing, component event dispatch, and typed NBT serialization.

### Fixed

- Fixed a client crash on world entry caused by `MinecraftScreenModel::mClient` ABI offset mismatch (`+0x48` control block / `+0x58` client interface).
- Fixed `/data` command registration when the mod is enabled after `ServerCommandRegisterEvent` has already fired.
- Fixed right-clicking a reachable block with an `equippable` block item placing the block and equipping it simultaneously, and prevented the resulting `ClickBlock`/`Use` desync and duplicate `ServerNetId` assignment that caused items to snap back in inventory.

### Removed

- Removed legacy `tooth.json` in favor of `lip.toml`.

## v26.51.0 - 2026-11-30

- Initial release of MyCompanion.
