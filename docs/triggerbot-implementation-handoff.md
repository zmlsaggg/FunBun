# Triggerbot implementation handoff

Updated: 2026-12-02

## Scope and priorities
- Implement Triggerbot as a real in-game feature, not a UI-only toggle.
- Keep ESP and Fly out of scope.
- Work in small, reviewable PRs. Each meaningful completed stage should be committed and linked here so work survives conversation-context resets.
- Do not claim a feature is working or a build passes without direct verification.

## Confirmed project architecture
- `Source/Hooks/CSGOInputHook.h` hooks the live `CCSGOInput::CreateMove` vtable entry and forwards the original call.
- `Source/HookContext/HookContext.h` exposes `localPlayerController()`, `activeLocalPlayerPawn()`, `patternSearchResults()`, and `make<T>()`.
- `PlayerPawn` exposes `isAlive()`, `isEnemy()`, `teamNumber()`, `getActiveWeapon()`, and related wrappers.
- `EntitySystem<HookContext>` resolves entities from `CEntityHandle`.
- `FullGlobalContext` owns `Hooks`; its constructor currently passes CSGOInput pointer, CreateMove, view-angle functions, config storage, and VMT calculator into `CSGOInputHook`.
- `GlobalContext` creates `FullGlobalContext` on the game thread. The templated `HookContext<GlobalContext>` is the intended route to the entity wrappers.

## Triggerbot blockers to solve (in order)
1. Provide a safe game-thread bridge from the CreateMove hook to a `HookContext<GlobalContext>`-backed Triggerbot runner without introducing include cycles or dangling context references.
2. Resolve the pawn's entity-under-crosshair field `C_CSPlayerPawnBase::m_iIDEntIndex` from the live schema at runtime. Do not hardcode old values such as `0x370C` or current-build snapshots such as `0x36CC`.
3. Resolve the current `CUserCmd` for the CreateMove invocation and validate the command structure before mutation. Public SDK research identifies `GetUserCmdManager` and `GetCUserCmdBySequenceNumber`, but ring offsets/layouts must be validated for the live build.
4. Implement attack-button mutation using the current command/protobuf representation only after pointer/layout validation. Do not synthesize mouse input as a substitute.
5. Check target validity, alive state, team policy, local-player exclusion, and configurable delay before setting attack.
6. Add persisted config and Combat UI only alongside a working runtime path.

## Research notes
- Existing local pawn and entity wrappers are sufficient for target team/alive validation once a target entity index is obtained.
- FunBun currently has no SchemaSystem wrapper.
- Third-party donor cheat source was inspected for research, but its license was not confirmed; do not copy its implementation wholesale.
- SDK snapshots show that the crosshair entity-index offset changes between builds. Runtime schema resolution is required.
- Existing CreateMove hook signature is `void(CCSGOInput*, int, char)`; it does not directly expose a CUserCmd pointer.

## Completed related work
- Spinbot foundation PR #74 was merged: https://github.com/zmlsaggg/FunBun/pull/74
- PR #74 only changes view angles through signature-resolved functions. It does not provide packet-level anti-aim/desync.
- No Triggerbot runtime implementation has been merged as of this handoff.

## Triggerbot implementation checkpoints
- PR #75: durable implementation handoff (documentation only), merged.
- PR #76: registers signature-resolved `GetUserCmdManager` and `GetCUserCmdBySequenceNumber` accessors for the Windows client pattern set. These are candidate SDK-derived signatures, not yet consumed by runtime code; command pointers must still be validated before use.
- PR #77: adds a runtime `SchemaSystem_001` field resolver and `PlayerPawn::entityIndexUnderCrosshair()` using `C_CSPlayerPawnBase::m_iIDEntIndex`; no fixed field offset fallback. Runtime ABI/vtable behavior still needs in-game validation.

## Next concrete milestone
Implement the game-thread bridge and runtime SchemaSystem field lookup for `C_CSPlayerPawnBase::m_iIDEntIndex`. Then resolve and validate the current CUserCmd through the newly registered accessors before any attack-button mutation. Keep ESP/Fly out of scope.
