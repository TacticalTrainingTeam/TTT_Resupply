[ComponentEditorProps(category: "TTT/Resupply", description: "Makes this entity a resupply point. Needs a RplComponent and one TTT_RSP_RequestCrateAction per category.")]
class TTT_RSP_ResupplyPointComponentClass : ScriptComponentClass
{
}

//! Creates crates on request. See part 3 of docs/RESUPPLY_PLAN.md
class TTT_RSP_ResupplyPointComponent : ScriptComponent
{
	[Attribute("1", desc: "Players can request crates here.", category: "TTT Resupply"), RplProp()]
	protected bool m_bEnabled;

	[Attribute("", desc: "Only this faction can use the point. Empty: everyone.", category: "TTT Resupply"), RplProp()]
	protected FactionKey m_sFactionKey;

	[Attribute(uiwidget: UIWidgets.ComboBox, desc: "Categories that are not offered here.", enums: ParamEnumArray.FromEnum(TTT_RSP_ECategory), category: "TTT Resupply")]
	protected ref array<TTT_RSP_ECategory> m_aBlockedCategories;

	[Attribute("30", desc: "Seconds until the next crate can be requested.", params: "0 inf", category: "TTT Resupply")]
	protected float m_fCooldown;

	[Attribute("0", desc: "Crates available per category. 0: unlimited.", params: "0 inf", category: "TTT Resupply")]
	protected int m_iCrateLimit;

	[Attribute("10", desc: "Crates appear within this distance in meters.", params: "2 50", category: "TTT Resupply")]
	protected float m_fSpawnRadius;

	//! Categories that are not offered. Starts with m_aBlockedCategories, the Game Master can change it.
	[RplProp()]
	protected int m_iBlockedMask;

	[RplProp()]
	protected bool m_bCoolingDown;

	//! Categories that have reached the crate limit
	[RplProp()]
	protected int m_iExhaustedMask;

	protected ref map<TTT_RSP_ECategory, int> m_mIssued = new map<TTT_RSP_ECategory, int>();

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
	int GetCrateLimit()
	{
		return m_iCrateLimit;
	}

	//------------------------------------------------------------------------------------------------
	//! Server only. Crates issued before count towards the new limit.
	void SetCrateLimit(int limit)
	{
		if (!Replication.IsServer() || m_iCrateLimit == limit)
			return;

		m_iCrateLimit = limit;
		UpdateExhausted();
	}

	//------------------------------------------------------------------------------------------------
	//! Is the category offered to this user at all?
	bool IsOffered(TTT_RSP_ECategory category, IEntity user)
	{
		if (!m_bEnabled || category == TTT_RSP_ECategory.NONE)
			return false;

		if (IsBlocked(category))
			return false;

		Faction faction = SCR_FactionManager.SGetFaction(user);
		if (!faction)
			return false;

		if (!m_sFactionKey.IsEmpty() && faction.GetFactionKey() != m_sFactionKey)
			return false;

		TTT_RSP_SupplyDatabaseComponent database = TTT_RSP_SupplyDatabaseComponent.GetInstance();
		return database && database.HasSupply(faction.GetFactionKey(), category);
	}

	//------------------------------------------------------------------------------------------------
	//! \param[out] reason Shown to the player if the request is not possible right now
	bool CanRequest(TTT_RSP_ECategory category, IEntity user, out string reason)
	{
		if (!IsOffered(category, user))
		{
			reason = "Not available";
			return false;
		}

		if ((m_iExhaustedMask & TTT_RSP_CategoryHelper.GetBit(category)) != 0)
		{
			reason = "No crates left";
			return false;
		}

		if (m_bCoolingDown)
		{
			reason = "Preparing next crate";
			return false;
		}

		return true;
	}

	//------------------------------------------------------------------------------------------------
	//! Creates the crate. Server only. Checks everything again, because clients may be out of date.
	void RequestCrate(TTT_RSP_ECategory category, IEntity user)
	{
		if (!Replication.IsServer())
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

		CountIssued(category);
		StartCooldown();
	}

	//------------------------------------------------------------------------------------------------
	protected void CountIssued(TTT_RSP_ECategory category)
	{
		int issued;
		m_mIssued.Find(category, issued);
		issued++;
		m_mIssued.Set(category, issued);
		UpdateExhausted();
	}

	//------------------------------------------------------------------------------------------------
	protected void UpdateExhausted()
	{
		int mask;
		if (m_iCrateLimit > 0)
		{
			foreach (TTT_RSP_ECategory category, int issued : m_mIssued)
			{
				if (issued >= m_iCrateLimit)
					mask |= TTT_RSP_CategoryHelper.GetBit(category);
			}
		}

		if (mask == m_iExhaustedMask)
			return;

		m_iExhaustedMask = mask;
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

		SCR_HintManagerComponent.ShowCustomHint("The crate could not be placed. Make sure there is free space around the resupply point.", "Resupply", 8);
	}

	//------------------------------------------------------------------------------------------------
	override void OnPostInit(IEntity owner)
	{
		super.OnPostInit(owner);

		if (!m_aBlockedCategories)
			return;

		// Clients receive later changes after this
		foreach (TTT_RSP_ECategory category : m_aBlockedCategories)
		{
			m_iBlockedMask |= TTT_RSP_CategoryHelper.GetBit(category);
		}
	}

	//------------------------------------------------------------------------------------------------
	override void OnDelete(IEntity owner)
	{
		if (GetGame() && GetGame().GetCallqueue())
			GetGame().GetCallqueue().Remove(EndCooldown);

		super.OnDelete(owner);
	}
}
