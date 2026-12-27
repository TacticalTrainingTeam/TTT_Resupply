enum TTT_RSP_ECarryAction
{
	CARRY,
	DRAG,
	PUT_DOWN
}

//! Carries, drags or puts down the crate it is on. Add one instance per entry of TTT_RSP_ECarryAction.
//! The crate needs a TTT_RSP_CarriableCrateComponent.
class TTT_RSP_CarryCrateAction : ScriptedUserAction
{
	[Attribute("0", uiwidget: UIWidgets.ComboBox, desc: "What the action does.", enums: ParamEnumArray.FromEnum(TTT_RSP_ECarryAction))]
	protected TTT_RSP_ECarryAction m_eAction;

	protected TTT_RSP_CarriableCrateComponent m_Crate;

	//------------------------------------------------------------------------------------------------
	override void Init(IEntity pOwnerEntity, GenericComponent pManagerComponent)
	{
		m_Crate = TTT_RSP_CarriableCrateComponent.Cast(pOwnerEntity.FindComponent(TTT_RSP_CarriableCrateComponent));
	}

	//------------------------------------------------------------------------------------------------
	override bool CanBeShownScript(IEntity user)
	{
		if (!m_Crate)
			return false;

		if (m_eAction == TTT_RSP_ECarryAction.PUT_DOWN)
			return user && m_Crate.GetCarrier() == user;

		return m_Crate.IsLoose();
	}

	//------------------------------------------------------------------------------------------------
	override bool CanBePerformedScript(IEntity user)
	{
		if (!m_Crate)
			return false;

		if (m_eAction == TTT_RSP_ECarryAction.PUT_DOWN)
			return user && m_Crate.GetCarrier() == user;

		string reason;
		if (m_Crate.CanStart(user, m_eAction == TTT_RSP_ECarryAction.DRAG, reason))
			return true;

		SetCannotPerformReason(reason);
		return false;
	}

	//------------------------------------------------------------------------------------------------
	//! Only the server attaches and releases crates. The clients follow through replication.
	override bool CanBroadcastScript()
	{
		return false;
	}

	//------------------------------------------------------------------------------------------------
	override void PerformAction(IEntity pOwnerEntity, IEntity pUserEntity)
	{
		if (!Replication.IsServer() || !m_Crate)
			return;

		if (m_eAction != TTT_RSP_ECarryAction.PUT_DOWN)
			m_Crate.Start(pUserEntity, m_eAction == TTT_RSP_ECarryAction.DRAG);
		else if (pUserEntity && m_Crate.GetCarrier() == pUserEntity)
			m_Crate.Release();
	}
}
