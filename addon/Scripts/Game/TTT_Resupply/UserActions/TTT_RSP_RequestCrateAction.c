//! Requests one crate. Add one instance per category, and one more with Empty set for empty crates.
//! See part 4 of docs/RESUPPLY_PLAN.md
class TTT_RSP_RequestCrateAction : ScriptedUserAction
{
	[Attribute("1", uiwidget: UIWidgets.ComboBox, desc: "Category of the requested crate.", enums: ParamEnumArray.FromEnum(TTT_RSP_ECategory))]
	protected TTT_RSP_ECategory m_eCategory;

	[Attribute("0", desc: "Requests an empty crate of the category. Only shown if the resupply point offers empty crates.")]
	protected bool m_bEmpty;

	//------------------------------------------------------------------------------------------------
	//! Looked up on use instead of in Init, because a helper entity may be attached later
	protected TTT_RSP_ResupplyPointComponent GetPoint()
	{
		return TTT_RSP_ResupplyPointComponent.FindInParents(GetOwner());
	}

	//------------------------------------------------------------------------------------------------
	override bool GetActionNameScript(out string outName)
	{
		string label = WidgetManager.Translate(TTT_RSP_CategoryHelper.GetLabel(m_eCategory));

		if (m_bEmpty)
		{
			outName = WidgetManager.Translate("#TTT_RSP-UserAction_RequestEmptyCrate", label);
			return true;
		}

		int remaining;
		TTT_RSP_ResupplyPointComponent point = GetPoint();
		if (point && point.GetRemaining(m_eCategory, remaining))
			outName = WidgetManager.Translate("#TTT_RSP-UserAction_RequestCrateLimited", label, remaining);
		else
			outName = WidgetManager.Translate("#TTT_RSP-UserAction_RequestCrate", label);

		return true;
	}

	//------------------------------------------------------------------------------------------------
	override bool CanBeShownScript(IEntity user)
	{
		TTT_RSP_AttachedPointComponent helper = TTT_RSP_AttachedPointComponent.Cast(GetOwner().FindComponent(TTT_RSP_AttachedPointComponent));
		if (helper && !helper.IsFollowing())
			return false;

		TTT_RSP_ResupplyPointComponent point = GetPoint();
		if (!point)
			return false;

		if (m_bEmpty)
			return point.IsEmptyCrateOffered(m_eCategory, user);

		return point.IsOffered(m_eCategory, user);
	}

	//------------------------------------------------------------------------------------------------
	override bool CanBePerformedScript(IEntity user)
	{
		TTT_RSP_ResupplyPointComponent point = GetPoint();
		if (!point)
			return false;

		string reason;
		bool canRequest;
		if (m_bEmpty)
			canRequest = point.CanRequestEmptyCrate(m_eCategory, user, reason);
		else
			canRequest = point.CanRequest(m_eCategory, user, reason);

		if (canRequest)
			return true;

		SetCannotPerformReason(reason);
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
		if (!Replication.IsServer())
			return;

		TTT_RSP_ResupplyPointComponent point = GetPoint();
		if (!point)
			return;

		if (m_bEmpty)
			point.RequestEmptyCrate(m_eCategory, pUserEntity);
		else
			point.RequestCrate(m_eCategory, pUserEntity);
	}
}
