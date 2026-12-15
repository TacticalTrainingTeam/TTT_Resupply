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

//! Dropdown: everyone, or one faction
[BaseContainerProps(), SCR_BaseEditorAttributeCustomTitle()]
class TTT_RSP_FactionEditorAttribute : SCR_BaseFloatValueHolderEditorAttribute
{
	//------------------------------------------------------------------------------------------------
	//! The value is 0 for everyone, otherwise the faction index + 1
	override SCR_BaseEditorAttributeVar ReadVariable(Managed item, SCR_AttributesManagerEditorComponent manager)
	{
		TTT_RSP_ResupplyPointComponent point = TTT_RSP_AttachedPointComponent.FindPoint(item);
		FactionManager factionManager = GetGame().GetFactionManager();
		if (!point || !factionManager)
			return null;

		Faction faction;
		if (!point.GetFactionKey().IsEmpty())
			faction = factionManager.GetFactionByKey(point.GetFactionKey());

		if (!faction)
			return SCR_BaseEditorAttributeVar.CreateInt(0);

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
	protected void FillValues()
	{
		m_aValues = {};
		AddValue("Everyone");

		FactionManager factionManager = GetGame().GetFactionManager();
		if (!factionManager)
			return;

		int count = factionManager.GetFactionsCount();
		for (int i = 0; i < count; i++)
		{
			AddValue(factionManager.GetFactionByIndex(i).GetFactionName());
		}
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
	override protected void CreatePresets()
	{
		m_aValues = {};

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

[BaseContainerProps(), SCR_BaseEditorAttributeCustomTitle()]
class TTT_RSP_CooldownEditorAttribute : SCR_BaseValueListEditorAttribute
{
	//------------------------------------------------------------------------------------------------
	override SCR_BaseEditorAttributeVar ReadVariable(Managed item, SCR_AttributesManagerEditorComponent manager)
	{
		TTT_RSP_ResupplyPointComponent point = TTT_RSP_AttachedPointComponent.FindPoint(item);
		if (!point)
			return null;

		return SCR_BaseEditorAttributeVar.CreateFloat(point.GetCooldown());
	}

	//------------------------------------------------------------------------------------------------
	override void WriteVariable(Managed item, SCR_BaseEditorAttributeVar var, SCR_AttributesManagerEditorComponent manager, int playerID)
	{
		TTT_RSP_ResupplyPointComponent point = TTT_RSP_AttachedPointComponent.FindPoint(item);
		if (var && point)
			point.SetCooldown(var.GetFloat());
	}
}

[BaseContainerProps(), SCR_BaseEditorAttributeCustomTitle()]
class TTT_RSP_CrateLimitEditorAttribute : SCR_BaseValueListEditorAttribute
{
	//------------------------------------------------------------------------------------------------
	override SCR_BaseEditorAttributeVar ReadVariable(Managed item, SCR_AttributesManagerEditorComponent manager)
	{
		TTT_RSP_ResupplyPointComponent point = TTT_RSP_AttachedPointComponent.FindPoint(item);
		if (!point)
			return null;

		return SCR_BaseEditorAttributeVar.CreateFloat(point.GetCrateLimit());
	}

	//------------------------------------------------------------------------------------------------
	override void WriteVariable(Managed item, SCR_BaseEditorAttributeVar var, SCR_AttributesManagerEditorComponent manager, int playerID)
	{
		TTT_RSP_ResupplyPointComponent point = TTT_RSP_AttachedPointComponent.FindPoint(item);
		if (var && point)
			point.SetCrateLimit(Math.Round(var.GetFloat()));
	}
}
