//! Game Master settings of a resupply point. Registered in Configs/Editor/AttributeLists/Edit.conf
//! A setting is only shown for objects that are resupply points, because ReadVariable returns null for all others.

[BaseContainerProps(), SCR_BaseEditorAttributeCustomTitle()]
class TTT_RSP_EnabledEditorAttribute : SCR_BaseEditorAttribute
{
	//------------------------------------------------------------------------------------------------
	override SCR_BaseEditorAttributeVar ReadVariable(Managed item, SCR_AttributesManagerEditorComponent manager)
	{
		TTT_RSP_ResupplyPointComponent point = TTT_RSP_AttachedPointComponent.FindPoint(item);
		if (!point)
			return null;

		return SCR_BaseEditorAttributeVar.CreateBool(point.IsEnabled());
	}

	//------------------------------------------------------------------------------------------------
	override void WriteVariable(Managed item, SCR_BaseEditorAttributeVar var, SCR_AttributesManagerEditorComponent manager, int playerID)
	{
		TTT_RSP_ResupplyPointComponent point = TTT_RSP_AttachedPointComponent.FindPoint(item);
		if (var && point)
			point.SetEnabled(var.GetBool());
	}
}

//! Checkbox: also offer empty crates
[BaseContainerProps(), SCR_BaseEditorAttributeCustomTitle()]
class TTT_RSP_EmptyCratesEditorAttribute : SCR_BaseEditorAttribute
{
	//------------------------------------------------------------------------------------------------
	override SCR_BaseEditorAttributeVar ReadVariable(Managed item, SCR_AttributesManagerEditorComponent manager)
	{
		TTT_RSP_ResupplyPointComponent point = TTT_RSP_AttachedPointComponent.FindPoint(item);
		if (!point)
			return null;

		return SCR_BaseEditorAttributeVar.CreateBool(point.IsOfferingEmptyCrates());
	}

	//------------------------------------------------------------------------------------------------
	override void WriteVariable(Managed item, SCR_BaseEditorAttributeVar var, SCR_AttributesManagerEditorComponent manager, int playerID)
	{
		TTT_RSP_ResupplyPointComponent point = TTT_RSP_AttachedPointComponent.FindPoint(item);
		if (var && point)
			point.SetOfferingEmptyCrates(var.GetBool());
	}
}

//! Dropdown: everyone, or one faction
[BaseContainerProps(), SCR_BaseEditorAttributeCustomTitle()]
class TTT_RSP_FactionEditorAttribute : SCR_BaseFloatValueHolderEditorAttribute
{
	//------------------------------------------------------------------------------------------------
	//! The value is 0 for everyone, otherwise the faction index + 1. An unknown faction comes after the last one.
	override SCR_BaseEditorAttributeVar ReadVariable(Managed item, SCR_AttributesManagerEditorComponent manager)
	{
		TTT_RSP_ResupplyPointComponent point = TTT_RSP_AttachedPointComponent.FindPoint(item);
		FactionManager factionManager = GetGame().GetFactionManager();
		if (!point || !factionManager)
			return null;

		if (point.GetFactionKey().IsEmpty())
			return SCR_BaseEditorAttributeVar.CreateInt(0);

		Faction faction = factionManager.GetFactionByKey(point.GetFactionKey());
		if (!faction)
			return SCR_BaseEditorAttributeVar.CreateInt(factionManager.GetFactionsCount() + 1);

		return SCR_BaseEditorAttributeVar.CreateInt(factionManager.GetFactionIndex(faction) + 1);
	}

	//------------------------------------------------------------------------------------------------
	override void WriteVariable(Managed item, SCR_BaseEditorAttributeVar var, SCR_AttributesManagerEditorComponent manager, int playerID)
	{
		TTT_RSP_ResupplyPointComponent point = TTT_RSP_AttachedPointComponent.FindPoint(item);
		FactionManager factionManager = GetGame().GetFactionManager();
		if (!var || !point || !factionManager)
			return;

		int value = var.GetInt();
		if (value <= 0)
		{
			point.SetFactionKey("");
			return;
		}

		// The entry for an unknown faction changes nothing
		if (value > factionManager.GetFactionsCount())
			return;

		Faction faction = factionManager.GetFactionByIndex(value - 1);
		if (faction)
			point.SetFactionKey(faction.GetFactionKey());
	}

	//------------------------------------------------------------------------------------------------
	override int GetEntries(notnull array<ref SCR_BaseEditorAttributeEntry> outEntries)
	{
		FillValues();
		return super.GetEntries(outEntries);
	}

	//------------------------------------------------------------------------------------------------
	//! Keeps the array: SCR_BaseEditorAttributeFloatStringValues of the open window only has a weak reference to it
	protected void FillValues()
	{
		if (!m_aValues)
			m_aValues = {};

		m_aValues.Clear();
		AddValue("#TTT_RSP-Attribute_Faction_Everyone");

		FactionManager factionManager = GetGame().GetFactionManager();
		if (!factionManager)
			return;

		int count = factionManager.GetFactionsCount();
		for (int i = 0; i < count; i++)
		{
			AddValue(factionManager.GetFactionByIndex(i).GetFactionName());
		}

		// Only offered if it is the current value
		SCR_BaseEditorAttributeVar var = GetVariableOrCopy();
		if (var && var.GetInt() > count)
			AddValue("#TTT_RSP-Attribute_Faction_Unknown");
	}

	//------------------------------------------------------------------------------------------------
	protected void AddValue(string name)
	{
		SCR_EditorAttributeFloatStringValueHolder value = new SCR_EditorAttributeFloatStringValueHolder();
		value.SetName(name);
		value.SetFloatValue(m_aValues.Count());
		m_aValues.Insert(value);
	}
}

//! One button per category. Selected categories are offered.
[BaseContainerProps(), SCR_BaseEditorAttributeCustomTitle()]
class TTT_RSP_CategoriesEditorAttribute : SCR_BaseMultiSelectPresetsEditorAttribute
{
	//------------------------------------------------------------------------------------------------
	//! Reading, writing and the buttons all have to use this order
	protected void GetCategories(notnull out array<TTT_RSP_ECategory> categories)
	{
		categories.Clear();
		categories.Insert(TTT_RSP_ECategory.AMMUNITION);
		categories.Insert(TTT_RSP_ECategory.GRENADES);
		categories.Insert(TTT_RSP_ECategory.LAUNCHERS);
		categories.Insert(TTT_RSP_ECategory.EXPLOSIVES);
		categories.Insert(TTT_RSP_ECategory.MEDICAL_A);
		categories.Insert(TTT_RSP_ECategory.MEDICAL_B);
		categories.Insert(TTT_RSP_ECategory.MEDICAL_C);
		categories.Insert(TTT_RSP_ECategory.EQUIPMENT);
	}

	//------------------------------------------------------------------------------------------------
	override SCR_BaseEditorAttributeVar ReadVariable(Managed item, SCR_AttributesManagerEditorComponent manager)
	{
		TTT_RSP_ResupplyPointComponent point = TTT_RSP_AttachedPointComponent.FindPoint(item);
		if (!point)
			return null;

		// Resets the states
		super.ReadVariable(item, manager);

		array<TTT_RSP_ECategory> categories = {};
		GetCategories(categories);
		foreach (TTT_RSP_ECategory category : categories)
		{
			AddOrderedState(!point.IsBlocked(category));
		}

		return SCR_BaseEditorAttributeVar.CreateVector(GetFlagVector());
	}

	//------------------------------------------------------------------------------------------------
	override void WriteVariable(Managed item, SCR_BaseEditorAttributeVar var, SCR_AttributesManagerEditorComponent manager, int playerID)
	{
		TTT_RSP_ResupplyPointComponent point = TTT_RSP_AttachedPointComponent.FindPoint(item);
		if (!var || !point)
			return;

		super.WriteVariable(item, var, manager, playerID);

		array<TTT_RSP_ECategory> categories = {};
		GetCategories(categories);
		foreach (TTT_RSP_ECategory category : categories)
		{
			point.SetBlocked(category, !GetOrderedState());
		}
	}

	//------------------------------------------------------------------------------------------------
	//! Keeps the array, for the same reason as TTT_RSP_FactionEditorAttribute.FillValues
	override protected void CreatePresets()
	{
		if (!m_aValues)
			m_aValues = {};

		m_aValues.Clear();

		array<TTT_RSP_ECategory> categories = {};
		GetCategories(categories);
		foreach (TTT_RSP_ECategory category : categories)
		{
			SCR_EditorAttributeFloatStringValueHolder value = new SCR_EditorAttributeFloatStringValueHolder();
			value.SetName(TTT_RSP_CategoryHelper.GetLabel(category));
			value.SetFloatValue(m_aValues.Count());
			m_aValues.Insert(value);
		}
	}
}

//! Slider that grows if the current value is above its maximum.
//! The game would otherwise cut the value as soon as the window opens, and save that with the next change.
[BaseContainerProps(), SCR_BaseEditorAttributeCustomTitle()]
class TTT_RSP_SliderEditorAttribute : SCR_BaseValueListEditorAttribute
{
	protected float m_fConfiguredMax = -1;

	//------------------------------------------------------------------------------------------------
	override int GetEntries(notnull array<ref SCR_BaseEditorAttributeEntry> outEntries)
	{
		if (m_fConfiguredMax < 0)
			m_fConfiguredMax = m_baseValues.GetMaxValue();

		float max = m_fConfiguredMax;
		SCR_BaseEditorAttributeVar var = GetVariableOrCopy();
		if (var)
			max = Math.Max(max, var.GetFloat());

		m_baseValues.SetMaxValue(max);
		return super.GetEntries(outEntries);
	}
}

[BaseContainerProps(), SCR_BaseEditorAttributeCustomTitle()]
class TTT_RSP_CooldownEditorAttribute : TTT_RSP_SliderEditorAttribute
{
	//------------------------------------------------------------------------------------------------
	override SCR_BaseEditorAttributeVar ReadVariable(Managed item, SCR_AttributesManagerEditorComponent manager)
	{
		TTT_RSP_ResupplyPointComponent point = TTT_RSP_AttachedPointComponent.FindPoint(item);
		if (!point)
			return null;

		return SCR_BaseEditorAttributeVar.CreateFloat(Math.Round(point.GetCooldown()));
	}

	//------------------------------------------------------------------------------------------------
	override void WriteVariable(Managed item, SCR_BaseEditorAttributeVar var, SCR_AttributesManagerEditorComponent manager, int playerID)
	{
		TTT_RSP_ResupplyPointComponent point = TTT_RSP_AttachedPointComponent.FindPoint(item);
		if (var && point)
			point.SetCooldown(var.GetFloat());
	}
}

//! Stock of one category. 0: unlimited.
//! The game allows each setting class only once per object, so every category has its own class below.
[BaseContainerProps(), SCR_BaseEditorAttributeCustomTitle()]
class TTT_RSP_StockEditorAttribute : TTT_RSP_SliderEditorAttribute
{
	//------------------------------------------------------------------------------------------------
	protected TTT_RSP_ECategory GetCategory()
	{
		return TTT_RSP_ECategory.NONE;
	}

	//------------------------------------------------------------------------------------------------
	override SCR_BaseEditorAttributeVar ReadVariable(Managed item, SCR_AttributesManagerEditorComponent manager)
	{
		TTT_RSP_ResupplyPointComponent point = TTT_RSP_AttachedPointComponent.FindPoint(item);
		if (!point)
			return null;

		return SCR_BaseEditorAttributeVar.CreateFloat(point.GetFullStock(GetCategory()));
	}

	//------------------------------------------------------------------------------------------------
	//! Only called if the Game Master changed the value, so other changes do not restock
	override void WriteVariable(Managed item, SCR_BaseEditorAttributeVar var, SCR_AttributesManagerEditorComponent manager, int playerID)
	{
		TTT_RSP_ResupplyPointComponent point = TTT_RSP_AttachedPointComponent.FindPoint(item);
		if (var && point)
			point.SetFullStock(GetCategory(), Math.Round(var.GetFloat()));
	}
}

[BaseContainerProps(), SCR_BaseEditorAttributeCustomTitle()]
class TTT_RSP_StockAmmunitionEditorAttribute : TTT_RSP_StockEditorAttribute
{
	override protected TTT_RSP_ECategory GetCategory() { return TTT_RSP_ECategory.AMMUNITION; }
}

[BaseContainerProps(), SCR_BaseEditorAttributeCustomTitle()]
class TTT_RSP_StockGrenadesEditorAttribute : TTT_RSP_StockEditorAttribute
{
	override protected TTT_RSP_ECategory GetCategory() { return TTT_RSP_ECategory.GRENADES; }
}

[BaseContainerProps(), SCR_BaseEditorAttributeCustomTitle()]
class TTT_RSP_StockLaunchersEditorAttribute : TTT_RSP_StockEditorAttribute
{
	override protected TTT_RSP_ECategory GetCategory() { return TTT_RSP_ECategory.LAUNCHERS; }
}

[BaseContainerProps(), SCR_BaseEditorAttributeCustomTitle()]
class TTT_RSP_StockExplosivesEditorAttribute : TTT_RSP_StockEditorAttribute
{
	override protected TTT_RSP_ECategory GetCategory() { return TTT_RSP_ECategory.EXPLOSIVES; }
}

[BaseContainerProps(), SCR_BaseEditorAttributeCustomTitle()]
class TTT_RSP_StockMedicalAEditorAttribute : TTT_RSP_StockEditorAttribute
{
	override protected TTT_RSP_ECategory GetCategory() { return TTT_RSP_ECategory.MEDICAL_A; }
}

[BaseContainerProps(), SCR_BaseEditorAttributeCustomTitle()]
class TTT_RSP_StockMedicalBEditorAttribute : TTT_RSP_StockEditorAttribute
{
	override protected TTT_RSP_ECategory GetCategory() { return TTT_RSP_ECategory.MEDICAL_B; }
}

[BaseContainerProps(), SCR_BaseEditorAttributeCustomTitle()]
class TTT_RSP_StockMedicalCEditorAttribute : TTT_RSP_StockEditorAttribute
{
	override protected TTT_RSP_ECategory GetCategory() { return TTT_RSP_ECategory.MEDICAL_C; }
}

[BaseContainerProps(), SCR_BaseEditorAttributeCustomTitle()]
class TTT_RSP_StockEquipmentEditorAttribute : TTT_RSP_StockEditorAttribute
{
	override protected TTT_RSP_ECategory GetCategory() { return TTT_RSP_ECategory.EQUIPMENT; }
}
