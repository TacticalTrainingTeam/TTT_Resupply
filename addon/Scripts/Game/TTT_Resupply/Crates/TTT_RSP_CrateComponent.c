//! Reports an item that the inventory accepted but could not create
class TTT_RSP_CrateItemCallback : ScriptedInventoryOperationCallback
{
	protected TTT_RSP_CrateComponent m_Crate;
	protected ResourceName m_sItem;
	protected bool m_bAccepted;
	protected bool m_bFailed;

	//------------------------------------------------------------------------------------------------
	void TTT_RSP_CrateItemCallback(TTT_RSP_CrateComponent crate, ResourceName item)
	{
		m_Crate = crate;
		m_sItem = item;
	}

	//------------------------------------------------------------------------------------------------
	//! Call after the inventory accepted the item. Failures are only reported to the crate from then on.
	//! \return False if it has failed already
	bool Accept()
	{
		m_bAccepted = true;
		return !m_bFailed;
	}

	//------------------------------------------------------------------------------------------------
	override protected void OnFailed()
	{
		if (m_bFailed)
			return;

		m_bFailed = true;
		if (m_bAccepted && m_Crate)
			m_Crate.OnItemFailed(m_sItem);
	}
}

[ComponentEditorProps(category: "TTT/Resupply", description: "Fills this crate with supplies. Needed on every resupply crate prefab.")]
class TTT_RSP_CrateComponentClass : ScriptComponentClass
{
}

//! Fills the crate in small steps, so a big order does not stall the server.
//! What does not fit goes into another crate of the same kind. Server only.
class TTT_RSP_CrateComponent : ScriptComponent
{
	protected static const int START_DELAY = 500;	//!< ms. The inventory is not usable right after spawning.
	protected static const int STEP_DELAY = 100;	//!< ms
	protected static const int SETTLE_DELAY = 1000;	//!< ms. Time for late failures to come in before the crate counts as done.
	protected static const int ITEMS_PER_STEP = 5;
	protected static const int MAX_RETRIES = 5;
	protected static const int MAX_LATE_FAILURES = 20;	//!< Per crate
	protected static const int MAX_CRATES = 5;
	protected static const float NEXT_CRATE_RADIUS = 8;

	protected ref array<ResourceName> m_aPending = {};
	protected ref array<ResourceName> m_aLeftover = {};
	protected InventoryStorageManagerComponent m_Inventory;
	protected int m_iCrateNumber = 1;
	protected int m_iRetries;
	protected int m_iInserted;
	protected int m_iLateFailures;
	protected bool m_bFinished;
	protected ref array<ref TTT_RSP_CrateItemCallback> m_aCallbacks = {};

	//------------------------------------------------------------------------------------------------
	//! Creates and fills a crate. Server only.
	//! \return The crate, null if it could not be created
	static IEntity SpawnCrate(ResourceName prefab, vector center, float radius, notnull array<ResourceName> items, int crateNumber = 1)
	{
		if (!Replication.IsServer())
			return null;

		if (prefab.IsEmpty())
		{
			Print("[TTT Resupply] No crate prefab set on TTT_RSP_SupplyDatabaseComponent", LogLevel.ERROR);
			return null;
		}

		Resource resource = Resource.Load(prefab);
		if (!resource || !resource.IsValid())
		{
			Print(string.Format("[TTT Resupply] Crate prefab is invalid: %1", prefab), LogLevel.ERROR);
			return null;
		}

		vector position;
		if (!SCR_WorldTools.FindEmptyTerrainPosition(position, center, radius, 0.8, 1.5))
			return null;

		EntitySpawnParams params = new EntitySpawnParams();
		params.TransformMode = ETransformMode.WORLD;
		Math3D.MatrixIdentity4(params.Transform);
		params.Transform[3] = position;

		IEntity crate = GetGame().SpawnEntityPrefab(resource, GetGame().GetWorld(), params);
		if (!crate)
			return null;

		TTT_RSP_CrateComponent component = TTT_RSP_CrateComponent.Cast(crate.FindComponent(TTT_RSP_CrateComponent));
		if (!component)
		{
			Print(string.Format("[TTT Resupply] Crate prefab has no TTT_RSP_CrateComponent: %1", prefab), LogLevel.ERROR);
			SCR_EntityHelper.DeleteEntityAndChildren(crate);
			return null;
		}

		component.StartFilling(items, crateNumber);
		return crate;
	}

	//------------------------------------------------------------------------------------------------
	protected void StartFilling(notnull array<ResourceName> items, int crateNumber)
	{
		m_aPending.Copy(items);
		m_iCrateNumber = crateNumber;
		GetGame().GetCallqueue().CallLater(FillStep, START_DELAY, false);
	}

	//------------------------------------------------------------------------------------------------
	protected void FillStep()
	{
		if (!m_Inventory)
			m_Inventory = InventoryStorageManagerComponent.Cast(GetOwner().FindComponent(InventoryStorageManagerComponent));

		if (!m_Inventory)
		{
			Print("[TTT Resupply] Crate has no inventory manager and stays empty", LogLevel.ERROR);
			return;
		}

		if (m_aPending.IsEmpty())
		{
			FinishFilling();
			return;
		}

		for (int i = 0; i < ITEMS_PER_STEP; i++)
		{
			if (m_aPending.IsEmpty())
				break;

			ResourceName item = m_aPending[0];
			TTT_RSP_CrateItemCallback callback = new TTT_RSP_CrateItemCallback(this, item);
			if (m_Inventory.TrySpawnPrefabToStorage(item, cb: callback) && callback.Accept())
			{
				m_aCallbacks.Insert(callback);
				m_aPending.RemoveOrdered(0);
				m_iRetries = 0;
				m_iInserted++;
				continue;
			}

			// The inventory may just be busy, so try again before calling it full
			m_iRetries++;
			if (m_iRetries < MAX_RETRIES)
				break;

			m_iRetries = 0;
			SetAside(item);
		}

		int delay = STEP_DELAY;
		if (m_aPending.IsEmpty())
			delay = SETTLE_DELAY;

		GetGame().GetCallqueue().CallLater(FillStep, delay, false);
	}

	//------------------------------------------------------------------------------------------------
	//! Called when an item that was already accepted could not be created
	void OnItemFailed(ResourceName item)
	{
		if (m_bFinished)
		{
			Print(string.Format("[TTT Resupply] Item failed after the crate was done: %1", item), LogLevel.ERROR);
			return;
		}

		m_iInserted--;
		m_iLateFailures++;
		if (m_iLateFailures <= MAX_LATE_FAILURES)
			m_aPending.Insert(item);
		else
			m_aLeftover.Insert(item);
	}

	//------------------------------------------------------------------------------------------------
	//! Moves all pending items of this kind to the next crate. Smaller items may still fit.
	protected void SetAside(ResourceName item)
	{
		for (int i = m_aPending.Count() - 1; i >= 0; i--)
		{
			if (m_aPending[i] != item)
				continue;

			m_aLeftover.Insert(item);
			m_aPending.RemoveOrdered(i);
		}
	}

	//------------------------------------------------------------------------------------------------
	protected void FinishFilling()
	{
		m_bFinished = true;

		if (m_aLeftover.IsEmpty())
			return;

		// If nothing at all fitted, another crate would not help
		if (m_iInserted > 0 && m_iCrateNumber < MAX_CRATES)
		{
			ResourceName prefab = SCR_ResourceNameUtils.GetPrefabName(GetOwner());
			if (SpawnCrate(prefab, GetOwner().GetOrigin(), NEXT_CRATE_RADIUS, m_aLeftover, m_iCrateNumber + 1))
				return;
		}

		Print(string.Format("[TTT Resupply] %1 items did not fit into the crates:", m_aLeftover.Count()), LogLevel.ERROR);
		foreach (ResourceName item : m_aLeftover)
		{
			Print(string.Format("[TTT Resupply]   %1", item), LogLevel.ERROR);
		}

		// Do not leave an empty extra crate behind
		array<IEntity> contents = {};
		if (m_iCrateNumber > 1 && m_iInserted <= 0 && m_Inventory.GetItems(contents) == 0)
			SCR_EntityHelper.DeleteEntityAndChildren(GetOwner());
	}

	//------------------------------------------------------------------------------------------------
	override void OnDelete(IEntity owner)
	{
		if (GetGame() && GetGame().GetCallqueue())
			GetGame().GetCallqueue().Remove(FillStep);

		super.OnDelete(owner);
	}
}
