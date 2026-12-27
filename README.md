<img src="docs/workshop/banner_1280x320.png" alt="TTT Resupply" width="100%">

# TTT Resupply

Your squad is down to its last magazine? Call in a crate that was packed for exactly your loadout!

TTT Resupply records the equipment players carry when they first spawn and uses it to fill resupply crates. Each crate holds supplies of one type for a squad of eight, based on the average loadout of the player's faction. No item lists need to be maintained, and modded equipment is included.

> **Status: test release 1.0.1 on the [Workshop](https://reforger.armaplatform.com/workshop/6B35B5016ED8593B).** The scripts compile, and all prefabs, configs and the test world load in Workbench without errors. In the test world the supplies are recorded and an Equipment crate was requested and filled. The other crates, dedicated servers and the Game Master are not tested yet. Carrying and dragging is newer than this release. It passed scripted tests in Workbench and on a local dedicated server with one client, but has not been played with several players.

## Features

- Automatic recording of carried supplies in the background
- Separate crates for ammunition, grenades, launchers, explosives, medical supplies (A and B) and equipment
- Crates can be carried or dragged from the interaction menu. Crates over 40 kg can only be dragged
- Resupply points can be placed in the Workbench or by the Game Master
- The Game Master can turn existing objects and vehicles into resupply points during the mission
- Optional stock limit per crate type, separate for each resupply point. Without a limit, supplies are unlimited
- Adjustable faction, available crates and waiting time
- Optional empty crates of every type, for example to pack by hand. Off by default, turned on at the point or by the Game Master in its properties (tested with scripts, not in the Game Master window)
- English and German

## How to use

1. Load the mod. Game modes based on the standard game mode need no further setup.
2. Place a resupply point (`Prefabs/ResupplyPoints/TTT_RSP_ResupplyPoint.et`) in the mission, or create one as Game Master.
3. Players request a crate at the resupply point. It appears nearby.
4. Look at the crate and choose **Carry crate** or **Drag crate**. To put it down, look at it and choose **Put down crate**, or press Ctrl+X.

Without a resupply point, the mod only records supplies and does not affect the mission.

## Notes

- Weapons and clothing are not included.
- Needs [ACE Core Dev](https://reforger.armaplatform.com/workshop/65AD7D0D9941A380) for carrying and dragging. The Workshop downloads it automatically.

Created by the Tactical Training Team (TTT).

## Contributing

How to work on the mod is in [CONTRIBUTING.md](CONTRIBUTING.md).

## License

[MIT](LICENSE). The TTT logo is not included in the license.
