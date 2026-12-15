# TTT Resupply

Arma Reforger mod. Records what players carry at mission start and lets logistics request crates with one squad's worth of supplies from designated resupply points.

**Status:** the scripts for the database, crates and resupply point are written, but have not been compiled or tested in Workbench. Prefabs are still missing.

The full design and build order: [docs/RESUPPLY_PLAN.md](docs/RESUPPLY_PLAN.md)

## Open it in Workbench

1. Clone this repository.
2. In the Arma Reforger Tools launcher, add the existing project and select `addon.gproj`.
3. Open the Script Editor and compile the scripts.
4. Continue with [docs/WORKBENCH_SETUP.md](docs/WORKBENCH_SETUP.md).

Commit the `.meta` files Workbench creates. Move and rename resources inside Workbench, so references stay intact.

## Folders

| Folder | Contents |
|---|---|
| `Configs/TTT_Resupply` | Category overrides, medical A/B/C list |
| `Language` | Translations (EN/DE) |
| `Prefabs/Crates` | Crate prefabs, one per category |
| `Prefabs/ResupplyPoints` | Ready-made resupply point and Game Master helper |
| `Scripts/Game/TTT_Resupply` | Scripts. Class prefix `TTT_RSP_` |
| `Worlds` | Test world |
| `docs` | Plan |
