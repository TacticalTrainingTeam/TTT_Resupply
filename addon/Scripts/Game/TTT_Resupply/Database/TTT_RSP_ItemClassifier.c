//! Decides which crate an item belongs to. First match wins, see part 2 of docs/RESUPPLY_PLAN.md
class TTT_RSP_ItemClassifier
{
	//! ACE Medical chest seal. Compared by GUID, so ACE is not a dependency.
	protected static const string GUID_ACE_CHEST_SEAL = "79379D4E43B29B88";

	protected ref map<string, TTT_RSP_ECategory> m_mRules = new map<string, TTT_RSP_ECategory>();
	protected ref map<ResourceName, TTT_RSP_ECategory> m_mCache = new map<ResourceName, TTT_RSP_ECategory>();

	//------------------------------------------------------------------------------------------------
	void TTT_RSP_ItemClassifier(array<ref TTT_RSP_ItemRule> rules)
	{
		m_mRules.Set(GUID_ACE_CHEST_SEAL, TTT_RSP_ECategory.MEDICAL_A);

		if (!rules)
			return;

		// Rules set in Workbench replace the built-in ones
		foreach (TTT_RSP_ItemRule rule : rules)
		{
			if (rule && !rule.m_sPrefab.IsEmpty())
				m_mRules.Set(SCR_ResourceNameUtils.GetPrefabGUID(rule.m_sPrefab), rule.m_eCategory);
		}
	}

	//------------------------------------------------------------------------------------------------
	//! \param[in] launcherWells Magazine types used by the launchers seen so far
	TTT_RSP_ECategory Classify(notnull IEntity item, ResourceName prefab, notnull array<typename> launcherWells)
	{
		TTT_RSP_ECategory category;
		if (m_mCache.Find(prefab, category))
			return category;

		category = FindCategory(item, prefab, launcherWells);
		m_mCache.Set(prefab, category);
		return category;
	}

	//------------------------------------------------------------------------------------------------
	protected TTT_RSP_ECategory FindCategory(notnull IEntity item, ResourceName prefab, notnull array<typename> launcherWells)
	{
		// 1. Fixed rules
		TTT_RSP_ECategory category;
		if (m_mRules.Find(SCR_ResourceNameUtils.GetPrefabGUID(prefab), category))
			return category;

		SCR_EArsenalItemType arsenalType;
		SCR_EArsenalItemMode arsenalMode;
		bool inCatalog = GetArsenalData(prefab, arsenalType, arsenalMode);

		// 2. Explosives
		SCR_GadgetComponent gadget = SCR_GadgetComponent.Cast(item.FindComponent(SCR_GadgetComponent));
		if (item.FindComponent(SCR_MineWeaponComponent) || item.FindComponent(SCR_ExplosiveChargeComponent))
			return TTT_RSP_ECategory.EXPLOSIVES;

		if (gadget && gadget.GetType() == EGadgetType.DETONATOR)
			return TTT_RSP_ECategory.EXPLOSIVES;

		if (inCatalog && arsenalType == SCR_EArsenalItemType.EXPLOSIVES)
			return TTT_RSP_ECategory.EXPLOSIVES;

		// 3. Medical
		if (FindMedicalCategory(item, inCatalog && arsenalType == SCR_EArsenalItemType.HEAL, prefab, category))
			return category;

		// 4. Magazines and rounds
		MagazineComponent magazine = MagazineComponent.Cast(item.FindComponent(MagazineComponent));
		if (magazine)
		{
			if (IsLauncherMagazine(magazine, launcherWells) || (inCatalog && arsenalType == SCR_EArsenalItemType.ROCKET_LAUNCHER))
				return TTT_RSP_ECategory.LAUNCHERS;

			return TTT_RSP_ECategory.AMMUNITION;
		}

		if (inCatalog && arsenalMode == SCR_EArsenalItemMode.AMMUNITION)
		{
			if (arsenalType == SCR_EArsenalItemType.ROCKET_LAUNCHER)
				return TTT_RSP_ECategory.LAUNCHERS;

			return TTT_RSP_ECategory.AMMUNITION;
		}

		// 5. Grenades
		if (inCatalog && (arsenalType == SCR_EArsenalItemType.LETHAL_THROWABLE || arsenalType == SCR_EArsenalItemType.NON_LETHAL_THROWABLE))
			return TTT_RSP_ECategory.GRENADES;

		// 6. Weapons: only grenades and disposable launchers are supplied
		BaseWeaponComponent weapon = BaseWeaponComponent.Cast(item.FindComponent(BaseWeaponComponent));
		if (weapon)
			return FindWeaponCategory(weapon);

		// 7. Gadgets. Before clothing, because backpack radios are both.
		if (gadget)
			return TTT_RSP_ECategory.EQUIPMENT;

		if (inCatalog && (arsenalType == SCR_EArsenalItemType.EQUIPMENT || arsenalType == SCR_EArsenalItemType.RADIO_BACKPACK || arsenalType == SCR_EArsenalItemType.WEAPON_ATTACHMENT))
			return TTT_RSP_ECategory.EQUIPMENT;

		// 8. Clothing, vests, pouches, backpacks and whatever else the catalog knows
		if (inCatalog || item.FindComponent(BaseLoadoutClothComponent) || item.FindComponent(BaseInventoryStorageComponent))
			return TTT_RSP_ECategory.NONE;

		Print(string.Format("[TTT Resupply] Unknown item, sorted into Equipment: %1", prefab), LogLevel.WARNING);
		return TTT_RSP_ECategory.EQUIPMENT;
	}

	//------------------------------------------------------------------------------------------------
	//! \return True if the item is medical
	protected bool FindMedicalCategory(notnull IEntity item, bool isArsenalMedical, ResourceName prefab, out TTT_RSP_ECategory category)
	{
		SCR_EConsumableType type = SCR_EConsumableType.NONE;
		SCR_ConsumableItemComponent consumable = SCR_ConsumableItemComponent.Cast(item.FindComponent(SCR_ConsumableItemComponent));
		if (consumable)
			type = consumable.GetConsumableType();

		if (type == SCR_EConsumableType.BANDAGE || type == SCR_EConsumableType.TOURNIQUET || type == SCR_EConsumableType.MORPHINE)
		{
			category = TTT_RSP_ECategory.MEDICAL_A;
			return true;
		}

		if (type == SCR_EConsumableType.SALINE || type == SCR_EConsumableType.MED_KIT)
		{
			category = TTT_RSP_ECategory.MEDICAL_B;
			return true;
		}

		// Other consumables are not always medical: ACE face paint is one, too
		if (!isArsenalMedical)
			return false;

		Print(string.Format("[TTT Resupply] Medical item without a rule, sorted into B: %1", prefab));
		category = TTT_RSP_ECategory.MEDICAL_B;
		return true;
	}

	//------------------------------------------------------------------------------------------------
	protected TTT_RSP_ECategory FindWeaponCategory(notnull BaseWeaponComponent weapon)
	{
		EWeaponType type = weapon.GetWeaponType();
		if (type == EWeaponType.WT_FRAGGRENADE || type == EWeaponType.WT_SMOKEGRENADE)
			return TTT_RSP_ECategory.GRENADES;

		if (type == EWeaponType.WT_ROCKETLAUNCHER && IsDisposable(weapon))
			return TTT_RSP_ECategory.LAUNCHERS;

		return TTT_RSP_ECategory.NONE;
	}

	//------------------------------------------------------------------------------------------------
	static bool IsDisposable(notnull BaseWeaponComponent weapon)
	{
		array<BaseMuzzleComponent> muzzles = {};
		weapon.GetMuzzlesList(muzzles);
		foreach (BaseMuzzleComponent muzzle : muzzles)
		{
			if (muzzle.IsDisposable())
				return true;
		}

		return false;
	}

	//------------------------------------------------------------------------------------------------
	protected bool IsLauncherMagazine(notnull MagazineComponent magazine, notnull array<typename> launcherWells)
	{
		BaseMagazineWell well = magazine.GetMagazineWell();
		if (!well)
			return false;

		return well.IsInherited(MagazineWellRPG7) || launcherWells.Contains(well.Type());
	}

	//------------------------------------------------------------------------------------------------
	//! \return True if any faction or general item catalog lists the prefab as an arsenal item
	protected bool GetArsenalData(ResourceName prefab, out SCR_EArsenalItemType type, out SCR_EArsenalItemMode mode)
	{
		SCR_EntityCatalogManagerComponent catalogManager = SCR_EntityCatalogManagerComponent.GetInstance();
		if (!catalogManager)
			return false;

		SCR_EntityCatalogEntry entry = catalogManager.GetEntryWithPrefabFromAnyCatalog(EEntityCatalogType.ITEM, prefab);
		if (!entry)
			return false;

		SCR_ArsenalItem arsenalItem = SCR_ArsenalItem.Cast(entry.GetEntityDataOfType(SCR_ArsenalItem));
		if (!arsenalItem)
			return false;

		type = arsenalItem.GetItemType();
		mode = arsenalItem.GetItemMode();
		return true;
	}
}
