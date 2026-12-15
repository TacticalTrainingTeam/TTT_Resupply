# Workbench setup and first test

The scripts are written but have never been compiled. Do these steps in order, and stop at the first one that fails.

## 1. Compile

Add `addon/addon.gproj` and `dev/addon.gproj` to the Arma Reforger Tools launcher and open **TTT Resupply Dev**. Compile in the Script Editor and fix all errors before opening the test world. Otherwise Workbench may not know the mod's components, and saving the world could remove them.

## 2. Crate prefab

The crate must be a normal storage crate, not an arsenal box:

| | Arsenal box | Normal storage crate |
|---|---|---|
| Contents | A menu that creates a new item each time one is taken | Real items. Once taken, they are gone |
| Limits | Do not restrict what it offers | Volume and weight |

1. Pick a vanilla crate and create an inherited prefab in `addon/Prefabs/Crates`, for example `TTT_RSP_Crate_Base.et`.
2. If it has an `SCR_ArsenalComponent`, remove or disable it. Otherwise players could take unlimited items.
3. Check that it has a `RplComponent`, an `SCR_UniversalInventoryStorageComponent` and an inventory storage manager. Add what is missing.
4. Set both limits on the storage component:
   - `MaxCumulativeVolume`: volume, apparently in cm³.
   - `m_fMaxWeight`: weight, apparently in kg. **The default is 0, and then the crate accepts nothing.**
5. Remove any default contents.
6. Add `TTT_RSP_CrateComponent`.

Start with generous limits, for example 3000000 and 30000, which the Overthrow mod uses for its ammo boxes. A crate that is too small then cannot be mistaken for a script error.

Lower the limits later if heavy loads should be split. What does not fit goes into another crate, up to five per request. Anything left after that is listed in the log as an error.

One crate is enough for the first test. The eight variants can follow.

## 3. Test world

The world file was written by hand and has not been opened in Workbench yet.

1. Open `dev/Worlds/TTT_RSP_Test/TTT_RSP_Test.ent`. It is the game's flat test world with a plain game mode, US and USSR factions, loadouts and one spawn point each.
2. Select the game mode entity and check that it has `TTT_RSP_SupplyDatabaseComponent`. Add it if it is missing.
3. Set **Default Crate** to the crate prefab.
4. Check that the game mode has an `SCR_EntityCatalogManagerComponent`. Sorting is less accurate without it.
5. Save the world.

## 4. Resupply point

1. Create a prefab in `addon/Prefabs/ResupplyPoints` from any suitable object.
2. Add a `RplComponent` and `TTT_RSP_ResupplyPointComponent`.
3. Add an `ActionsManagerComponent` with one context.
4. Under **Additional Actions**, add `TTT_RSP_RequestCrateAction` eight times, one per category, all on that context. Set the duration to about 5 seconds.
5. Place the prefab in the test world, near the US spawn point.

## 5. Test

1. Play as a soldier. After about a second, the log shows `[TTT Resupply] Recorded supplies of ...` with every item and its crate.
2. Compare the list with the inventory. Look for missing items, items in the wrong crate, and `Unknown item` warnings.
3. Go to the resupply point. Only crates with something in them are offered.
4. Request each crate and compare its contents with the log. With one player, a crate holds eight times what that player carries.
5. Repeat on a dedicated server with two clients, where both request at the same moment. Only one crate may appear.

## Things to look at closely

| Check | Why |
|---|---|
| Radios, GPS and flashlights in equipment slots are listed | Unclear whether `GetItems()` covers these slots |
| A disposable launcher is counted once and its built-in round not at all | Depends on how the prefab is built |
| RPG rockets are under Launchers, 40 mm grenades under Ammunition | Recognised by magazine type |
| Pouches and vests are not listed | Recognised as clothing or storage |
| No `items did not fit` error | The volume or weight limit is too low or still 0, or the inventory was not ready |
| Items taken from a crate do not come back | If they do, the crate still has an arsenal component |
| Crates near buildings or on slopes | The free spot search only looks at terrain |

## Lobby

If the lobby does not use the standard spawn system, the log stays empty after spawning. The lobby then calls this on the server, once the player has their gear:

```c
TTT_RSP_SupplyDatabaseComponent database = TTT_RSP_SupplyDatabaseComponent.GetInstance();
if (database)
	database.RegisterPlayer(playerId);
```
