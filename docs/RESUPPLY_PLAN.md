# Resupply system: plan

Arma Reforger. API names checked against Bohemia's published script source, version 1.9.0.47 (10 Dec 2026):
https://github.com/BohemiaInteractive/Arma-Reforger-Script-Diff

The existing prefab system and lobby were **not** available when this was written. Places that depend on them are marked **[HOOK]**. All classes and configs use the prefix `TTT_RSP_`.

This mod is a separate addon from the lobby and prefab system. It must work without them: where a **[HOOK]** needs a connection, the lobby mod calls this one, or a small compatibility addon connects the two.

## Status

| Milestone | State |
|---|---|
| 0 Helper test | Helper written, needs the test in Workbench |
| 1 Database and classifier | Works in the test world with US and USSR loadouts |
| 2 Crates | Prefabs load. Equipment crate tested, the others not yet. Carrying and dragging passed scripted tests, also on a local dedicated server with one client |
| 3 Resupply point and actions | Prefab loads and offers crates in the test world. Not tested on a dedicated server |
| 4 Game Master | Compiles, prefabs and configs load. Not tested in a Game Master mission. The right-click option depends on milestone 0 |
| 5 Fit and finish | Translations (EN/DE) written, not tested. The rest is not started |

Next steps in Workbench: [WORKBENCH_SETUP.md](WORKBENCH_SETUP.md)

## What it does

The mod runs in the background of every mission and needs no setup. Without a resupply point it only records, and players notice nothing.

1. When players spawn at mission start, the server records the supplies and equipment in their inventory, with counts.
2. Each item is sorted into one of eight categories: Ammunition, Grenades, Launchers, Medical A, Medical B, Medical C, Explosives or Equipment (other inventory items such as flashlights, GPS devices and radios). Weapons and clothing are not recorded.
3. An object is designated as a resupply point, in Workbench or by the Game Master.
4. A player uses one of eight actions on it. A crate appears holding one squad's worth of that category.

## Default decisions

| Topic | Default | Why |
|---|---|---|
| Source of the item list | What players actually carry, not the whole arsenal | Crates only contain items that fit the mission's weapons, including modded ones |
| One squad's worth | Per item: the total carried at spawn by all players of that squad type on the requester's side, divided by their number, times the squad size (default 8), rounded up. A multiplier (default 1.0) scales it | Crates are requested by logistics specialists for other squads, so the requester's own group says nothing about what is needed |
| Squad types | One type, "standard", for all squads. The average is calculated per type | Squads are expected to have the same setup. A weapons squad can be added later, see "Later: weapons squad" |
| Very rare items | Rounded up to at least 1 | One machine gunner on the side still gets ammunition |
| Late joiners | Added to the database on first spawn. Respawns are ignored | Otherwise counts grow with every death. The database is a snapshot of the starting equipment, so changing sides later is not recorded either |
| Stock | Unlimited, with a 1 s cooldown per point. Each category can get a limit, for example 10 Ammunition and unlimited medical crates. Every depot or vehicle has its own stock. The Game Master can restock it. Crates cannot be returned | Works without setup, can be tightened per mission |
| Who can use a point | Any side, or restricted to one faction | Set on the point |
| Underbarrel grenades | Ammunition | They feed a weapon |
| Smoke, flares and other hand-thrown items | Grenades | |
| Disposable launchers | Launchers, the whole weapon | There is no separate round to resupply |
| Reloadable launchers | Launchers, rounds only, not the tube | |
| Medical crates | Three, by the training needed to use the contents: A everyone, B medic, C doctor | The unit's existing convention from Arma 3 |
| Who can request | Everyone can request every crate. No role or training check | Logistics specialists request the crates, not the people who use the contents. A, B and C only tell the end user what is inside |
| Empty crates | Off. When turned on at a point, an empty crate of every category that is not blocked is offered, also of categories the loadouts do not contain. Faction and cooldown apply, the stock does not | For crates packed by hand. They hold no supplies, so they do not use up the stock. Off by default, so existing missions do not get eight more actions |
| Explosives | Mines, demolition charges, and their detonators and fuzes | A charge without its detonator is useless, so they share a crate |
| Equipment | Inventory items not in the other seven: flashlights, GPS devices, radios (backpack radios too), binoculars, compasses, tools, spare attachments | The small gear a squad loses or breaks |
| Moving crates | Carry up to 40 kg including contents, drag without a limit. Built on ACE Core Dev, a hard dependency | ACE already attaches the object, limits the movement and lets go on death or disconnect. A full crate should not be carried like an empty one |
| Never supplied | Weapons, reloadable launcher tubes, attachments mounted on a weapon, clothing, helmets, vests, normal backpacks | Not inventory items in this sense. Disposable launchers are the exception and stay in Launchers |

## Crate labels

Labels use the US Army classes of supply. NATO shares only Classes I to V, so it has no medical class. The class is display text only: sorting and crate contents depend on the category, never on the class.

| Category | Label (EN) | Label (DE) |
|---|---|---|
| Ammunition | Class V – Ammunition | Klasse V – Munition |
| Grenades | Class V – Grenades | Klasse V – Granaten |
| Launchers | Class V – Launchers | Klasse V – Werfer |
| Explosives | Class V – Explosives | Klasse V – Sprengmittel |
| Medical A | Class VIII – A | Klasse VIII – A |
| Medical B | Class VIII – B | Klasse VIII – B |
| Medical C | Class VIII – C | Klasse VIII – C |
| Equipment | Class II – Equipment | Klasse II – Ausrüstung |

The letters A, B and C are the unit's training levels. They are not the official subclasses VIIIa (medical supplies) and VIIIb (blood products).

Possible later crates: Class I (food and water), Class III (fuel), Class IV (sandbags and barriers).

## Parts

### 1. `TTT_RSP_SupplyDatabaseComponent` (on the game mode, server only)

- Based on `SCR_BaseGameModeComponent`. Added to the game's `GameMode_Base.et` by an override, so every game mode based on it has the recorder. ACE and many other mods do it the same way.
- Hook: `OnPlayerSpawnFinalize_S`. **[HOOK]** If the lobby spawns or possesses characters its own way, this may not fire. In that case the lobby calls `RegisterPlayer(playerId, character)` directly.
- Scans about 1 s after spawn, because inventories may not be filled immediately. **[HOOK]** If the prefab system applies loadouts by script, scan when it reports that it is done.
- The scan reads:
  - inventory items: `InventoryStorageManagerComponent.GetItems()`, for all storage purposes. Radios, GPS devices and flashlights can sit in an equipment slot instead of a pocket, so reading pockets only would miss them
  - of the weapons and clothing this also returns, only disposable launchers and backpack radios are kept
  - weapons: `BaseWeaponManagerComponent.GetWeaponsList()`, then each weapon's muzzles
  - the magazine in the weapon: `BaseMuzzleComponent.GetMagazine()`, or `GetDefaultMagazineOrProjectileName()` if none is loaded
- Stores `faction -> squad type -> category -> prefab -> count` and the number of players per faction and squad type. The type is always "standard" for now, but is stored from the start so adding one later does not change the database. The player ID is remembered so nobody is counted twice.
- Offers `GetSquadSupply(faction, squadType, category)`, which returns a map of prefab to count for one squad. The faction is that of the requesting player.
- Writes the finished database to the log, for checking.

### 2. `TTT_RSP_ItemClassifier`

First match wins. The script checks an item's own components before the catalog where both can tell, because components are always there and catalog entries may be missing.

1. **Item rules**: prefab to category, or `NONE` for items that should never be supplied. Set on `TTT_RSP_SupplyDatabaseComponent`, for modded items that are classified wrongly. Rules for the ACE items and the game's medical kits are built into the script.
2. **Entity catalog**: `SCR_EntityCatalogManagerComponent.GetEntryWithPrefabFromAnyCatalog(ITEM, prefab)`, then its `SCR_ArsenalItem` data:

   | `SCR_EArsenalItemType` | `SCR_EArsenalItemMode` | Category |
   |---|---|---|
   | `LETHAL_THROWABLE`, `NON_LETHAL_THROWABLE` | any | Grenades |
   | `HEAL` | any | Medical A, B or C, from the training list below |
   | `ROCKET_LAUNCHER` | `AMMUNITION`, or a disposable weapon | Launchers |
   | `RIFLE`, `PISTOL`, `MACHINE_GUN`, `SNIPER_RIFLE` | `AMMUNITION` | Ammunition |
   | `EXPLOSIVES` | any | Explosives |
   | `EQUIPMENT`, `RADIO_BACKPACK`, loose `WEAPON_ATTACHMENT` | any | Equipment |
   | other weapons, `HEADWEAR`, `TORSO`, `VEST_AND_WAIST`, `LEGS`, `FOOTWEAR`, `HANDWEAR`, `BACKPACK` | | not supplied |

   **Medical levels:** the game has no training level on items. Order:
   1. The item rules from step 1.
   2. Otherwise the game's own type (`SCR_EConsumableType`), so every faction's version is covered: `BANDAGE`, `TOURNIQUET`, `MORPHINE` are A; `SALINE`, `MED_KIT` are B. The ACE items, including epinephrine, are listed by prefab.
   3. Otherwise B if the catalog lists the item as `HEAL`, with one log line naming the prefab. Other consumables get a warning, because they are not always medical: ACE face paint is one, too.

   Decided by the unit:

   | Level | Items of this level | Crate contains |
   |---|---|---|
   | A, everyone | bandages, tourniquets, morphine, chest seal | A items |
   | B, medic | saline, medical kit, epinephrine, King LT, chest decompression kit (NCD), oxygen mask, ammonium carbonate, naloxone, metoprolol, phenylephrine | A and B items |
   | C, doctor | none at present | not offered until items are assigned |

   "Leave out" is available for single items but unused at present.

3. **Component check** for items missing from the catalogs: magazine, grenade, medical or explosive component. `SCR_GadgetComponent` (the game's component for flashlights, radios, GPS and similar) goes to Equipment, checked last because other items can be gadgets too. Weapon and clothing components mean not supplied. Magazines from a launcher go to Launchers. Detonators go to Explosives. Dog tags and other identity items are not supplied.
4. Anything still unknown that is not medical goes to Equipment, with one log line naming the prefab so it can be moved with an item rule.

Two cases need care:

- **Launcher magazines of mods** are recognised by the launcher that uses them. If their carrier is recorded before the launcher, they count as Ammunition at first and move to Launchers once the launcher is seen.
- **Contents of medical kits** are not counted. ACE kits come filled, so a supplied kit already brings them.

The ACE Medical mods on the TTT server are the main reason for steps 1 and 3: their items need checking one by one.

### 3. `TTT_RSP_ResupplyPointComponent`

- Settings: enabled, faction, allowed categories, cooldown, stock per category (not set: unlimited), multiplier, spawn offset, offer empty crates.
- Empty crates: `IsEmptyCrateOffered`, `CanRequestEmptyCrate` and `RequestEmptyCrate` work like their full counterparts, but skip the database and the stock. `SpawnCrate` with an empty list still removes what the box prefab brings along.
- Replicates enabled state, cooldown and remaining crates, so clients show the correct action text.
- Finds a free spot beside the object for the crate. If there is none, the player gets a message.

### 4. `TTT_RSP_RequestCrateAction` (eight instances of one `ScriptedUserAction`)

- Two attributes: the category, and the squad type (default "standard"). The action text uses its crate label, for example "Request crate: Class V – Grenades".
- A third attribute, **Empty**, makes the instance request an empty crate ("Request empty crate: Class V – Grenades"). The prefabs carry eight such instances next to the eight normal ones. They are shown only if the point offers empty crates.
- `CanBeShownScript`: the point is enabled and the category allowed. A medical crate is also hidden when the mission's database contains no items of that level itself, so C is hidden for now. The server replicates this, since the database exists only there.
- `CanBePerformedScript`: faction, cooldown and stock, each with a readable reason. No check of role or training.
- `CanBroadcastScript` returns false. `PerformAction` creates the crate only on the server.
- A hold time of about 5 s, set on the action.

### 5. Crates

- One base prefab plus eight variants with their own model or marking. The name shown in game is the crate label; the class number is also part of the marking on the crate.
- Needs storage, a storage manager, `RplComponent` and physics. Start from a vanilla crate that already has them.
- Filled on the server shortly after spawning, with `TrySpawnPrefabToStorage(prefab, count: n)`.
- Capacity is set well above a full squad load. Items that still do not fit go into a second crate of the same category; nothing is dropped silently.
- Backpack radios must arrive empty. If the prefab comes with contents, remove them after spawning.
- Optional cleanup: delete empty crates after some minutes.

**Carrying and dragging:** `TTT_RSP_CarriableCrateComponent` on the base crate extends `ACE_CarriableEntityComponent` of ACE Core Dev. ACE attaches the crate to the player, slows the player down, puts the weapon away and releases the crate on Ctrl+X, death or disconnect. ACE knows one attachment point and one set of movement limits, so the component switches them when it starts.

| Setting | Carry | Drag |
|---|---|---|
| Attachment point | **Attachment Point**, in front of the chest | **Drag Point**, on the ground 1 m ahead |
| Weight limit, 0 means none | **Max Carry Weight**, 40 kg | **Max Drag Weight**, 0 |
| Movement | Half speed, no jumping | Half speed, crouched and only backwards |

- `TTT_RSP_CarryCrateAction` has three instances on the base crate: carry, drag and put down. Only the server runs them. It checks weight, distance and state again.
- The server sends the weight to the clients every 2 s if it changed. A client does not know the contents of a crate nobody has opened, so its menu would offer crates that are too heavy.
- A crate cannot be moved until it is filled, because further crates of the same request appear around it.
- While it is moved, the crate has no collision and cannot be opened. Characters move on their own machine, so a solid crate would push them.
- When put down, the crate is set on the ground. If a wall is in between, it stays on the player's side.
- The game does not offer actions of entities attached to the player. `SCR_InteractionHandlerComponent` is modded to hand over the crate while the player looks at it. When looking elsewhere, doors and other objects work as usual.

### 6. Designating a point

**Workbench:** a ready-made `TTT_RSP_ResupplyPoint` prefab. For an existing object, add `TTT_RSP_ResupplyPointComponent` and the eight actions to it.

**Game Master:**
- The ready-made resupply point can be placed from the asset browser.
- Right-click on an object: "Make resupply point" / "Remove resupply point", based on `SCR_SelectedEntitiesContextAction`.
- Right-click on a resupply point with a limited category: "Restock resupply point" fills every limited category up to its set number.
- Faction, categories, empty crates and stock are edited in the object's properties, based on `SCR_BaseEditorAttribute`.

**Main technical limitation:** the published script API has calls to read an object's actions, but none to add one while the mission runs. So the right-click option cannot put the action on the object itself. It spawns a small invisible helper that carries the actions and follows the object. Milestone 0 tests this.

- The helper needs a collision box on the `Interaction` layer. The game's documentation says objects without a physical body cannot be interacted with.
- It follows the object instead of being its child. Otherwise a client that stops streaming the object would probably delete the helper too.
- It sits on the side of the object closest to the click, so it does not cover the object's other actions, such as vehicle doors.

## Later: weapons squad

Not part of the first version. A weapons squad (for example M240 instead of M249) gets its own ammunition crate:

- New squad type "weapons". **[HOOK]** The lobby or the group prefab marks which groups are weapons squads; unmarked groups are "standard".
- Its players count only towards their own average. M240 ammunition then stays out of the standard crate, and M249 ammunition out of the weapons crate unless that squad carries it.
- One more action and crate, for example "Class V – Ammunition (Weapons Squad)". It is shown only if the side has a weapons squad.
- Other categories can get their own weapons squad crate the same way if needed, such as Launchers. For categories without one, the weapons squad uses the standard crates. Any item only that squad carries is then missing from them, so check the log for such items.

## Build order

| # | Milestone | Done when |
|---|---|---|
| 0 | **Helper test.** Use the right-click option on a crate, a tent and a vehicle | The action is visible and usable on all three, on a dedicated server with a second client, and follows the moving vehicle |
| 1 | **Database and classifier** | The log lists the right items and counts for a US and a Soviet squad, and one squad with modded gear |
| 2 | **Crates** | A test call creates all eight crates with the right contents; nothing is missing |
| 3 | **Resupply point and actions, Workbench** | A player gets a crate on a dedicated server. Two players pressing at once get one crate, not two |
| 4 | **Game Master** | The GM can designate, change and remove a point during a mission |
| 5 | **Fit and finish** | Translations (EN/DE, including the crate labels), icons, messages, limits, ACE override list |

Milestones 1 to 3 are already playable without the Game Master part.

If milestone 0 fails, the fallback for the Game Master is the placeable resupply point set down next to the object.

## Test cases

- Late joiner, respawn, reconnect: counts do not increase.
- A logistics specialist alone in their own group requests Ammunition: the crate holds magazines for the rifle squads, not just the specialist's own.
- Two standard squads with different weapons: the crate contains magazines for both, in the proportions carried.
- Engineer with mines, charges and a detonator: all of them arrive in the Explosives crate.
- Radioman, and a player with flashlight and GPS in equipment slots: all of these arrive in the Equipment crate.
- No rifle, helmet, vest or uniform appears in any crate.
- Crate A holds bandages, tourniquets, morphine and chest seals. Crate B holds the same plus all B items anyone on the side spawned with. The C action is not shown.
- No medical item ends up in Equipment.
- A rifleman, a medic and a logistics specialist can each request every crate.
- Every item in the database log has exactly one category or is marked as left out. Only crate B combines two.
- A side with no launchers: the Launchers action explains that there is nothing to supply.
- Same weapon with two magazine types: both are supplied in the proportions carried.
- Object destroyed or deleted: the helper goes too.
- Many crates requested in a row: check server performance.
- A crate is carried and dragged, then put down by menu, Ctrl+X, death, disconnect and deletion. It ends up in the same place for all players, and the player can carry again.
- A crate over 40 kg can be dragged but not carried, also for a client who never opened it.
- A player joins while a crate is being carried: they see it in the carrier's hands.

## Still to verify

- Milestone 0, above.
- Game Master: whether the overridden configs add to the game's entries, also together with ACE. Published mods do it the same way.
- How vanilla and ACE catalogs label magazines, rockets, medical items, explosives and detonators. The table in part 2 is derived from the enum names.
- Whether `GetItems()` returns items in equipment slots. If not, read them through `SCR_GadgetManagerComponent`.
- ACE items: the source lists them as `HEAL` with their own consumable types, and each has a built-in rule. Confirm in the database log.
- Carrying with real players: position of the crate in the hands, slopes, stairs and interiors, disconnecting while carrying, and two players taking the same crate at the same moment.
- ACE Core Dev together with the stable ACE Core. Both contain the same classes, so a server should load only one of them.
- Every **[HOOK]**, against the prefab system and lobby.
