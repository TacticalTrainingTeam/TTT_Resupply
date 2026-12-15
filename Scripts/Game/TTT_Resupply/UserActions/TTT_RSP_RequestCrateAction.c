//! Skeleton. One instance per category. See part 4 of docs/RESUPPLY_PLAN.md
class TTT_RSP_RequestCrateAction : ScriptedUserAction
{
	[Attribute("0", uiwidget: UIWidgets.ComboBox, desc: "Category of the requested crate.", enums: ParamEnumArray.FromEnum(TTT_RSP_ECategory))]
	protected TTT_RSP_ECategory m_eCategory;

	//------------------------------------------------------------------------------------------------
	//! Hidden until milestone 3, because the action does nothing yet
	override bool CanBeShownScript(IEntity user)
	{
		return false;
	}

	//------------------------------------------------------------------------------------------------
	//! Crates are created on the server only
	override bool CanBroadcastScript()
	{
		return false;
	}

	//------------------------------------------------------------------------------------------------
	override void PerformAction(IEntity pOwnerEntity, IEntity pUserEntity)
	{
		// TODO milestone 3: request the crate from the resupply point
	}
}
