# Workbench setup and first test

The scripts are written but have never been compiled. Do these steps in order, and stop at the first one that fails.

## 1. Compile

Open `addon.gproj` in Workbench, then compile in the Script Editor. Fix errors before going on.

## 2. Crate prefab

1. Pick a vanilla crate that has an inventory, and create an inherited prefab in `Prefabs/Crates`, for example `TTT_RSP_Crate_Base.et`.
2. Check that it has a `RplComponent`, an inventory storage and an inventory storage manager.
3. Add `TTT_RSP_CrateComponent`.
4. Remove any default contents.
5. Raise the storage's volume and weight limits well above a squad's load.

One crate is enough for the first test. The eight variants can follow.

## 3. Game mode

On the game mode entity of a test world in `Worlds`:

1. Add `TTT_RSP_SupplyDatabaseComponent`.
2. Set **Default Crate** to the crate prefab.

The world also needs a faction manager and an entity catalog manager, which the vanilla game mode prefabs bring along.

## 4. Resupply point

1. Create a prefab in `Prefabs/ResupplyPoints` from any suitable object.
2. Add a `RplComponent` and `TTT_RSP_ResupplyPointComponent`.
3. Add an `ActionsManagerComponent` with one context.
4. Under **Additional Actions**, add `TTT_RSP_RequestCrateAction` eight times, one per category, all on that context. Set the duration to about 5 seconds.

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
| No `items did not fit` error | The crate is too small, or the inventory was not ready |
| Crates near buildings or on slopes | The free spot search only looks at terrain |

## Lobby

If the lobby does not use the standard spawn system, the log stays empty after spawning. The lobby then calls this on the server, once the player has their gear:

```c
TTT_RSP_SupplyDatabaseComponent database = TTT_RSP_SupplyDatabaseComponent.GetInstance();
if (database)
	database.RegisterPlayer(playerId);
```
