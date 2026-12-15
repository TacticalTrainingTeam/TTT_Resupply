[ComponentEditorProps(category: "TTT/Resupply", description: "Turns another object into a resupply point by following it. Created by the Game Master, do not place by hand.")]
class TTT_RSP_AttachedPointComponentClass : ScriptComponentClass
{
}

//! Invisible helper that makes an existing object a resupply point, because actions cannot be added to an object during a mission.
//! It follows the object instead of being its child: a client that stops streaming the object would otherwise delete the helper too.
//! See part 6 of docs/RESUPPLY_PLAN.md
class TTT_RSP_AttachedPointComponent : ScriptComponent
{
	protected static const ResourceName HELPER_PREFAB = "{6490390F078B1F98}Prefabs/ResupplyPoints/TTT_RSP_AttachedPoint.et";
	protected static const float CHECK_INTERVAL = 1;		//!< Seconds
	protected static const float MIN_HEIGHT = 0.5;			//!< Meters above the bottom of the object
	protected static const float MAX_HEIGHT = 1.5;
	protected static const float CLICK_MARGIN = 2;			//!< Meters around a composition where clicks still count
	protected static const float MOVE_THRESHOLD_SQ = 0.0001;

	//! All helpers known to this machine
	protected static ref array<TTT_RSP_AttachedPointComponent> s_aInstances = {};

	[RplProp()]
	protected RplId m_TargetId = RplId.Invalid();

	//! Position relative to the object
	[RplProp()]
	protected vector m_vLocalPosition;

	protected SCR_EditableEntityComponent m_Target;
	protected float m_fNextCheck;
	protected bool m_bRemoving;

	//------------------------------------------------------------------------------------------------
	//! \return The helper following this object, null if there is none
	static TTT_RSP_AttachedPointComponent Find(SCR_EditableEntityComponent target)
	{
		if (!target)
			return null;

		RplId targetId = Replication.FindItemId(target);
		foreach (TTT_RSP_AttachedPointComponent instance : s_aInstances)
		{
			if (!instance || instance.m_bRemoving)
				continue;

			if (instance.m_Target == target)
				return instance;

			if (targetId.IsValid() && instance.m_TargetId == targetId)
				return instance;
		}

		return null;
	}

	//------------------------------------------------------------------------------------------------
	//! \param[in] item Object edited by the Game Master
	//! \return Its resupply point, no matter if it is built in or attached
	static TTT_RSP_ResupplyPointComponent FindPoint(Managed item)
	{
		SCR_EditableEntityComponent editable = SCR_EditableEntityComponent.Cast(item);
		if (!editable || !editable.GetOwner())
			return null;

		TTT_RSP_ResupplyPointComponent point = TTT_RSP_ResupplyPointComponent.Cast(editable.GetOwner().FindComponent(TTT_RSP_ResupplyPointComponent));
		if (point)
			return point;

		TTT_RSP_AttachedPointComponent helper = Find(editable);
		if (!helper)
			return null;

		return TTT_RSP_ResupplyPointComponent.Cast(helper.GetOwner().FindComponent(TTT_RSP_ResupplyPointComponent));
	}

	//------------------------------------------------------------------------------------------------
	//! Makes the object a resupply point. Server only.
	//! \param[in] clickPosition The actions appear close to this position
	static bool Attach(SCR_EditableEntityComponent target, vector clickPosition)
	{
		if (!Replication.IsServer() || !target || !target.GetOwner() || FindPoint(target))
			return false;

		if (!TTT_RSP_SupplyDatabaseComponent.GetInstance())
			Print("[TTT Resupply] This game mode is not based on GameMode_Base.et and has no TTT_RSP_SupplyDatabaseComponent, so nothing was recorded and resupply points offer nothing", LogLevel.WARNING);

		Resource resource = Resource.Load(HELPER_PREFAB);
		if (!resource || !resource.IsValid())
		{
			Print(string.Format("[TTT Resupply] Helper prefab is invalid: %1", HELPER_PREFAB), LogLevel.ERROR);
			return false;
		}

		vector transform[4];
		target.GetOwner().GetWorldTransform(transform);
		vector localPosition = GetLocalPosition(target.GetOwner(), clickPosition);

		EntitySpawnParams params = new EntitySpawnParams();
		params.TransformMode = ETransformMode.WORLD;
		params.Transform[0] = transform[0];
		params.Transform[1] = transform[1];
		params.Transform[2] = transform[2];
		params.Transform[3] = localPosition.Multiply4(transform);

		IEntity entity = GetGame().SpawnEntityPrefab(resource, GetGame().GetWorld(), params);
		if (!entity)
			return false;

		TTT_RSP_AttachedPointComponent helper = TTT_RSP_AttachedPointComponent.Cast(entity.FindComponent(TTT_RSP_AttachedPointComponent));
		if (!helper)
		{
			Print(string.Format("[TTT Resupply] Helper prefab has no TTT_RSP_AttachedPointComponent: %1", HELPER_PREFAB), LogLevel.ERROR);
			SCR_EntityHelper.DeleteEntityAndChildren(entity);
			return false;
		}

		helper.SetTarget(target, localPosition);
		return true;
	}

	//------------------------------------------------------------------------------------------------
	//! Server only
	protected void SetTarget(SCR_EditableEntityComponent target, vector localPosition)
	{
		m_Target = target;
		m_TargetId = Replication.FindItemId(target);
		m_vLocalPosition = localPosition;
		Replication.BumpMe();
	}

	//------------------------------------------------------------------------------------------------
	//! The object is no longer a resupply point. Server only.
	void Remove()
	{
		if (!Replication.IsServer() || m_bRemoving)
			return;

		// Not right away, because this can be called while the helper is being updated
		m_bRemoving = true;
		GetGame().GetCallqueue().CallLater(DeleteHelper, 0, false);
	}

	//------------------------------------------------------------------------------------------------
	protected void DeleteHelper()
	{
		SCR_EntityHelper.DeleteEntityAndChildren(GetOwner());
	}

	//------------------------------------------------------------------------------------------------
	//! False on a client that does not stream the object. The helper then stands still at an outdated place.
	bool IsFollowing()
	{
		return m_Target && m_Target.GetOwner() && !m_Target.GetOwner().IsDeleted();
	}

	//------------------------------------------------------------------------------------------------
	//! Height is ignored, because the click can be on a roof or on the ground below
	protected static bool IsClickOnObject(IEntity target, vector clickPosition)
	{
		vector mins, maxs;
		SCR_Global.GetWorldBoundsWithChildren(target, mins, maxs);

		return clickPosition[0] >= mins[0] - CLICK_MARGIN && clickPosition[0] <= maxs[0] + CLICK_MARGIN
			&& clickPosition[2] >= mins[2] - CLICK_MARGIN && clickPosition[2] <= maxs[2] + CLICK_MARGIN;
	}

	//------------------------------------------------------------------------------------------------
	//! Picks a spot players can reach, close to where the Game Master clicked
	protected static vector GetLocalPosition(IEntity target, vector clickPosition)
	{
		vector transform[4];
		target.GetWorldTransform(transform);
		vector position = clickPosition.InvMultiply4(transform);

		// Compositions have no model of their own. Their outline is often empty ground, so stay at the click.
		if (!target.GetVObject())
		{
			// With several objects selected, the click belongs to only one of them
			if (!IsClickOnObject(target, clickPosition))
				return Vector(0, 1, 0);

			position[1] = Math.Min(position[1] + 0.3, MAX_HEIGHT);
			return position;
		}

		// Otherwise use the closest side. The Game Master mostly clicks on roofs, which players cannot reach.
		vector mins, maxs;
		target.GetBounds(mins, maxs);

		position[0] = Math.Clamp(position[0], mins[0], maxs[0]);
		position[2] = Math.Clamp(position[2], mins[2], maxs[2]);

		float left = position[0] - mins[0];
		float right = maxs[0] - position[0];
		float back = position[2] - mins[2];
		float front = maxs[2] - position[2];
		float closest = Math.Min(Math.Min(left, right), Math.Min(back, front));

		if (closest == left)
			position[0] = mins[0];
		else if (closest == right)
			position[0] = maxs[0];
		else if (closest == back)
			position[2] = mins[2];
		else
			position[2] = maxs[2];

		float height = Math.Clamp(position[1], mins[1] + MIN_HEIGHT, mins[1] + MAX_HEIGHT);
		position[1] = Math.Min(height, maxs[1]);
		return position;
	}

	//------------------------------------------------------------------------------------------------
	override void OnPostInit(IEntity owner)
	{
		super.OnPostInit(owner);

		if (SCR_Global.IsEditMode(owner))
			return;

		s_aInstances.Insert(this);
		owner.SetFlags(EntityFlags.ACTIVE, false);
		SetEventMask(owner, EntityEvent.FRAME);
	}

	//------------------------------------------------------------------------------------------------
	override void EOnFrame(IEntity owner, float timeSlice)
	{
		if (m_bRemoving)
			return;

		m_fNextCheck -= timeSlice;
		if (m_fNextCheck <= 0)
		{
			m_fNextCheck = CHECK_INTERVAL;
			CheckTarget();
		}

		if (!m_Target || m_bRemoving)
			return;

		IEntity target = m_Target.GetOwner();
		if (!target || target.IsDeleted())
			return;

		vector transform[4];
		target.GetWorldTransform(transform);
		vector position = m_vLocalPosition.Multiply4(transform);
		if (vector.DistanceSq(position, owner.GetOrigin()) < MOVE_THRESHOLD_SQ)
			return;

		transform[3] = position;
		owner.SetWorldTransform(transform);
		owner.Update();
	}

	//------------------------------------------------------------------------------------------------
	protected void CheckTarget()
	{
		if (Replication.IsServer())
		{
			// Object deleted or destroyed
			if (!m_Target || !m_Target.GetOwner() || m_Target.GetOwner().IsDeleted() || m_Target.IsDestroyed())
				Remove();

			return;
		}

		// The object may not be streamed in on this client yet, or again
		if (!m_Target && m_TargetId.IsValid())
			m_Target = SCR_EditableEntityComponent.Cast(Replication.FindItem(m_TargetId));
	}

	//------------------------------------------------------------------------------------------------
	override void OnDelete(IEntity owner)
	{
		s_aInstances.RemoveItem(this);

		if (GetGame() && GetGame().GetCallqueue())
			GetGame().GetCallqueue().Remove(DeleteHelper);

		super.OnDelete(owner);
	}
}
