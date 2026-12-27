# Contributing

How to work on TTT Resupply. What the mod does is in the [README](README.md).

## Set up

1. Clone this repository and download [ACE Core Dev](https://reforger.armaplatform.com/workshop/65AD7D0D9941A380) from the Workshop.
2. In the Arma Reforger Tools launcher, add both existing projects: `addon/addon.gproj` and `dev/addon.gproj`.
3. Open **TTT Resupply Dev**. It loads the mod as well.
4. Open the Script Editor and compile the scripts.
5. Continue with [docs/WORKBENCH_SETUP.md](docs/WORKBENCH_SETUP.md).

Commit the `.meta` files Workbench creates. Move and rename resources inside Workbench, so references stay intact.

## Two projects

| Project | Purpose |
|---|---|
| `addon` | The mod. This is the only project to publish |
| `dev` | Test world. Depends on the mod. **Never publish it** |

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
| `docs/workshop` | Workshop text and images |

## Documentation

| File | Content |
|---|---|
| [docs/RESUPPLY_PLAN.md](docs/RESUPPLY_PLAN.md) | Design, default decisions, build order and test cases |
| [docs/WORKBENCH_SETUP.md](docs/WORKBENCH_SETUP.md) | Setup and test steps in Workbench, publishing and images |

## Pull requests

Say what changed and why, and how you tested it: compiled in Workbench, played in the test world, tested on a dedicated server if it changes the network. Add a line to [CHANGELOG.md](CHANGELOG.md).
