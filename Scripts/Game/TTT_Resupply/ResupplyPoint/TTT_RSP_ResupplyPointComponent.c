[ComponentEditorProps(category: "TTT/Resupply", description: "Makes this entity a resupply point.")]
class TTT_RSP_ResupplyPointComponentClass : ScriptComponentClass
{
}

//! Skeleton. See part 3 of docs/RESUPPLY_PLAN.md
class TTT_RSP_ResupplyPointComponent : ScriptComponent
{
	[Attribute("1", desc: "Players can request crates here.")]
	protected bool m_bEnabled;

	[Attribute("30", desc: "Seconds until the next crate can be requested.", params: "0 inf")]
	protected float m_fCooldown;

	// TODO milestone 3: faction, allowed categories, limits, replication, crate spawning

	//------------------------------------------------------------------------------------------------
	bool IsEnabled()
	{
		return m_bEnabled;
	}
}
