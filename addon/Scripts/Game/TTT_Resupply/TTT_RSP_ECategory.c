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
	//! String table key of the text shown to players. Use the enum name in logs, because a server may not translate.
	static string GetLabel(TTT_RSP_ECategory category)
	{
		switch (category)
		{
			case TTT_RSP_ECategory.AMMUNITION: return "#TTT_RSP-Category_Ammunition";
			case TTT_RSP_ECategory.GRENADES: return "#TTT_RSP-Category_Grenades";
			case TTT_RSP_ECategory.LAUNCHERS: return "#TTT_RSP-Category_Launchers";
			case TTT_RSP_ECategory.EXPLOSIVES: return "#TTT_RSP-Category_Explosives";
			case TTT_RSP_ECategory.MEDICAL_A: return "#TTT_RSP-Category_MedicalA";
			case TTT_RSP_ECategory.MEDICAL_B: return "#TTT_RSP-Category_MedicalB";
			case TTT_RSP_ECategory.MEDICAL_C: return "#TTT_RSP-Category_MedicalC";
			case TTT_RSP_ECategory.EQUIPMENT: return "#TTT_RSP-Category_Equipment";
		}

		return "#TTT_RSP-Category_Unknown";
	}

	//------------------------------------------------------------------------------------------------
	//! Bit of a category, for replicated masks
	static int GetBit(TTT_RSP_ECategory category)
	{
		return 1 << category;
	}
}
