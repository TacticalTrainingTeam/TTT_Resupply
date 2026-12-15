//! Assigns a crate prefab to a category
[BaseContainerProps()]
class TTT_RSP_CrateEntry
{
	[Attribute("1", uiwidget: UIWidgets.ComboBox, desc: "Category of the crate.", enums: ParamEnumArray.FromEnum(TTT_RSP_ECategory))]
	TTT_RSP_ECategory m_eCategory;

	[Attribute("", uiwidget: UIWidgets.ResourcePickerThumbnail, desc: "Crate prefab. Needs TTT_RSP_CrateComponent and an inventory.", params: "et")]
	ResourceName m_sPrefab;
}
