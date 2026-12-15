//! Game Master: right-click an object to make it a resupply point. Registered in Configs/Editor/ActionLists/Context/TempEdit.conf
[BaseContainerProps(), SCR_BaseContainerCustomTitleUIInfo("m_Info")]
class TTT_RSP_MakeResupplyPointContextAction : SCR_SelectedEntitiesContextAction
{
	//------------------------------------------------------------------------------------------------
	override bool CanBeShown(SCR_EditableEntityComponent selectedEntity, vector cursorWorldPosition, int flags)
	{
		if (!selectedEntity || !selectedEntity.GetOwner())
			return false;

		EEditableEntityType type = selectedEntity.GetEntityType();
		if (type != EEditableEntityType.GENERIC && type != EEditableEntityType.VEHICLE)
			return false;

		return !TTT_RSP_AttachedPointComponent.FindPoint(selectedEntity);
	}

	//------------------------------------------------------------------------------------------------
	override bool CanBePerformed(SCR_EditableEntityComponent selectedEntity, vector cursorWorldPosition, int flags)
	{
		return CanBeShown(selectedEntity, cursorWorldPosition, flags) && !selectedEntity.IsDestroyed();
	}

	//------------------------------------------------------------------------------------------------
	//! Runs on the server
	override void Perform(SCR_EditableEntityComponent selectedEntity, vector cursorWorldPosition)
	{
		TTT_RSP_AttachedPointComponent.Attach(selectedEntity, cursorWorldPosition);
	}
}

//! Game Master: undo the action above. Ready-made resupply points are deleted like any other object instead.
[BaseContainerProps(), SCR_BaseContainerCustomTitleUIInfo("m_Info")]
class TTT_RSP_RemoveResupplyPointContextAction : SCR_SelectedEntitiesContextAction
{
	//------------------------------------------------------------------------------------------------
	override bool CanBeShown(SCR_EditableEntityComponent selectedEntity, vector cursorWorldPosition, int flags)
	{
		return TTT_RSP_AttachedPointComponent.Find(selectedEntity) != null;
	}

	//------------------------------------------------------------------------------------------------
	override bool CanBePerformed(SCR_EditableEntityComponent selectedEntity, vector cursorWorldPosition, int flags)
	{
		return CanBeShown(selectedEntity, cursorWorldPosition, flags);
	}

	//------------------------------------------------------------------------------------------------
	//! Runs on the server
	override void Perform(SCR_EditableEntityComponent selectedEntity, vector cursorWorldPosition)
	{
		TTT_RSP_AttachedPointComponent helper = TTT_RSP_AttachedPointComponent.Find(selectedEntity);
		if (helper)
			helper.Remove();
	}
}

//! Game Master: fill up the limited categories of any resupply point
[BaseContainerProps(), SCR_BaseContainerCustomTitleUIInfo("m_Info")]
class TTT_RSP_RestockContextAction : SCR_SelectedEntitiesContextAction
{
	//------------------------------------------------------------------------------------------------
	//! Hidden for points without a limit, there is nothing to fill up
	override bool CanBeShown(SCR_EditableEntityComponent selectedEntity, vector cursorWorldPosition, int flags)
	{
		TTT_RSP_ResupplyPointComponent point = TTT_RSP_AttachedPointComponent.FindPoint(selectedEntity);
		return point && point.HasLimitedStock();
	}

	//------------------------------------------------------------------------------------------------
	override bool CanBePerformed(SCR_EditableEntityComponent selectedEntity, vector cursorWorldPosition, int flags)
	{
		return CanBeShown(selectedEntity, cursorWorldPosition, flags);
	}

	//------------------------------------------------------------------------------------------------
	//! Runs on the server
	override void Perform(SCR_EditableEntityComponent selectedEntity, vector cursorWorldPosition)
	{
		TTT_RSP_ResupplyPointComponent point = TTT_RSP_AttachedPointComponent.FindPoint(selectedEntity);
		if (point)
			point.Restock();
	}
}
