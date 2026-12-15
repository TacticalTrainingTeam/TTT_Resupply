//! Supply categories. One crate type per category.
//! Labels and sorting rules: docs/RESUPPLY_PLAN.md
enum TTT_RSP_ECategory
{
	NONE,	//!< Never supplied
	AMMUNITION,
	GRENADES,
	LAUNCHERS,
	EXPLOSIVES,
	MEDICAL_A,
	MEDICAL_B,
	MEDICAL_C,
	EQUIPMENT
}

class TTT_RSP_CategoryHelper
{
	//------------------------------------------------------------------------------------------------
	//! Text shown to players.
	// TODO: replace with string table keys (EN/DE) once the table exists, it has to be made in Workbench
	static string GetLabel(TTT_RSP_ECategory category)
	{
		switch (category)
		{
			case TTT_RSP_ECategory.AMMUNITION: return "Class V - Ammunition";
			case TTT_RSP_ECategory.GRENADES: return "Class V - Grenades";
			case TTT_RSP_ECategory.LAUNCHERS: return "Class V - Launchers";
			case TTT_RSP_ECategory.EXPLOSIVES: return "Class V - Explosives";
			case TTT_RSP_ECategory.MEDICAL_A: return "Class VIII - A";
			case TTT_RSP_ECategory.MEDICAL_B: return "Class VIII - B";
			case TTT_RSP_ECategory.MEDICAL_C: return "Class VIII - C";
			case TTT_RSP_ECategory.EQUIPMENT: return "Class II - Equipment";
		}

		return "Unknown";
	}

	//------------------------------------------------------------------------------------------------
	//! Bit of a category, for replicated masks
	static int GetBit(TTT_RSP_ECategory category)
	{
		return 1 << category;
	}
}
