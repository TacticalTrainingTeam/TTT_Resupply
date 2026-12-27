//! Offers the actions of the crate the player carries. The game does not collect actions of entities attached to the
//! player, so the crate is handed over the way HandleOverride does it for inspected weapons.
//! Only while the player looks at the crate, because doors and other objects are not collected meanwhile.
modded class SCR_InteractionHandlerComponent
{
	protected static const float TTT_RSP_MIN_LOOK_DOT = 0.87;	//!< Cosine of about 30 degrees

	//------------------------------------------------------------------------------------------------
	override protected void HandleOverride(notnull ChimeraCharacter character)
	{
		super.HandleOverride(character);

		TTT_RSP_CarriableCrateComponent crate = TTT_RSP_CarriableCrateComponent.GetLocalCrate();
		if (!crate || crate.GetCarrier() != character || !TTT_RSP_IsLookingAt(crate.GetOwner()))
			return;

		m_aCollectedEntities.Insert(crate.GetOwner());
		SetManualCollectionOverride(true);
	}

	//------------------------------------------------------------------------------------------------
	protected bool TTT_RSP_IsLookingAt(notnull IEntity entity)
	{
		CameraManager cameraManager = GetGame().GetCameraManager();
		if (!cameraManager || !cameraManager.CurrentCamera())
			return false;

		CameraBase camera = cameraManager.CurrentCamera();
		vector direction = vector.Direction(camera.GetOrigin(), entity.GetOrigin()).Normalized();
		return vector.Dot(camera.GetWorldTransformAxis(2), direction) >= TTT_RSP_MIN_LOOK_DOT;
	}
}