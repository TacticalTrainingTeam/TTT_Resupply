[ComponentEditorProps(category: "TTT/Resupply", description: "Records what players carry at mission start. Place on the game mode.")]
class TTT_RSP_SupplyDatabaseComponentClass : SCR_BaseGameModeComponentClass
{
}

//! Skeleton. Server only. See part 1 of docs/RESUPPLY_PLAN.md
class TTT_RSP_SupplyDatabaseComponent : SCR_BaseGameModeComponent
{
	[Attribute("8", desc: "Players in one squad. Crates hold supplies for this many players.", params: "1 inf")]
	protected int m_iSquadSize;

	// TODO milestone 1: scan players on spawn, store counts, provide GetSquadSupply()
}
