//! Puts one prefab into a fixed category. NONE leaves it out of all crates.
[BaseContainerProps()]
class TTT_RSP_ItemRule
{
	[Attribute("", uiwidget: UIWidgets.ResourcePickerThumbnail, desc: "Item prefab.", params: "et")]
	ResourceName m_sPrefab;

	[Attribute("0", uiwidget: UIWidgets.ComboBox, desc: "Category. NONE means never supplied.", enums: ParamEnumArray.FromEnum(TTT_RSP_ECategory))]
	TTT_RSP_ECategory m_eCategory;
}
