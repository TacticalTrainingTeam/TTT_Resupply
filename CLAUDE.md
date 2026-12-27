# TTT Resupply (TTT_Resupply)

Arma Reforger mod: records what players carry at their first spawn and fills resupply crates to match. It runs on servers next to many other mods and must load cleanly beside them; missions and other mods should be able to build on it.

- **Prefix**: `TTT_RSP_`
- **Projects**: `addon` is the mod and the only one to publish, `dev` is the test project and is never published
- **Hard dependencies**: the base game and ACE Core Dev (`65AD7D0D9941A380`), whose `ACE_CarriableEntityComponent` is the base for carrying crates. ACE is GPL: build on its classes, never copy its code into this repo. TTT_PortableResupplyBoxes (`698888C84EC267CD`) was one until its box values were moved into our crate prefabs
- **Docs**: `docs/RESUPPLY_PLAN.md` (design, decisions, test cases), `docs/WORKBENCH_SETUP.md` (setup, tests, publishing)

## Guiding principles

When a rule below conflicts with these, these win.

1. **Smallest change that solves the problem.** Targeted fixes over rewrites. Don't refactor, rename or reformat outside the task; propose it separately.
2. **Simple over clever.** No new abstraction layers, generic managers or configurability nobody asked for. A helper earns its place when it is used in several places today.
3. **Reuse before you write.** If the game or a dependency already provides it, inherit from it or call it. The repo should only contain what is specific to it.
4. **Be a good neighbour.** Other mods change the same vanilla classes and prefabs. Always call `super`, override as little as possible, keep public contracts stable.
5. **Match the surroundings.** Follow the patterns of the file and folder you are editing.
6. **Done means verified and documented.** It compiles and loads in Workbench, docs and changelog are updated, and you say what was and wasn't tested in game.

If a task is ambiguous or seems to need a large change, propose the approach and a smaller alternative before writing code.

## Specific to this repo

- The point of the mod is that **nobody maintains item lists**. Sort items by what they are (`TTT_RSP_ItemClassifier`, rules in `Configs/TTT_Resupply`), never by naming modded items in scripts.
- Without a resupply point the mod only records and changes nothing in the mission. Keep it that way.
- `Prefabs/MP/Modes/GameMode_Base.et` extends the game's base game mode, so it reaches every game mode built on it. Keep its name and ID, and check that all vanilla components are still there.
- The configs in `Configs/Editor` extend vanilla lists. If one shows only our entries, the vanilla ones are gone for every Game Master: don't publish that.
- Crates must not have an `SCR_ArsenalComponent`: it would hand out unlimited items.
- What doesn't fit goes into another crate, up to five per request. What is left after that is logged as an error, never dropped silently.
- Two players may request at the same moment: the server checks cooldown and stock.
- When you create a prefab or config, check that Workbench saved it in **TTT Resupply** and not in the dev project.

## The game as the baseline

The vanilla systems come first. ACE Core Dev is a dependency for carrying crates only; ask before using it for anything else.

| Need | Use |
|---|---|
| Behaviour on an entity | A `ScriptComponent` on the prefab, set up through `[Attribute()]` |
| Changing a vanilla class | `modded class`, `super` first |
| Reacting to change | The class's `ScriptInvoker`s (`Insert`, and `Remove` in `OnDelete`), not polling |
| Delays and repeated checks | `GetGame().GetCallqueue().CallLater`, removed in `OnDelete` |
| State for all machines | `[RplProp()]` with `onRplName`, `Replication.BumpMe()` on the server |
| Client asks the server | `[RplRpc(RplChannel.Reliable, RplRcver.Server)]` on the player controller |
| Interactions | `ScriptedUserAction` in the prefab's `ActionsManagerComponent` |
| Mission settings | Attributes on a component, or fields on `SCR_MissionHeader` |
| Game Master settings | Editor attributes and context actions |
| Texts | String table (`.st`) with English and German |

Read the vanilla script before you build on it, and name the class or function in the comment if the code depends on how it works. Published source: <https://github.com/BohemiaInteractive/Arma-Reforger-Script-Diff>.

## Public contract

Missions, servers and other mods depend on these. Treat them as a contract.

- **Never change after the first release:** the GUID in `addon.gproj`, resource GUIDs in `.meta` files, and prefab paths, faction keys and attribute names that missions use. Renaming an attribute silently drops the value a mission has set.
- New attributes get a default that keeps the old behaviour.
- **Deprecate, don't break**: keep the old name working, note it in the docs and changelog, remove it only when the user agrees.
- Nothing in the published project may reference its dev project. Addons only needed for testing are dependencies of the dev project.

## Enforce Script

- Every class, enum and config starts with `TTT_RSP_`. So does every member or method added to a vanilla class through `modded class`, so it can't clash with another mod.
- Tabs, braces on their own line, `m_` members with type letters (`m_bBooting`, `m_fRange`, `m_aSlots`, `s_` for static), a `//---` line between methods, as in the vanilla scripts.
- `//!` comments on classes and non-obvious methods: what it is for, which machine it runs on, which vanilla behaviour it relies on. Not what the code does line by line.
- Guard clauses with an early `return`. Null-check every `FindComponent` and `Cast`.
- Log with the tag `[TTT Resupply]` and a `LogLevel`. No log spam in normal operation.
- Test-only and Workbench-only code goes in the dev project or behind `#ifdef WORKBENCH`.

Known traps:

- A `modded class` **with a constructor** on a `[BaseContainerProps]` class makes every config drop its fields of that type ("Unknown keyword/data"). Plain fields and static members are fine.
- Changing the state inside its own invoker (such as `SetPower` in `m_OnPowerChanged`) is a recursive invoke and throws. Do it a frame later.
- What a component needs from other entities may not exist yet in `OnPostInit` or `EOnInit`: init order between entities is not guaranteed.
- World Editor play mode runs without a mission header: `GetGame().GetMissionHeader()` is null there.

## Replication and performance

- The server decides. Check every client request again on the server; a hidden button is not protection.
- Guard server logic with `Replication.IsServer()`. UI and local player logic doesn't run on a dedicated server.
- Set `RplProp`s on the server only, then `Replication.BumpMe()`. A late joiner must end up with the same state, so don't rely on an RPC alone for anything that lasts.
- Play mode in Workbench is host and client in one and hides most replication bugs. Peer Tool or a dedicated server shows them.
- Costs multiply by every entity and client. No per-frame work where an invoker or a slow `CallLater` does it. Hooks that run for every hit, item or character leave early and cheaply.

## Prefabs, configs and other resources

- A resource is referenced as `{GUID}path`. **Always commit the `.meta` file**, never invent or copy a GUID, and look up the real one before writing a reference. Move and rename inside Workbench, so references stay intact.
- Inherit from the vanilla or dependency prefab and write only what differs. Component and slot IDs must match the parent's, otherwise you add a second one instead of changing the first.
- Overriding a vanilla prefab or config (same path and GUID) affects every mission. Check in Workbench that the original entries are still there next to ours.
- An inventory that is too small drops what doesn't fit at spawn, without an error. Check volume and size as well as weight.
- `.et`, `.conf` and `.layer` files can be edited as text. Save or discard open edits in Workbench first, or it overwrites the file; reopen the resource afterwards.
- Workshop mods have their own licenses. Refer to their files by name; don't copy them into this repo without checking the license.

## Workbench

- **Start it with the addon folders.** With only `-gproj`, local dependencies are not found ("dependency can't be added") and the scripts don't load. Open the dev project (`dev/addon.gproj`) and pass `-addonsDir` with this repo's `addon` folder, the game's `addons` folder and the Workshop download folder (which must contain ACE Core Dev), separated by commas.
- Dependencies are only read at start: restart Workbench after changing an `addon.gproj`.
- Errors are in `Documents/My Games/ArmaReforgerWorkbench/logs/<newest>/console.log`. Look for `SCRIPT    (E)` and `Can't compile`, and compare with a run before your change: vanilla and other mods log errors too.
- Before you trust a test after a script change, check that the log shows a recompile. If a reload did nothing, restart Workbench.
- Never close or kill a Workbench you didn't start: the user may have unsaved work in it.

With the enfusion-mcp tools (seen with 0.6.1):

- They copy handler scripts to `Scripts/WorkbenchGame/EnfusionMCP/` in the open project. Open the dev project, and **never commit or publish them**.
- Only one Workbench holds the connection. Check with `wb_state` that it is the project you mean.
- `wb_open_resource` on a world may time out although it loads; the log tells. `wb_reload` often does nothing.
- `asset_search`, `game_read` and `game_browse` can come back empty. Then read the game directly: `addons/data/resourceDatabase.rdb` has the GUIDs, the `data*.pak` files have prefabs and scripts (`FORM`/`PAC1`, `FILE` chunk tree, zlib). Extract to a scratch folder, never into the repo. `api_search` works for class members.
- `wb_entity_modify` can't set properties inside array items. Edit the layer or prefab as text instead.

## Documentation and texts

- `README.md` for users, `docs/WORKBENCH_SETUP.md` for setup and test steps, `docs/RESUPPLY_PLAN.md` for design and decisions.
- User docs are for players and mission makers: what it does and how to use it, in plain language. Developer docs say how it works and why.
- Every in-game text is in the string table in English and German. The game reads the built `.conf` files next to the `.st`, so update both.
- Don't claim more than was tested. State open tests in the README status and the Workshop text.

A behaviour change without matching docs updates is incomplete.

## Git, changelog and releases

- Commit or push only when the user asks. Larger work goes on a branch and through a pull request; small changes may go straight to `main` if the user says so.
- One topic per commit. The message is a plain imperative sentence that says what changes for the user, such as "Fix the briefing map for other players".
- `CHANGELOG.md` follows [Keep a Changelog](https://keepachangelog.com/en/1.1.0/). Every user-visible change adds a line under *Unreleased*.
- **Versioning is done through Workbench**, in the publish dialog. GitHub only hosts the most recent code: no version tags, no GitHub releases, no version bumps in the repo. Where the README or changelog names a version, it follows the Workshop page (fetch it fresh, it is cached).
- Publishing is done by the user in Workbench, from a committed state, with only the published project open. The texts are in `docs/workshop/DESCRIPTION.md`. The license there is the text of `addon/LICENSE.txt` (MIT).

## Verification

1. The scripts compile in Workbench and the log has no new errors.
2. Prefabs, configs and worlds you touched open without errors.
3. In the test world, compare the "Recorded supplies" log with the inventory, then request the crates you touched and compare their contents.
4. Re-read the diff: minimal, only intended files, `.meta` files included, docs and changelog updated.
5. Say what still needs testing, above all a dedicated server and joining in progress for anything that touches replication.

Report a test only if you ran it. Writing a file or registering a resource doesn't show that it works in the game.

## Don'ts

- No rewrites of working components without agreement.
- No new dependencies without asking: every player has to download them.
- No `modded class` or vanilla prefab override where a component or an inherited prefab does the job.
- No hand-made GUIDs, no missing `.meta` files.
- No Arma 3 habits: no SQF, CBA, `config.cpp`, HEMTT or PBO here, and Arma 3 numbers (ranges, weights, limits) don't carry over unchecked.
