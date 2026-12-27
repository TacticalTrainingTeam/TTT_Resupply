# Workshop text

Copy the two blocks into the publish dialog. Keep the text in step with the [README](../../README.md). Published as a test release on the [Workshop](https://reforger.armaplatform.com/workshop/6B35B5016ED8593B). Before each update, check the claims against the tests in [WORKBENCH_SETUP.md](../WORKBENCH_SETUP.md). Check these two claims in particular and remove them if they do not hold: turning vehicles into resupply points, and support for modded equipment.

## Summary

```text
Resupply crates filled with what your side actually carries.
```

## Description

```text
Your squad is down to its last magazine? Call in a crate that was packed for exactly your loadout!

TTT Resupply records the equipment players carry when they first spawn and uses it to fill resupply crates. Each crate holds supplies of one type for a squad of eight, based on the average loadout of the player's faction. No item lists need to be maintained, and modded equipment is included.

FEATURES
- Automatic recording of carried supplies in the background
- Separate crates for ammunition, grenades, launchers, explosives, medical supplies (A and B) and equipment
- Crates can be carried or dragged from the interaction menu. Crates over 40 kg can only be dragged
- Resupply points can be placed in the Workbench or by the Game Master
- The Game Master can turn existing objects and vehicles into resupply points during the mission
- Optional stock limit per crate type, separate for each resupply point. Without a limit, supplies are unlimited
- Adjustable faction, available crates and waiting time
- English and German

HOW TO USE
1. Load the mod. Game modes based on the standard game mode need no further setup.
2. Place a resupply point (Prefabs/ResupplyPoints/TTT_RSP_ResupplyPoint.et) in the mission, or create one as Game Master.
3. Players request a crate at the resupply point. It appears nearby.
4. Look at the crate and choose Carry crate or Drag crate. To put it down, look at it and choose Put down crate, or press Ctrl+X.

Without a resupply point, the mod only records supplies and does not affect the mission.

NOTES
- Weapons and clothing are not included.
- Needs ACE Core Dev for carrying and dragging. It is downloaded automatically.

Created by the Tactical Training Team (TTT).
```
