//! Limits the crates of one category at a resupply point
[BaseContainerProps()]
class TTT_RSP_StockEntry
{
	[Attribute("1", uiwidget: UIWidgets.ComboBox, desc: "Limited category.", enums: ParamEnumArray.FromEnum(TTT_RSP_ECategory))]
	TTT_RSP_ECategory m_eCategory;

	[Attribute("5", desc: "Crates in stock at mission start and after a restock. 0: unlimited.", params: "0 inf")]
	int m_iCrates;
}
