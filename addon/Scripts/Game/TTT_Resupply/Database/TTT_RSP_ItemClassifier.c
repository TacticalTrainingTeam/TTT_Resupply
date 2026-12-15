//! Decides which crate an item belongs to. First match wins, see part 2 of docs/RESUPPLY_PLAN.md
class TTT_RSP_ItemClassifier
{
	protected ref map<string, TTT_RSP_ECategory> m_mRules = new map<string, TTT_RSP_ECategory>();
	protected ref map<ResourceName, TTT_RSP_ECategory> m_mCache = new map<ResourceName, TTT_RSP_ECategory>();
	//! Magazine types of the launchers seen so far
	protected ref array<string> m_aLauncherWells = {};
	//! Magazines sorted into Ammunition and their type, in case a launcher for them turns up later
	protected ref map<ResourceName, string> m_mAmmunitionWells = new map<ResourceName, string>();

	//------------------------------------------------------------------------------------------------
	void TTT_RSP_ItemClassifier(array<ref TTT_RSP_ItemRule> rules)
	{
		AddBuiltInRules();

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
	//! Items that cannot be recognised by their components alone. Compared by GUID, so ACE is not a dependency.
	protected void AddBuiltInRules()
	{
		// Medical kits of the base game
		m_mRules.Set("AE578EEA4244D41F", TTT_RSP_ECategory.MEDICAL_B);	// US
		m_mRules.Set("21EF98BFC1EB3793", TTT_RSP_ECategory.MEDICAL_B);	// USSR

		// ACE Medical
		m_mRules.Set("79379D4E43B29B88", TTT_RSP_ECategory.MEDICAL_A);	// Chest seal
		m_mRules.Set("498EBFCE4936F47B", TTT_RSP_ECategory.MEDICAL_B);	// King LT
		m_mRules.Set("661744F5F88B401C", TTT_RSP_ECategory.MEDICAL_B);	// NCD kit
		m_mRules.Set("FDFA3EAC0D60C65F", TTT_RSP_ECategory.MEDICAL_B);	// Oxygen mask
		m_mRules.Set("58CF3AB87C441295", TTT_RSP_ECategory.MEDICAL_B);	// Ammonium carbonate
		m_mRules.Set("5B2FD067D70C1E8F", TTT_RSP_ECategory.MEDICAL_B);	// Epinephrine
		m_mRules.Set("D0434D5215B54181", TTT_RSP_ECategory.MEDICAL_B);	// Metoprolol
		m_mRules.Set("02DD34077F51F65E", TTT_RSP_ECategory.MEDICAL_B);	// Naloxone
		m_mRules.Set("9BBA766CD869002C", TTT_RSP_ECategory.MEDICAL_B);	// Phenylephrine
	}

	//------------------------------------------------------------------------------------------------
	//! Registers the magazine type of a launcher.
	//! \param[out] moved Filled with magazines that counted as Ammunition until now and belong to Launchers
	void AddLauncherWell(notnull BaseMagazineWell well, notnull array<ResourceName> moved)
	{
		moved.Clear();

		string wellType = well.Type().ToString();
		if (m_aLauncherWells.Contains(wellType))
			return;

		m_aLauncherWells.Insert(wellType);

		foreach (ResourceName prefab, string magazineWell : m_mAmmunitionWells)
		{
			if (magazineWell == wellType)
				moved.Insert(prefab);
		}

		foreach (ResourceName movedPrefab : moved)
		{
			m_mAmmunitionWells.Remove(movedPrefab);
			m_mCache.Set(movedPrefab, TTT_RSP_ECategory.LAUNCHERS);
		}
	}

	//------------------------------------------------------------------------------------------------
	TTT_RSP_ECategory Classify(notnull IEntity item, ResourceName prefab)
	{
		TTT_RSP_ECategory category;
		if (m_mCache.Find(prefab, category))
			return category;

		category = FindCategory(item, prefab);
		m_mCache.Set(prefab, category);
		return category;
	}

	//------------------------------------------------------------------------------------------------
	protected TTT_RSP_ECategory FindCategory(notnull IEntity item, ResourceName prefab)
	{
		// 1. Fixed rules
		TTT_RSP_ECategory category;
		if (m_mRules.Find(SCR_ResourceNameUtils.GetPrefabGUID(prefab), category))
			return category;

		// Dog tags and other identity items are personal
		if (item.FindComponent(SCR_IdentityInventoryItemComponent))
			return TTT_RSP_ECategory.NONE;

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
			if (IsLauncherMagazine(magazine) || (inCatalog && arsenalType == SCR_EArsenalItemType.ROCKET_LAUNCHER))
				return TTT_RSP_ECategory.LAUNCHERS;

			BaseMagazineWell well = magazine.GetMagazineWell();
			if (well)
				m_mAmmunitionWells.Set(prefab, well.Type().ToString());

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

		// Other consumables are not always medical: ACE face paint is one, too.
		// Canteens and flasks are stamina kits and never medical, so they get no warning
		if (!isArsenalMedical)
		{
			if (consumable && type != SCR_EConsumableType.STAMINA_KIT)
				Print(string.Format("[TTT Resupply] Consumable is not known as medical. Add an item rule if it is: %1", prefab), LogLevel.WARNING);

			return false;
		}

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
	protected bool IsLauncherMagazine(notnull MagazineComponent magazine)
	{
		BaseMagazineWell well = magazine.GetMagazineWell();
		if (!well)
			return false;

		return well.IsInherited(MagazineWellRPG7) || m_aLauncherWells.Contains(well.Type().ToString());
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
