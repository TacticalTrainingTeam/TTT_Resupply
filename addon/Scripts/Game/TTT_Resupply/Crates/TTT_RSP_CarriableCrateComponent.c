[ComponentEditorProps(category: "TTT/Resupply", description: "Lets players carry and drag this crate. The attributes of the base class apply to carrying.")]
class TTT_RSP_CarriableCrateComponentClass : ACE_CarriableEntityComponentClass
{
}

//! Lets players carry and drag a crate. Relies on ACE_CarriableEntityComponent of ACE Core Dev, which attaches the crate to
//! the player on every machine, slows the player down, puts the weapon away and lets go on death, disconnect or Ctrl+X.
//! Added here: the second mode, the weight limits, the collision and putting the crate down on the ground.
//! See part 5 of docs/RESUPPLY_PLAN.md
class TTT_RSP_CarriableCrateComponent : ACE_CarriableEntityComponent
{
	protected static const int RETRY_DELAY = 1000;			//!< ms
	protected static const int WEIGHT_DELAY = 2000;			//!< ms between two checks of the weight
	protected static const float WEIGHT_STEP = 0.1;			//!< kg, smaller changes are not sent
	protected static const float MAX_DISTANCE = 5;			//!< m, a bit more than the menu allows, because positions lag behind
	protected static const float CHEST_HEIGHT = 1;			//!< m
	protected static const float WALL_DISTANCE = 0.4;		//!< m kept between the crate and a wall in front of the player
	protected static const vector GROUND_TRACE_OFFSET = "0 0.5 0";	//!< Finds the ground even if the crate dips into a slope

	[Attribute(desc: "Where the crate is attached while it is dragged. Attachment Point is used while it is carried.", category: "Dragging")]
	protected ref PointInfo m_DragPoint;

	[Attribute("40", desc: "Heaviest crate that can be carried, with its contents. 0 means no limit.", params: "0 inf", category: "Weight")]
	protected float m_fMaxCarryWeight;

	[Attribute("0", desc: "Heaviest crate that can be dragged, with its contents. 0 means no limit.", params: "0 inf", category: "Weight")]
	protected float m_fMaxDragWeight;

	//! Set together with the carrier. Clients get both values before OnCarrierChanged is called.
	[RplProp()]
	protected bool m_bDragged;

	//! Clients only know the contents of a crate once it was opened or carried, so the server tells them the weight
	[RplProp()]
	protected float m_fWeight;

	protected ref PointInfo m_CarryPoint;

	//! The crate the player on this machine carries
	protected static TTT_RSP_CarriableCrateComponent s_LocalCrate;

	//------------------------------------------------------------------------------------------------
	//! \return The crate the player on this machine carries, null if there is none
	static TTT_RSP_CarriableCrateComponent GetLocalCrate()
	{
		return s_LocalCrate;
	}

	//------------------------------------------------------------------------------------------------
	//! Runs on the client for the menu, and again on the server before the crate is attached
	bool CanStart(IEntity user, bool drag, out string reason)
	{
		SCR_ChimeraCharacter character = SCR_ChimeraCharacter.Cast(user);
		if (!character)
			return false;

		SCR_CharacterControllerComponent controller = SCR_CharacterControllerComponent.Cast(character.GetCharacterController());
		if (!controller || controller.GetLifeState() != ECharacterLifeState.ALIVE)
			return false;

		if (!IsLoose() || !controller.ACE_CanCarry(GetOwner(), reason))
			return false;

		TTT_RSP_CrateComponent crate = TTT_RSP_CrateComponent.Cast(GetOwner().FindComponent(TTT_RSP_CrateComponent));
		if (crate && crate.IsFilling())
		{
			reason = "#TTT_RSP-CannotPerform_Packing";
			return false;
		}

		float limit = m_fMaxCarryWeight;
		if (drag)
			limit = m_fMaxDragWeight;

		if (limit > 0 && GetWeight() > limit)
		{
			reason = "#AR-Inventory_InfoTooHeavy";
			return false;
		}

		return true;
	}

	//------------------------------------------------------------------------------------------------
	//! Server only. The game does not check on the server how far away the player is.
	void Start(IEntity user, bool drag)
	{
		string reason;
		if (!Replication.IsServer() || !CanStart(user, drag, reason))
			return;

		if (vector.Distance(user.GetOrigin(), GetOwner().GetOrigin()) > MAX_DISTANCE)
			return;

		m_bDragged = drag;
		Carry(SCR_ChimeraCharacter.Cast(user));
	}

	//------------------------------------------------------------------------------------------------
	//! False while the crate is carried, or stored in a backpack or vehicle
	bool IsLoose()
	{
		return !IsCarried() && !GetOwner().GetParent();
	}

	//------------------------------------------------------------------------------------------------
	//! \return Weight of the crate and its contents in kg
	protected float GetWeight()
	{
		if (!Replication.IsServer())
			return m_fWeight;

		InventoryItemComponent item = GetItem();
		if (!item)
			return 0;

		return item.GetTotalWeight();
	}

	//------------------------------------------------------------------------------------------------
	//! Server only. The game has no event for a changed total weight.
	protected void UpdateWeight()
	{
		float weight = GetWeight();
		if (Math.AbsFloat(weight - m_fWeight) < WEIGHT_STEP
			&& (m_fMaxCarryWeight <= 0 || (weight > m_fMaxCarryWeight) == (m_fWeight > m_fMaxCarryWeight))
			&& (m_fMaxDragWeight <= 0 || (weight > m_fMaxDragWeight) == (m_fWeight > m_fMaxDragWeight)))
			return;

		m_fWeight = weight;
		Replication.BumpMe();
	}

	//------------------------------------------------------------------------------------------------
	protected InventoryItemComponent GetItem()
	{
		return InventoryItemComponent.Cast(GetOwner().FindComponent(InventoryItemComponent));
	}

	//------------------------------------------------------------------------------------------------
	override void OnPostInit(IEntity owner)
	{
		super.OnPostInit(owner);
		m_CarryPoint = m_AttachmentPoint;

		if (GetGame().InPlayMode() && Replication.IsServer())
			GetGame().GetCallqueue().CallLater(UpdateWeight, WEIGHT_DELAY, true);
	}

	//------------------------------------------------------------------------------------------------
	//! Runs on every machine, when the crate is picked up and when it is put down
	override protected void OnCarrierChanged()
	{
		IEntity previousCarrier = m_pCarrier;
		if (m_iCarrierID.IsValid())
			ApplyMode();

		super.OnCarrierChanged();

		if (m_pCarrier)
		{
			SetMovable(true);
			return;
		}

		// A client may not know the carrier yet. The crate is attached as soon as it does.
		if (m_iCarrierID.IsValid())
		{
			GetGame().GetCallqueue().Remove(OnCarrierChanged);
			GetGame().GetCallqueue().CallLater(OnCarrierChanged, RETRY_DELAY, false);
			return;
		}

		SetMovable(false);
		if (previousCarrier && Replication.IsServer())
			PutDown(previousCarrier);
	}

	//------------------------------------------------------------------------------------------------
	//! ACE knows only one mode per component, so its settings are switched before it uses them.
	//! Dragging works like dragging casualties in ACE: crouched and only backwards.
	protected void ApplyMode()
	{
		if (m_bDragged && m_DragPoint)
			m_AttachmentPoint = m_DragPoint;
		else
			m_AttachmentPoint = m_CarryPoint;

		m_bCarrierAllowWalkingForward = !m_bDragged;
		m_bCarrierAllowWalkingSideways = !m_bDragged;
		m_bCarrierAllowStandStance = !m_bDragged;
	}

	//------------------------------------------------------------------------------------------------
	//! Characters move on their own machine, so the crate must not push them on any machine.
	//! The game's boxes are static bodies: they are either in the collision world or not.
	//! Only the crate itself is switched. The items in it stay without collision.
	protected void SetMovable(bool movable)
	{
		IEntity owner = GetOwner();
		if (movable)
		{
			owner.ClearFlags(EntityFlags.STATIC, false);
			SCR_PhysicsHelper.ChangeSimulationState(owner, SimulationState.NONE);
			return;
		}

		owner.SetFlags(EntityFlags.STATIC, false);
		SCR_PhysicsHelper.ChangeSimulationState(owner, SimulationState.COLLISION);
	}

	//------------------------------------------------------------------------------------------------
	//! Places the crate on the ground in front of the previous carrier, or in front of a wall between them. Server only.
	protected void PutDown(notnull IEntity previousCarrier)
	{
		IEntity owner = GetOwner();
		vector position = owner.GetOrigin();
		array<IEntity> excluded = {owner, previousCarrier};

		// Without collision the crate can be inside or behind a wall
		vector chest = previousCarrier.GetOrigin() + Vector(0, CHEST_HEIGHT, 0);
		vector target = Vector(position[0], chest[1], position[2]);
		float distance = vector.Distance(chest, target);
		if (distance > 0)
		{
			TraceParam param = new TraceParam();
			param.Start = chest;
			param.End = target + (target - chest) * (WALL_DISTANCE / distance);
			param.Flags = TraceFlags.WORLD | TraceFlags.ENTS;
			param.LayerMask = EPhysicsLayerPresets.Projectile;
			param.ExcludeArray = excluded;

			float fraction = owner.GetWorld().TraceMove(param, null);
			if (fraction < 1)
			{
				float free = Math.Max(fraction * (distance + WALL_DISTANCE) - WALL_DISTANCE, 0);
				vector blocked = chest + (target - chest) * (free / distance);
				position[0] = blocked[0];
				position[2] = blocked[2];
			}
		}

		float yaw = owner.GetYawPitchRoll()[0];
		PlaceAt(position, yaw);
		SCR_EntityHelper.SnapToGround(owner, excluded, startOffset: GROUND_TRACE_OFFSET, onlyStatic: true);
		owner.Update();

		// Clients would otherwise leave the crate where they last saw it in the player's hands
		Rpc(RpcDo_PlaceAt, owner.GetOrigin(), yaw);
	}

	//------------------------------------------------------------------------------------------------
	[RplRpc(RplChannel.Reliable, RplRcver.Broadcast)]
	protected void RpcDo_PlaceAt(vector position, float yaw)
	{
		PlaceAt(position, yaw);
	}

	//------------------------------------------------------------------------------------------------
	protected void PlaceAt(vector position, float yaw)
	{
		vector transform[4];
		Math3D.AnglesToMatrix(Vector(yaw, 0, 0), transform);
		transform[3] = position;

		IEntity owner = GetOwner();
		owner.SetWorldTransform(transform);
		owner.Update();
	}

	//------------------------------------------------------------------------------------------------
	//! Gives players who join or come closer later the current position, also for crates placed in the World Editor
	override protected bool RplSave(ScriptBitWriter writer)
	{
		if (!super.RplSave(writer))
			return false;

		bool loose = IsLoose();
		writer.WriteBool(loose);
		if (loose)
		{
			writer.WriteVector(GetOwner().GetOrigin());
			writer.WriteFloat(GetOwner().GetYawPitchRoll()[0]);
		}

		return true;
	}

	//------------------------------------------------------------------------------------------------
	override protected bool RplLoad(ScriptBitReader reader)
	{
		if (!super.RplLoad(reader))
			return false;

		bool loose;
		reader.ReadBool(loose);
		if (loose)
		{
			vector position;
			float yaw;
			reader.ReadVector(position);
			reader.ReadFloat(yaw);
			PlaceAt(position, yaw);
		}

		return true;
	}

	//------------------------------------------------------------------------------------------------
	override protected void AttachHandlersAuthority()
	{
		super.AttachHandlersAuthority();

		// Streamed in and out together with the carrier, like items the game attaches in SCR_PlaceableInventoryItemComponent
		SetNodeParent(m_pCarrier.GetRplComponent());

		// Nobody can open the crate or put it into an inventory while it is carried
		InventoryItemComponent item = GetItem();
		if (item)
			item.RequestUserLock(GetOwner(), true);
	}

	//------------------------------------------------------------------------------------------------
	override protected void DetachHandlersAuthority()
	{
		SetNodeParent(null);
		super.DetachHandlersAuthority();

		InventoryItemComponent item = GetItem();
		if (item)
			item.RequestUserLock(GetOwner(), false);
	}

	//------------------------------------------------------------------------------------------------
	protected void SetNodeParent(RplComponent parent)
	{
		RplComponent rpl = RplComponent.Cast(GetOwner().FindComponent(RplComponent));
		if (!rpl || !rpl.GetNode())
			return;

		if (parent)
			rpl.GetNode().SetParent(parent.GetNode());
		else
			rpl.GetNode().SetParent(null);
	}

	//------------------------------------------------------------------------------------------------
	override protected void AttachHandlersOwner()
	{
		super.AttachHandlersOwner();

		// ACE limits the movement in EOnFrame, which props do not get by default
		GetOwner().SetFlags(EntityFlags.ACTIVE, false);
		s_LocalCrate = this;
	}

	//------------------------------------------------------------------------------------------------
	override protected void DetachHandlersOwner()
	{
		GetOwner().ClearFlags(EntityFlags.ACTIVE, false);
		if (s_LocalCrate == this)
			s_LocalCrate = null;

		super.DetachHandlersOwner();
	}

	//------------------------------------------------------------------------------------------------
	//! A crate can be deleted while it is carried, for example by the Game Master. ACE does not expect that,
	//! and the player could not enter vehicles or carry anything for the rest of their life.
	override void OnDelete(IEntity owner)
	{
		if (GetGame() && GetGame().GetCallqueue())
		{
			GetGame().GetCallqueue().Remove(OnCarrierChanged);
			GetGame().GetCallqueue().Remove(UpdateWeight);
		}

		if (GetGame() && m_pCarrier && !m_pCarrier.IsDeleted())
			ReleaseCarrierOnDelete();

		super.OnDelete(owner);
	}

	//------------------------------------------------------------------------------------------------
	protected void ReleaseCarrierOnDelete()
	{
		RplComponent rpl = m_pCarrier.GetRplComponent();
		if (!rpl)
			return;

		if (rpl.IsOwner() && GetGame().GetInputManager())
			DetachHandlersOwner();

		if (rpl.IsProxy())
			return;

		SCR_BaseGameMode gameMode = SCR_BaseGameMode.Cast(GetGame().GetGameMode());
		if (gameMode)
			gameMode.GetOnPlayerDisconnected().Remove(OnCarrierDisconnected);

		SCR_CharacterControllerComponent controller = SCR_CharacterControllerComponent.Cast(m_pCarrier.GetCharacterController());
		if (!controller)
			return;

		controller.m_OnLifeStateChanged.Remove(OnCarrierLifeStateChanged);
		controller.ACE_SetCarried(null);
	}
}
