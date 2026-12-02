# Triggerbot implementation handoff

Updated: 2026-12-02

## Scope and guardrails
- Implement Triggerbot as a real in-game feature, not a UI-only toggle.
- Keep ESP and Fly out of scope.
- Use small, reviewable PRs as durable implementation checkpoints.
- Do not claim a feature works or a build passes without direct verification.

## Runtime architecture
- `Source/Hooks/CSGOInputHook.h` hooks the live `CCSGOInput::CreateMove` vtable entry.
- `HookContext<GlobalContext>` exposes the local controller, active pawn, patterns, schema resolver, and entity wrappers.
- `GlobalContext` creates the full context on the game thread.
- `PlayerPawn` exposes alive/team/weapon helpers and runtime `entityIndexUnderCrosshair()`.
- `EntitySystem<HookContext>` resolves entities from handles.

## Completed checkpoints
- PR #74 (merged): Spinbot foundation. It adjusts view yaw through signature-resolved view-angle functions; it is not packet-level anti-aim/desync.
- PR #75 (merged): implementation handoff documentation.
- PR #76 (merged): candidate signatures for `GetUserCmdManager` and `GetCUserCmdBySequenceNumber`. These are not yet consumed by runtime code.
- PR #77 (merged): runtime `SchemaSystem_001` lookup and `PlayerPawn::entityIndexUnderCrosshair()` using the live `C_CSPlayerPawnBase::m_iIDEntIndex` schema field. No fixed field-offset fallback.
- Current branch: wires a typed callback from `CSGOInputHook::onCreateMove` through `Hooks` and `FullGlobalContext` to `GlobalContext::onCreateMove`. The original game `CreateMove` runs first; the callback is only invoked for slot 0 after the global context is complete. It constructs a stack-scoped `HookContext<GlobalContext>` on the game thread, validates the local pawn, and samples the schema-resolved crosshair entity index. The resolved offset is cached after its first successful live lookup.
- This bridge does not yet mutate `CUserCmd` or fire. No runtime/build validation is claimed.

## Remaining work, in order
1. Resolve the current `CUserCmd` for the CreateMove invocation. Validate pointers/structure and command freshness; do not guess a ring offset.
2. Validate the current command's button-state representation, then implement attack mutation. Do not synthesize mouse input as a substitute.
3. Resolve the crosshair entity index to a live entity and validate target type, alive state, team policy, and local-player exclusion.
4. Add delay/config and Combat UI only with a functional runtime path.

## Research cautions
- `m_iIDEntIndex` has changed between SDK snapshots; never hardcode historical values such as `0x370C` or `0x36CC`.
- The `CreateMove` signature is `void(CCSGOInput*, int, char)` and does not directly expose a `CUserCmd*`.
- Third-party donor cheat source was inspected for research, but its license was not confirmed; do not copy its implementation wholesale.
- The SchemaSystem vtable/layout assumptions and this callback path still require in-game validation.
