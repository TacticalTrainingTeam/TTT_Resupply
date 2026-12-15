[ComponentEditorProps(category: "TTT/Resupply", description: "Records what players carry at mission start. Place on the game mode.")]
class TTT_RSP_SupplyDatabaseComponentClass : SCR_BaseGameModeComponentClass
{
}

//! Records the carried supplies of every player once and works out what an average squad needs.
//! The counts exist on the server only. Clients just know which categories each faction has.
//! See part 1 of docs/RESUPPLY_PLAN.md
class TTT_RSP_SupplyDatabaseComponent : SCR_BaseGameModeComponent
{
	static const string SQUAD_TYPE_STANDARD = "standard";

	[Attribute("8", desc: "Players in one squad. Crates hold supplies for this many players.", params: "1 inf", category: "TTT Resupply")]
	protected int m_iSquadSize;

	[Attribute("1", desc: "Multiplies the contents of every crate.", params: "0.1 inf", category: "TTT Resupply")]
	protected float m_fMultiplier;

	[Attribute("1000", desc: "Delay in ms between spawn and scan, so the inventory is complete.", params: "0 inf", category: "TTT Resupply")]
	protected int m_iScanDelay;

	[Attribute(desc: "Fixed category for single items. Overrides the automatic sorting.", category: "TTT Resupply")]
	protected ref array<ref TTT_RSP_ItemRule> m_aItemRules;

	[Attribute(desc: "Crate prefab per category.", category: "TTT Resupply")]
	protected ref array<ref TTT_RSP_CrateEntry> m_aCrates;

	[Attribute("", uiwidget: UIWidgets.ResourcePickerThumbnail, desc: "Crate for categories without their own prefab.", params: "et", category: "TTT Resupply")]
	protected ResourceName m_sDefaultCrate;

	//! "faction|squad type|category" -> prefab -> total count
	protected ref map<string, ref map<ResourceName, int>> m_mSupplies = new map<string, ref map<ResourceName, int>>();
	//! "faction|squad type" -> scanned players
	protected ref map<string, int> m_mPlayerCounts = new map<string, int>();
	protected ref set<int> m_aScannedPlayers = new set<int>();
	protected ref array<typename> m_aLauncherWells = {};
	protected ref TTT_RSP_ItemClassifier m_Classifier;

	//! Category masks for clients: "faction|squad type=mask;faction|squad type=mask"
	[RplProp()]
	protected string m_sAvailable;

	//------------------------------------------------------------------------------------------------
	static TTT_RSP_SupplyDatabaseComponent GetInstance()
	{
		BaseGameMode gameMode = GetGame().GetGameMode();
		if (!gameMode)
			return null;

		return TTT_RSP_SupplyDatabaseComponent.Cast(gameMode.FindComponent(TTT_RSP_SupplyDatabaseComponent));
	}

	//------------------------------------------------------------------------------------------------
	override void OnPlayerSpawnFinalize_S(SCR_SpawnRequestComponent requestComponent, SCR_SpawnHandlerComponent handlerComponent, SCR_SpawnData data, IEntity entity)
	{
		super.OnPlayerSpawnFinalize_S(requestComponent, handlerComponent, data, entity);

		// A Game Master taking over an AI is not a player joining a squad
		if (!requestComponent || SCR_PossessSpawnData.Cast(data))
			return;

		RegisterPlayer(requestComponent.GetPlayerId());
	}

	//------------------------------------------------------------------------------------------------
	//! Scans a player after the configured delay. Server only. Safe to call repeatedly, each player counts once.
	//! Custom lobbies that do not use the standard spawn system call this after the player has their gear.
	void RegisterPlayer(int playerId, string squadType = SQUAD_TYPE_STANDARD)
	{
		if (!Replication.IsServer() || playerId <= 0 || m_aScannedPlayers.Contains(playerId))
			return;

		GetGame().GetCallqueue().CallLater(ScanPlayer, m_iScanDelay, false, playerId, squadType);
	}

	//------------------------------------------------------------------------------------------------
	protected void ScanPlayer(int playerId, string squadType)
	{
		if (m_aScannedPlayers.Contains(playerId))
			return;

		ChimeraCharacter character = ChimeraCharacter.Cast(GetGame().GetPlayerManager().GetPlayerControlledEntity(playerId));
		if (!character)
			return;

		Faction faction = SCR_FactionManager.SGetFaction(character);
		if (!faction)
		{
			Print(string.Format("[TTT Resupply] Player %1 has no faction and was not recorded", playerId), LogLevel.WARNING);
			return;
		}

		if (!m_Classifier)
			m_Classifier = new TTT_RSP_ItemClassifier(m_aItemRules);

		m_aScannedPlayers.Insert(playerId);

		string sideKey = GetSideKey(faction.GetFactionKey(), squadType);
		int players;
		m_mPlayerCounts.Find(sideKey, players);
		m_mPlayerCounts.Set(sideKey, players + 1);

		set<IEntity> items = new set<IEntity>();
		CollectItems(character, items);

		foreach (IEntity item : items)
		{
			AddItem(sideKey, item);
		}

		UpdateAvailable();
		PrintDatabase(sideKey);
	}

	//------------------------------------------------------------------------------------------------
	//! Collects every item once, even if several storages report it
	protected void CollectItems(notnull IEntity character, notnull set<IEntity> items)
	{
		InventoryStorageManagerComponent inventory = InventoryStorageManagerComponent.Cast(character.FindComponent(InventoryStorageManagerComponent));
		if (inventory)
		{
			array<IEntity> found = {};
			inventory.GetItems(found, EStoragePurpose.PURPOSE_ANY);
			foreach (IEntity item : found)
			{
				if (item)
					items.Insert(item);
			}
		}

		BaseWeaponManagerComponent weaponManager = BaseWeaponManagerComponent.Cast(character.FindComponent(BaseWeaponManagerComponent));
		if (!weaponManager)
			return;

		array<IEntity> weapons = {};
		weaponManager.GetWeaponsList(weapons);
		foreach (IEntity weaponEntity : weapons)
		{
			if (!weaponEntity)
				continue;

			items.Insert(weaponEntity);

			BaseWeaponComponent weapon = BaseWeaponComponent.Cast(weaponEntity.FindComponent(BaseWeaponComponent));
			if (weapon)
				CollectLoadedMagazines(weapon, items);
		}
	}

	//------------------------------------------------------------------------------------------------
	protected void CollectLoadedMagazines(notnull BaseWeaponComponent weapon, notnull set<IEntity> items)
	{
		// The round inside a disposable launcher comes with the launcher
		if (TTT_RSP_ItemClassifier.IsDisposable(weapon))
			return;

		bool isLauncher = weapon.GetWeaponType() == EWeaponType.WT_ROCKETLAUNCHER;

		array<BaseMuzzleComponent> muzzles = {};
		weapon.GetMuzzlesList(muzzles);
		foreach (BaseMuzzleComponent muzzle : muzzles)
		{
			BaseMagazineWell well = muzzle.GetMagazineWell();
			if (isLauncher && well && !m_aLauncherWells.Contains(well.Type()))
				m_aLauncherWells.Insert(well.Type());

			BaseMagazineComponent magazine = muzzle.GetMagazine();
			if (magazine && magazine.GetOwner())
				items.Insert(magazine.GetOwner());
		}
	}

	//------------------------------------------------------------------------------------------------
	protected void AddItem(string sideKey, notnull IEntity item)
	{
		// Sights, suppressors and the like on a weapon are part of it. Only its magazines count.
		IEntity parent = item.GetParent();
		if (parent && parent.FindComponent(BaseWeaponComponent) && !item.FindComponent(MagazineComponent))
			return;

		ResourceName prefab = SCR_ResourceNameUtils.GetPrefabName(item);
		if (prefab.IsEmpty())
			return;

		TTT_RSP_ECategory category = m_Classifier.Classify(item, prefab, m_aLauncherWells);
		if (category == TTT_RSP_ECategory.NONE)
			return;

		string key = GetSupplyKey(sideKey, category);
		map<ResourceName, int> supplies = m_mSupplies.Get(key);
		if (!supplies)
		{
			supplies = new map<ResourceName, int>();
			m_mSupplies.Set(key, supplies);
		}

		int count;
		supplies.Find(prefab, count);
		supplies.Set(prefab, count + 1);
	}

	//------------------------------------------------------------------------------------------------
	//! Supplies for one average squad. Server only.
	//! \param[out] supply Prefab and count, has to exist already
	//! \return True if there is anything to supply
	bool GetSquadSupply(FactionKey factionKey, TTT_RSP_ECategory category, notnull map<ResourceName, int> supply, string squadType = SQUAD_TYPE_STANDARD)
	{
		supply.Clear();

		string sideKey = GetSideKey(factionKey, squadType);
		AddAverage(sideKey, category, supply);

		// The B crate also holds everything from A
		if (category == TTT_RSP_ECategory.MEDICAL_B)
			AddAverage(sideKey, TTT_RSP_ECategory.MEDICAL_A, supply);

		return !supply.IsEmpty();
	}

	//------------------------------------------------------------------------------------------------
	protected void AddAverage(string sideKey, TTT_RSP_ECategory category, notnull map<ResourceName, int> supply)
	{
		int players;
		if (!m_mPlayerCounts.Find(sideKey, players) || players <= 0)
			return;

		map<ResourceName, int> totals = m_mSupplies.Get(GetSupplyKey(sideKey, category));
		if (!totals)
			return;

		foreach (ResourceName prefab, int total : totals)
		{
			// The small offset keeps float noise from rounding a whole number up
			float needed = total * m_iSquadSize * m_fMultiplier / players;
			int count = Math.Ceil(needed - 0.001);
			supply.Set(prefab, Math.MaxInt(count, 1));
		}
	}

	//------------------------------------------------------------------------------------------------
	//! Works on clients, too. A category needs items of its own: B is not offered for A items alone.
	bool HasSupply(FactionKey factionKey, TTT_RSP_ECategory category, string squadType = SQUAD_TYPE_STANDARD)
	{
		string sideKey = GetSideKey(factionKey, squadType);

		array<string> sides = {};
		m_sAvailable.Split(";", sides, true);
		foreach (string side : sides)
		{
			array<string> parts = {};
			side.Split("=", parts, true);
			if (parts.Count() == 2 && parts[0] == sideKey)
				return (parts[1].ToInt() & TTT_RSP_CategoryHelper.GetBit(category)) != 0;
		}

		return false;
	}

	//------------------------------------------------------------------------------------------------
	ResourceName GetCratePrefab(TTT_RSP_ECategory category)
	{
		if (m_aCrates)
		{
			foreach (TTT_RSP_CrateEntry entry : m_aCrates)
			{
				if (entry && entry.m_eCategory == category && !entry.m_sPrefab.IsEmpty())
					return entry.m_sPrefab;
			}
		}

		return m_sDefaultCrate;
	}

	//------------------------------------------------------------------------------------------------
	protected void UpdateAvailable()
	{
		string available;
		foreach (string sideKey, int players : m_mPlayerCounts)
		{
			int mask = 0;
			for (int category = TTT_RSP_ECategory.AMMUNITION; category <= TTT_RSP_ECategory.EQUIPMENT; category++)
			{
				if (m_mSupplies.Contains(GetSupplyKey(sideKey, category)))
					mask |= TTT_RSP_CategoryHelper.GetBit(category);
			}

			if (!available.IsEmpty())
				available += ";";

			available += string.Format("%1=%2", sideKey, mask);
		}

		if (available == m_sAvailable)
			return;

		m_sAvailable = available;
		Replication.BumpMe();
	}

	//------------------------------------------------------------------------------------------------
	protected void PrintDatabase(string sideKey)
	{
		Print(string.Format("[TTT Resupply] Recorded supplies of %1, players: %2", sideKey, m_mPlayerCounts.Get(sideKey)));
		for (int category = TTT_RSP_ECategory.AMMUNITION; category <= TTT_RSP_ECategory.EQUIPMENT; category++)
		{
			map<ResourceName, int> supplies = m_mSupplies.Get(GetSupplyKey(sideKey, category));
			if (!supplies)
				continue;

			foreach (ResourceName prefab, int count : supplies)
			{
				Print(string.Format("[TTT Resupply]   %1: %2 x %3", TTT_RSP_CategoryHelper.GetLabel(category), count, prefab));
			}
		}
	}

	//------------------------------------------------------------------------------------------------
	protected static string GetSideKey(FactionKey factionKey, string squadType)
	{
		return string.Format("%1|%2", factionKey, squadType);
	}

	//------------------------------------------------------------------------------------------------
	protected static string GetSupplyKey(string sideKey, int category)
	{
		return string.Format("%1|%2", sideKey, category);
	}
}
