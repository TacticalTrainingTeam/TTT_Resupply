# Workbench setup and first test

The scripts are written but have never been compiled. Do these steps in order, and stop at the first one that fails.

## 1. Compile

The mod depends on ACE Core Dev (`65AD7D0D9941A380`). Download it from the Workshop first, otherwise the scripts do not compile. `dev/addon.gproj` to the Arma Reforger Tools launcher and open **TTT Resupply Dev**. Compile in the Script Editor and fix all errors before opening the test world. Otherwise Workbench may not know the mod's components, and saving the world could remove them.

## 2. Check the crate prefabs

The crates are in `addon/Prefabs/Crates`. They were written by hand and have not been opened in Workbench yet.

`TTT_RSP_Crate_Base.et` holds everything the crates share. It is based on the game's `EquipmentBoxWooden_01_Base.et`, not on the finished US and USSR boxes, because those probably have an arsenal. All variants inherit from it and set their own mesh of the game's wooden box. The variants other than Equipment are smaller, with the values the boxes of TTT_PortableResupplyBoxes had when that mod was still a dependency: 80 kg, volume 80 000, 2x2, and they can be dragged in the inventory. Launchers and Medical can also be picked up and attached. Whatever a box prefab brings along is still removed before filling.

| Crate | Mesh |
|---|---|
| `TTT_RSP_Crate_Ammunition.et` | `EquipmentBoxWooden_Ammunition_01.xob` |
| `TTT_RSP_Crate_Grenades.et` | `EquipmentBoxWooden_Explosives_01.xob` |
| `TTT_RSP_Crate_Launchers.et` | `EquipmentBoxWooden_Launcher_01.xob` |
| `TTT_RSP_Crate_Explosives.et` | `EquipmentBoxWooden_Explosives_01.xob` |
| `TTT_RSP_Crate_Medical_A.et` | `EquipmentBoxWooden_Medical_01.xob` |
| `TTT_RSP_Crate_Medical_B.et` | `EquipmentBoxWooden_Medical_01.xob` |
| `TTT_RSP_Crate_Equipment.et` | `EquipmentBoxWooden_Equipment_01.xob`, base crate values |

There is no Medical C crate, because the category is empty for now.

1. Open `TTT_RSP_Crate_Base.et` and look for load errors. Check that the box is visible.
2. Check that these are present and enabled: `RplComponent`, `ActionsManagerComponent`, `SCR_UniversalInventoryStorageComponent`.
3. Check that there is exactly one inventory storage manager. If the game's box already has one, remove ours (`ScriptedInventoryStorageManagerComponent`).
4. Check that `TTT_RSP_CrateComponent` is there, and that there is no `SCR_ArsenalComponent`. An arsenal would hand out unlimited items.
5. Check that the storage has no default contents under **Multi Slots**.
6. Open each variant and check its model and name.
7. Check that the base crate and every variant have one `TTT_RSP_CarriableCrateComponent`, one `Hierarchy` and three `TTT_RSP_CarryCrateAction` entries.

### Carrying and dragging

The settings are on `TTT_RSP_CarriableCrateComponent` of the base crate and apply to all variants: attachment point for each mode, weight limits (carry 40 kg, drag 0, which means no limit) and the movement limits of ACE.

1. Request a crate. While it is being filled, **Carry crate** and **Drag crate** are greyed out with "Crate is being packed".
2. Carry it. The crate is in front of the chest and does not cover the view. Walking is slow, jumping is not possible, the weapon is put away.
3. Look down at the crate and choose **Put down crate**. It stands on the ground. Repeat with Ctrl+X. Look straight ahead while carrying: doors can still be used.
4. Drag it. The player crouches and can only go backwards.
5. Fill a crate over 40 kg. It can only be dragged. The Equipment crate has no practical limit of its own, so use that one.
6. Put a crate down close to a wall, on a slope, on stairs and inside a building. It must not end up behind the wall or in the air.
7. Launchers and Medical crates also offer the game's own pick up action, which puts them into the inventory.
8. On a dedicated server with two clients: one carries, the other watches, also after joining late. Both see the crate in the same place after it was put down. Kill or disconnect the carrier. Both try to take the same crate at the same moment.
### Limits

The limits are on the storage component of the base crate and apply to all variants:

- `MaxCumulativeVolume` 3000000: volume, apparently in cm³.
- `m_fMaxWeight` 30000: weight, apparently in kg. At 0 the crate accepts nothing.

They are generous on purpose, so a crate that is too small cannot be mistaken for a script error. Lower them later if heavy loads should be split. What does not fit goes into another crate, up to five per request. Anything left after that is listed in the log as an error.

## 3. Test world

The world file was written by hand and has not been opened in Workbench yet.

1. Open `dev/Worlds/TTT_RSP_Test/TTT_RSP_Test.ent`. It is the game's flat test world with a plain game mode, US and USSR factions, loadouts and one spawn point each.
2. Select the game mode entity and check that it has exactly one `TTT_RSP_SupplyDatabaseComponent`. It comes from `addon/Prefabs/MP/Modes/GameMode_Base.et`, which extends the game's base game mode. All the game's own components must still be there as well.
3. Check that **Crates** lists the seven crate prefabs and **Default Crate** is the base crate.
4. Check that the game mode has an `SCR_EntityCatalogManagerComponent`. Sorting is less accurate without it.
5. Save the world.

## 4. Check the resupply point

The prefab is `addon/Prefabs/ResupplyPoints/TTT_RSP_ResupplyPoint.et`, a stack of boxes. It was written by hand and has not been opened in Workbench yet. The test world has one near each spawn point. Either side can use both.

1. Open the prefab and look for load errors. Check that the model is visible and solid.
2. Check that it has `TTT_RSP_ResupplyPointComponent`, `ActionsManagerComponent` and `RplComponent`.
3. Check that the actions manager lists eight `TTT_RSP_RequestCrateAction` entries, each with a different category, all on the context `default`.
4. Check that the context sits where players look at the boxes. Adjust its offset and radius if the actions are hard to reach.
5. In the test world, check that both points stand on the ground and have free space around them.

Settings on `TTT_RSP_ResupplyPointComponent`: faction, blocked categories, cooldown (1 s), stock, the distance in which crates appear (10 m) and **Offer Empty Crates** (off).

### Empty crates

The actions manager also lists eight `TTT_RSP_RequestCrateAction` entries with **Empty** set, one per category. They are only shown when **Offer Empty Crates** is on. For points made by the Game Master it is the checkbox **Resupply: Empty crates** in the properties, also off at first. Then every category that is not blocked is offered empty, also one that no loadout contains. Empty crates use the cooldown, but not the stock.

1. Turn on **Offer Empty Crates** on the point in the test world and play.
2. The point offers "Request empty crate" for all eight categories.
3. Request each one. The crate appears and is empty.
4. Set a stock of 1 for Ammunition and request it once. The full crate is then refused, the empty one is still offered.
5. Block a category. Its empty crate is no longer offered.

### Limited stock

Without any setup every crate is unlimited. To limit a category, add an entry to **Stock** and set the number of crates. Categories that are not listed stay unlimited, so types can be mixed:

| Entry | Result |
|---|---|
| Ammunition, 10 | 10 Ammunition crates |
| Launchers, 2 | 2 Launchers crates |
| No entry for Medical A and B | Unlimited medical crates |

Every depot or vehicle has its own stock. One request uses one crate from the stock, even if a large load is split into several boxes. To not offer a category at all, use the blocked categories.

To turn another object into a resupply point, give it the same three components, or copy them from this prefab. Objects that already have an actions manager keep theirs and only need the eight actions.

## 5. Test

1. Play as a soldier. After about six seconds, the log shows `[TTT Resupply] Recorded supplies of ...` with every item and its crate. The list is printed once per faction, five seconds after the last player was recorded. Players who join later only add one line with the new number of players.
2. Compare the list with the inventory. Look for missing items, items in the wrong crate, and `Unknown item` warnings.
3. Go to the resupply point. Only crates with something in them are offered.
4. Request each crate and compare its contents with the log. With one player, a crate holds eight times what that player carries.
5. Repeat on a dedicated server with two clients, where both request at the same moment. Only one crate may appear.

## 6. Game Master

Do this after the test above works. Everything here was written by hand and has not been opened in Workbench yet.

The test world has no Game Master, so use a Game Master mission. It needs no preparation: the recorder is part of every game mode based on `GameMode_Base.et`. First play it without creating a resupply point. The log lists the recorded supplies, and players notice nothing else.

### Check the files

| File | What to check |
|---|---|
| `Prefabs/ResupplyPoints/TTT_RSP_AttachedPoint.et` | The invisible helper. It has a box on the `Interaction` layer, sixteen actions (eight of them for empty crates) and no model |
| `PrefabsEditable/ResupplyPoints/E_TTT_RSP_ResupplyPoint.et` | The placeable resupply point. It has `SCR_EditableEntityComponent` and is flagged as placeable |
| `Configs/Editor/ActionLists/Context/TempEdit.conf` | Shows our two actions **and** the game's own |
| `Configs/Editor/AttributeLists/Edit.conf` | Shows our thirteen settings **and** the game's own |
| `Configs/Editor/PlaceableEntities/Objects/Structures_Military.conf` | Shows our prefab **and** the game's own |

If a config shows only our entries, the game's entries are gone for every Game Master. Do not publish it. Create the file again with **Override in TTT Resupply** and add our entries there.

### Test the right-click option first

This is the part most likely to fail, because the actions sit on an invisible helper. Test on a dedicated server with a second client.

1. As Game Master, right-click a crate and choose **Make resupply point**. The actions appear on the side closest to the click, at chest height at most.
2. As a player, go to that side. The crate requests are offered and work.
3. Repeat with a tent and a truck. On the truck, doors and cargo must still be usable.
4. Drive the truck away. The requests move with it, also for the second client.
5. Walk or fly far away as the second client and come back. The requests are still there. Then drive the truck far away while the second client stays. The old spot offers nothing.
6. Select two tents and make both a resupply point at once. Each tent has its own requests.
7. Choose **Remove resupply point**. The requests disappear for both.
8. Delete one resupply point object and blow up another. The requests disappear as well.

If the actions never appear, check the size of the box and the context radius on `TTT_RSP_AttachedPoint.et` first. Until that works, use the placeable point.

### Translations

All texts are in `addon/Language/TTT_Resupply_localization.st`, in English and German. To change one, open the file in the **String Editor**, edit it and build the runtime tables. The game only reads the two `.conf` files next to it.

1. Open the string table and check that it lists all texts in both languages. Umlauts must be correct.
2. Set the game to German, then to English. Check the requests, the crate names, the right-click options and the properties.
3. If a text starts with `#TTT_RSP-`, the table is not loaded. Check the string table under **Widget Manager** in the project settings of TTT Resupply.
4. Set the game to a third language, such as French. The texts should be English. If keys appear instead, add that language to the project settings.

Log messages are always English.

### Test the rest

1. Place **Resupply Point** from the asset browser, under military objects.
2. Open the properties of both kinds of points. Change each setting and check it as a player on the second client. With **Resupply: Empty crates** ticked, the empty crates are offered as well. The log shows no `Virtual Machine Exception`.
3. Set Ammunition to 2 and leave the rest at 0, which means unlimited. The request shows "(2 left)" and is refused after two crates. Medical crates are still available.
4. Right-click the point and choose **Restock resupply point**. The request shows "(2 left)" again. The option is hidden for points without a limit.
5. Make a second point and check that its stock is separate.
6. In Workbench, set a stock of 100 and a faction key that does not exist. The log warns about the faction. In the properties, the stock slider goes up to 100 and the faction is "Unknown faction (nobody)". Change only the faction. The stock stays as it was.
7. Open the properties of an ordinary object. None of our settings are shown.

Only objects the Game Master can select can become resupply points. Buildings that are part of the map cannot. Points made with a right-click are not stored in Game Master saves.

## Other missions

Missions need no setup. To change squad size, multiplier, item rules or crates for one mission, select its game mode and edit `TTT_RSP_SupplyDatabaseComponent`. Do not add a second one.

Only a game mode that is not based on `GameMode_Base.et` needs the component added by hand, with the crate settings copied from that file. The log shows a warning when a Game Master makes a resupply point without it.

## Things to look at closely

| Check | Why |
|---|---|
| Radios, GPS and flashlights in equipment slots are listed | Unclear whether `GetItems()` covers these slots |
| A disposable launcher is counted once and its built-in round not at all | Depends on how the prefab is built |
| RPG rockets are under Launchers, 40 mm grenades under Ammunition | Recognised by magazine type |
| Pouches, vests and dog tags are not listed | Recognised by their components |
| With ACE: a medic's kit is listed once and its contents are not | Depends on how the game reports items inside a kit |
| No `Consumable is not known as medical` warning for medical items | If there is one, add an item rule for that prefab |
| No `items did not fit` error | The volume or weight limit is too low or still 0, or the inventory was not ready |
| No `Item failed after the crate was done` error | The game reported a failed item later than expected |
| Items taken from a crate do not come back | If they do, the crate still has an arsenal component |
| Crates near buildings or on slopes | The free spot search only looks at terrain |

## Lobby

If the lobby does not use the standard spawn system, the log stays empty after spawning. The lobby then calls this on the server, once the player has their gear:

```c
TTT_RSP_SupplyDatabaseComponent database = TTT_RSP_SupplyDatabaseComponent.GetInstance();
if (database)
	database.RegisterPlayer(playerId);
```

## Publishing

Publish only the `addon` project (grey preview), never `dev` (red preview).

The summary and description for the workshop are in [workshop/DESCRIPTION.md](workshop/DESCRIPTION.md).

| Image | Use |
|---|---|
| `addon/thumbnail.png` | Mod preview, 512 x 512 |
| `docs/workshop/preview_16x9.png` | Wide preview, 1280 x 720, if the publish dialog asks for one |
| `docs/workshop/workshop_1920x1080.png` | Full-size wide preview, 1920 x 1080, source of `preview_16x9.png` |
| `docs/workshop/banner_1280x320.png` | Banner, 1280 x 320, for page headers such as the wiki or Discord |
| `docs/workshop/social_1280x640.png` | Social preview, 1280 x 640, for link previews such as the GitHub repository |
| `docs/workshop/ttt-logo.png` | Original logo without text, for textures such as mission images |

The logo and colours come from the [TTT corporate design page](https://wiki.tacticalteam.de/de/TTT-PR/Corporate-Identity). It allows use in other media only after checking with the PR team, so do that before the first public release.
