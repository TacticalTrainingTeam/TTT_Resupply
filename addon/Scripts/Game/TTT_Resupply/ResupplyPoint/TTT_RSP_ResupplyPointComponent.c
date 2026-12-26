[ComponentEditorProps(category: "TTT/Resupply", description: "Makes this entity a resupply point. Needs a RplComponent and one TTT_RSP_RequestCrateAction per category.")]
class TTT_RSP_ResupplyPointComponentClass : ScriptComponentClass
{
}

//! Creates crates on request. See part 3 of docs/RESUPPLY_PLAN.md
class TTT_RSP_ResupplyPointComponent : ScriptComponent
{
	protected static const int UNLIMITED = -1;
	protected static const float MAX_USER_DISTANCE = 25;		//!< Meters. Generous, because the point can be a large object.
	protected static const int FACTION_CHECK_DELAY = 5000;	//!< ms, so the mission's factions are loaded

	[Attribute("1", desc: "Players can request crates here.", category: "TTT Resupply"), RplProp()]
	protected bool m_bEnabled;

	[Attribute("", desc: "Only this faction can use the point. Empty: everyone.", category: "TTT Resupply"), RplProp()]
	protected FactionKey m_sFactionKey;

	[Attribute(uiwidget: UIWidgets.ComboBox, desc: "Categories that are not offered here.", enums: ParamEnumArray.FromEnum(TTT_RSP_ECategory), category: "TTT Resupply")]
	protected ref array<TTT_RSP_ECategory> m_aBlockedCategories;

	[Attribute("1", desc: "Seconds until the next crate can be requested.", params: "0 inf", category: "TTT Resupply")]
	protected float m_fCooldown;

	[Attribute(desc: "Limited categories. Categories that are not listed are unlimited.", category: "TTT Resupply")]
	protected ref array<ref TTT_RSP_StockEntry> m_aStock;

	[Attribute("10", desc: "Crates appear within this distance in meters.", params: "2 50", category: "TTT Resupply")]
	protected float m_fSpawnRadius;

	[Attribute("0", desc: "Players can also request empty crates, of every category that is not blocked, whatever the loadouts contain. They use the cooldown, but not the stock.", category: "TTT Resupply"), RplProp()]
	protected bool m_bOfferEmptyCrates;

	//! Categories that are not offered. Starts with m_aBlockedCategories, the Game Master can change it.
	[RplProp()]
	protected int m_iBlockedMask;

	[RplProp()]
	protected bool m_bCoolingDown;

	//! Crates left, by category. UNLIMITED if the category has no limit.
	[RplProp()]
	protected ref array<int> m_aRemaining = {};

	//! Crates after a restock, by category. 0: unlimited. Server only.
	protected ref array<int> m_aFullStock = {};

	//------------------------------------------------------------------------------------------------
	//! Finds the point on the entity itself or on a parent, so a helper entity can carry the actions
	static TTT_RSP_ResupplyPointComponent FindInParents(IEntity entity)
	{
		while (entity)
		{
			TTT_RSP_ResupplyPointComponent point = TTT_RSP_ResupplyPointComponent.Cast(entity.FindComponent(TTT_RSP_ResupplyPointComponent));
			if (point)
				return point;

			entity = entity.GetParent();
		}

		return null;
	}

	//------------------------------------------------------------------------------------------------
	bool IsEnabled()
	{
		return m_bEnabled;
	}

	//------------------------------------------------------------------------------------------------
	//! Server only
	void SetEnabled(bool enabled)
	{
		if (!Replication.IsServer() || m_bEnabled == enabled)
			return;

		m_bEnabled = enabled;
		Replication.BumpMe();
	}

	//------------------------------------------------------------------------------------------------
	FactionKey GetFactionKey()
	{
		return m_sFactionKey;
	}

	//------------------------------------------------------------------------------------------------
	//! Server only
	//! \param[in] factionKey Empty: everyone
	void SetFactionKey(FactionKey factionKey)
	{
		if (!Replication.IsServer() || m_sFactionKey == factionKey)
			return;

		m_sFactionKey = factionKey;
		Replication.BumpMe();
	}

	//------------------------------------------------------------------------------------------------
	bool IsBlocked(TTT_RSP_ECategory category)
	{
		return (m_iBlockedMask & TTT_RSP_CategoryHelper.GetBit(category)) != 0;
	}

	//------------------------------------------------------------------------------------------------
	//! Server only
	void SetBlocked(TTT_RSP_ECategory category, bool blocked)
	{
		if (!Replication.IsServer() || IsBlocked(category) == blocked)
			return;

		if (blocked)
			m_iBlockedMask |= TTT_RSP_CategoryHelper.GetBit(category);
		else
			m_iBlockedMask &= ~TTT_RSP_CategoryHelper.GetBit(category);

		Replication.BumpMe();
	}

	//------------------------------------------------------------------------------------------------
	//! Only up to date on the server
	float GetCooldown()
	{
		return m_fCooldown;
	}

	//------------------------------------------------------------------------------------------------
	//! Server only. A cooldown that is already running keeps its length.
	void SetCooldown(float cooldown)
	{
		if (Replication.IsServer())
			m_fCooldown = Math.Max(cooldown, 0);
	}

	//------------------------------------------------------------------------------------------------
	//! Only up to date on the server
	//! \return Crates after a restock, 0 if unlimited
	int GetFullStock(TTT_RSP_ECategory category)
	{
		if (!m_aFullStock.IsIndexValid(category))
			return 0;

		return m_aFullStock[category];
	}

	//------------------------------------------------------------------------------------------------
	//! Sets the stock of a category and fills it up. Server only.
	//! \param[in] crates 0: unlimited
	void SetFullStock(TTT_RSP_ECategory category, int crates)
	{
		if (!Replication.IsServer() || !m_aFullStock.IsIndexValid(category))
			return;

		m_aFullStock[category] = Math.MaxInt(crates, 0);
		FillUp(category);
		Replication.BumpMe();
	}

	//------------------------------------------------------------------------------------------------
	//! Fills up all limited categories. Server only.
	void Restock()
	{
		if (!Replication.IsServer())
			return;

		for (int category = 0, count = m_aFullStock.Count(); category < count; category++)
		{
			FillUp(category);
		}

		Replication.BumpMe();
	}

	//------------------------------------------------------------------------------------------------
	protected void FillUp(int category)
	{
		if (m_aFullStock[category] > 0)
			m_aRemaining[category] = m_aFullStock[category];
		else
			m_aRemaining[category] = UNLIMITED;
	}

	//------------------------------------------------------------------------------------------------
	//! Works on clients, too
	//! \param[out] remaining Crates left
	//! \return False if the category is unlimited
	bool GetRemaining(TTT_RSP_ECategory category, out int remaining)
	{
		if (!m_aRemaining.IsIndexValid(category) || m_aRemaining[category] == UNLIMITED)
			return false;

		remaining = m_aRemaining[category];
		return true;
	}

	//------------------------------------------------------------------------------------------------
	//! Works on clients, too
	bool HasLimitedStock()
	{
		foreach (int remaining : m_aRemaining)
		{
			if (remaining != UNLIMITED)
				return true;
		}

		return false;
	}

	//------------------------------------------------------------------------------------------------
	bool IsOfferingEmptyCrates()
	{
		return m_bOfferEmptyCrates;
	}

	//------------------------------------------------------------------------------------------------
	//! Server only
	void SetOfferingEmptyCrates(bool offer)
	{
		if (!Replication.IsServer() || m_bOfferEmptyCrates == offer)
			return;

		m_bOfferEmptyCrates = offer;
		Replication.BumpMe();
	}

	//------------------------------------------------------------------------------------------------
	//! Is the category offered to this user at all?
	bool IsOffered(TTT_RSP_ECategory category, IEntity user)
	{
		if (!IsOpenTo(category, user))
			return false;

		Faction faction = SCR_FactionManager.SGetFaction(user);
		TTT_RSP_SupplyDatabaseComponent database = TTT_RSP_SupplyDatabaseComponent.GetInstance();
		return database && database.HasSupply(faction.GetFactionKey(), category);
	}

	//------------------------------------------------------------------------------------------------
	//! Is an empty crate of the category offered to this user? Does not depend on the recorded loadouts.
	bool IsEmptyCrateOffered(TTT_RSP_ECategory category, IEntity user)
	{
		return m_bOfferEmptyCrates && IsOpenTo(category, user);
	}

	//------------------------------------------------------------------------------------------------
	//! Enabled, category not blocked, and the user's faction may use the point
	protected bool IsOpenTo(TTT_RSP_ECategory category, IEntity user)
	{
		if (!m_bEnabled || category == TTT_RSP_ECategory.NONE)
			return false;

		if (IsBlocked(category))
			return false;

		Faction faction = SCR_FactionManager.SGetFaction(user);
		if (!faction)
			return false;

		return m_sFactionKey.IsEmpty() || faction.GetFactionKey() == m_sFactionKey;
	}

	//------------------------------------------------------------------------------------------------
	//! \param[out] reason Shown to the player if the request is not possible right now
	bool CanRequest(TTT_RSP_ECategory category, IEntity user, out string reason)
	{
		if (!IsOffered(category, user))
		{
			reason = "#TTT_RSP-CannotPerform_NotAvailable";
			return false;
		}

		int remaining;
		if (GetRemaining(category, remaining) && remaining <= 0)
		{
			reason = "#TTT_RSP-CannotPerform_NoCratesLeft";
			return false;
		}

		if (m_bCoolingDown)
		{
			reason = "#TTT_RSP-CannotPerform_Preparing";
			return false;
		}

		return true;
	}

	//------------------------------------------------------------------------------------------------
	//! Like CanRequest, for an empty crate. The stock is not checked, because an empty crate does not use it.
	//! \param[out] reason Shown to the player if the request is not possible right now
	bool CanRequestEmptyCrate(TTT_RSP_ECategory category, IEntity user, out string reason)
	{
		if (!IsEmptyCrateOffered(category, user))
		{
			reason = "#TTT_RSP-CannotPerform_NotAvailable";
			return false;
		}

		if (m_bCoolingDown)
		{
			reason = "#TTT_RSP-CannotPerform_Preparing";
			return false;
		}

		return true;
	}

	//------------------------------------------------------------------------------------------------
	//! The client may still show the point at a place it has left
	protected bool IsNear(notnull IEntity user)
	{
		return vector.Distance(user.GetOrigin(), GetOwner().GetOrigin()) <= MAX_USER_DISTANCE;
	}

	//------------------------------------------------------------------------------------------------
	//! Creates the crate. Server only. Checks everything again, because clients may be out of date.
	void RequestCrate(TTT_RSP_ECategory category, IEntity user)
	{
		if (!Replication.IsServer() || !user || !IsNear(user))
			return;

		string reason;
		if (!CanRequest(category, user, reason))
			return;

		TTT_RSP_SupplyDatabaseComponent database = TTT_RSP_SupplyDatabaseComponent.GetInstance();
		Faction faction = SCR_FactionManager.SGetFaction(user);

		map<ResourceName, int> supply = new map<ResourceName, int>();
		if (!database.GetSquadSupply(faction.GetFactionKey(), category, supply))
			return;

		array<ResourceName> items = {};
		foreach (ResourceName prefab, int count : supply)
		{
			for (int i = 0; i < count; i++)
			{
				items.Insert(prefab);
			}
		}

		if (!TTT_RSP_CrateComponent.SpawnCrate(database.GetCratePrefab(category), GetOwner().GetOrigin(), m_fSpawnRadius, items))
		{
			Print(string.Format("[TTT Resupply] No crate created at %1", GetOwner().GetOrigin()), LogLevel.WARNING);
			NotifyFailed(user);
			return;
		}

		TakeFromStock(category);
		StartCooldown();
	}

	//------------------------------------------------------------------------------------------------
	//! Creates an empty crate of the category. Server only. Checks everything again, because clients may be out of date.
	void RequestEmptyCrate(TTT_RSP_ECategory category, IEntity user)
	{
		if (!Replication.IsServer() || !user || !IsNear(user))
			return;

		string reason;
		if (!CanRequestEmptyCrate(category, user, reason))
			return;

		TTT_RSP_SupplyDatabaseComponent database = TTT_RSP_SupplyDatabaseComponent.GetInstance();
		if (!database)
		{
			Print("[TTT Resupply] No TTT_RSP_SupplyDatabaseComponent on the game mode, so no crate prefab is known", LogLevel.ERROR);
			return;
		}

		// SpawnCrate only removes what the box prefab brings along when the list is empty
		array<ResourceName> items = {};
		if (!TTT_RSP_CrateComponent.SpawnCrate(database.GetCratePrefab(category), GetOwner().GetOrigin(), m_fSpawnRadius, items))
		{
			Print(string.Format("[TTT Resupply] No crate created at %1", GetOwner().GetOrigin()), LogLevel.WARNING);
			NotifyFailed(user);
			return;
		}

		StartCooldown();
	}

	//------------------------------------------------------------------------------------------------
	protected void TakeFromStock(TTT_RSP_ECategory category)
	{
		int remaining;
		if (!GetRemaining(category, remaining))
			return;

		m_aRemaining[category] = Math.MaxInt(remaining - 1, 0);
		Replication.BumpMe();
	}

	//------------------------------------------------------------------------------------------------
	protected void StartCooldown()
	{
		if (m_fCooldown <= 0)
			return;

		m_bCoolingDown = true;
		Replication.BumpMe();

		int delay = m_fCooldown * 1000;
		GetGame().GetCallqueue().CallLater(EndCooldown, delay, false);
	}

	//------------------------------------------------------------------------------------------------
	protected void EndCooldown()
	{
		m_bCoolingDown = false;
		Replication.BumpMe();
	}

	//------------------------------------------------------------------------------------------------
	protected void NotifyFailed(IEntity user)
	{
		int playerId = GetGame().GetPlayerManager().GetPlayerIdFromControlledEntity(user);
		if (playerId <= 0)
			return;

		RpcDo_NotifyFailed(playerId);
		Rpc(RpcDo_NotifyFailed, playerId);
	}

	//------------------------------------------------------------------------------------------------
	[RplRpc(RplChannel.Reliable, RplRcver.Broadcast)]
	protected void RpcDo_NotifyFailed(int playerId)
	{
		if (SCR_PlayerController.GetLocalPlayerId() != playerId)
			return;

		SCR_HintManagerComponent.ShowCustomHint("#TTT_RSP-Hint_NoSpace", "#TTT_RSP-Hint_Title", 8);
	}

	//------------------------------------------------------------------------------------------------
	override void OnPostInit(IEntity owner)
	{
		super.OnPostInit(owner);

		// Clients receive later changes after this
		InitStock();

		if (!SCR_Global.IsEditMode(owner) && !m_sFactionKey.IsEmpty())
			GetGame().GetCallqueue().CallLater(CheckFactionKey, FACTION_CHECK_DELAY, false);

		if (!m_aBlockedCategories)
			return;

		foreach (TTT_RSP_ECategory category : m_aBlockedCategories)
		{
			m_iBlockedMask |= TTT_RSP_CategoryHelper.GetBit(category);
		}
	}

	//------------------------------------------------------------------------------------------------
	protected void CheckFactionKey()
	{
		FactionManager factionManager = GetGame().GetFactionManager();
		if (!Replication.IsServer() || !factionManager || m_sFactionKey.IsEmpty() || factionManager.GetFactionByKey(m_sFactionKey))
			return;

		Print(string.Format("[TTT Resupply] The resupply point at %1 is for the unknown faction %2, so nobody can use it", GetOwner().GetOrigin(), m_sFactionKey), LogLevel.WARNING);
	}

	//------------------------------------------------------------------------------------------------
	protected void InitStock()
	{
		m_aFullStock.Clear();
		m_aRemaining.Clear();
		for (int i = 0; i <= TTT_RSP_ECategory.EQUIPMENT; i++)
		{
			m_aFullStock.Insert(0);
			m_aRemaining.Insert(UNLIMITED);
		}

		if (!m_aStock)
			return;

		foreach (TTT_RSP_StockEntry entry : m_aStock)
		{
			if (!entry)
				continue;

			if (entry.m_eCategory == TTT_RSP_ECategory.NONE)
			{
				Print(string.Format("[TTT Resupply] The resupply point at %1 has a stock entry without a category, which is ignored", GetOwner().GetOrigin()), LogLevel.WARNING);
				continue;
			}

			m_aFullStock[entry.m_eCategory] = Math.MaxInt(entry.m_iCrates, 0);
			FillUp(entry.m_eCategory);
		}
	}

	//------------------------------------------------------------------------------------------------
	override void OnDelete(IEntity owner)
	{
		if (GetGame() && GetGame().GetCallqueue())
		{
			GetGame().GetCallqueue().Remove(EndCooldown);
			GetGame().GetCallqueue().Remove(CheckFactionKey);
		}

		super.OnDelete(owner);
	}
}
