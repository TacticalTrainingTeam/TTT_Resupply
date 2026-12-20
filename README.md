<img src="docs/workshop/banner_1280x320.png" alt="TTT Resupply" width="100%">

# TTT Resupply

Arma Reforger mod. Records what players carry at mission start and lets logistics request crates with one squad's worth of supplies from designated resupply points.

**Status:** the scripts compile, and all prefabs, configs and the test world load in Workbench without errors. In the test world the supplies are recorded and an Equipment crate was requested and filled. The other crates, dedicated servers and the Game Master are not tested yet.

## How it works

Load the mod, nothing else is needed. In every mission it records in the background what players carry at the start. Players notice nothing until the mission has a resupply point or the Game Master creates one. Then crates can be requested there.

The full design and build order: [docs/RESUPPLY_PLAN.md](docs/RESUPPLY_PLAN.md)

## Open it in Workbench

1. Clone this repository.
2. In the Arma Reforger Tools launcher, add both existing projects: `addon/addon.gproj` and `dev/addon.gproj`.
3. Open **TTT Resupply Dev**. It loads the mod as well.
4. Open the Script Editor and compile the scripts.
5. Continue with [docs/WORKBENCH_SETUP.md](docs/WORKBENCH_SETUP.md).

Commit the `.meta` files Workbench creates. Move and rename resources inside Workbench, so references stay intact.

## Two projects

| Project | Purpose |
|---|---|
| `addon` | The mod. This is the only project to publish. |
| `dev` | Test world. Depends on the mod. **Never publish it.** |

Nothing in `addon` may reference anything in `dev`. Addons only needed for testing, such as ACE Medical, belong in the dependencies of `dev`.

When creating a prefab or config for the mod, check that it is saved in **TTT Resupply** and not in the dev project.

## Folders

| Folder | Contents |
|---|---|
| `addon/Configs/TTT_Resupply` | Category overrides, medical A/B/C list |
| `addon/Configs/Editor` | Game Master entries. These files extend game configs, so keep their names and IDs |
| `addon/Language` | Translations (EN/DE) |
| `addon/Prefabs/Crates` | Crate prefabs, one per category |
| `addon/Prefabs/ResupplyPoints` | Ready-made resupply point and Game Master helper |
| `addon/Prefabs/MP/Modes` | Adds the recorder to the game's base game mode. Keep the file name and ID |
| `addon/PrefabsEditable` | Resupply point for the Game Master asset browser |
| `addon/Scripts/Game/TTT_Resupply` | Scripts. Class prefix `TTT_RSP_` |
| `dev/Worlds/TTT_RSP_Test` | Test world |
| `docs` | Plan, Workbench setup and test guide |
