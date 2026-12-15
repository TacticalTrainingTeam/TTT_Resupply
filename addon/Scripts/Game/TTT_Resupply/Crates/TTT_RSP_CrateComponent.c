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
	protected static const int ITEMS_PER_STEP = 5;
	protected static const int MAX_RETRIES = 5;
	protected static const int MAX_CRATES = 5;
	protected static const float NEXT_CRATE_RADIUS = 8;

	protected ref array<ResourceName> m_aPending = {};
	protected ref array<ResourceName> m_aLeftover = {};
	protected InventoryStorageManagerComponent m_Inventory;
	protected int m_iCrateNumber = 1;
	protected int m_iRetries;
	protected int m_iInserted;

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

		for (int i = 0; i < ITEMS_PER_STEP; i++)
		{
			if (m_aPending.IsEmpty())
				break;

			ResourceName item = m_aPending[0];
			if (m_Inventory.TrySpawnPrefabToStorage(item))
			{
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

		if (!m_aPending.IsEmpty())
		{
			GetGame().GetCallqueue().CallLater(FillStep, STEP_DELAY, false);
			return;
		}

		FinishFilling();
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
	}

	//------------------------------------------------------------------------------------------------
	override void OnDelete(IEntity owner)
	{
		if (GetGame() && GetGame().GetCallqueue())
			GetGame().GetCallqueue().Remove(FillStep);

		super.OnDelete(owner);
	}
}
