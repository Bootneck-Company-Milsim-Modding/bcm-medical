// User-action bridge for the interaction menu attached to the training board.
// Actions in this file do not change medical state directly; they identify the
// requested builder operation and route it to the authoritative server.
class BCMM_Training_BaseAction : ScriptedUserAction
{
	// Finds the BCM component on the entity that owns this interaction action.
	protected BCMM_Training_SpawnerComponent GetSpawner()
	{
		IEntity owner = GetOwner();
		if (!owner) return null;
		return BCMM_Training_SpawnerComponent.Cast(owner.FindComponent(BCMM_Training_SpawnerComponent));
	}

	// Hide the action when it is accidentally attached to an incompatible entity.
	override bool CanBeShownScript(IEntity user)
	{
		return GetSpawner() != null;
	}
}

class BCMM_Training_BaseBuilderAction : BCMM_Training_BaseAction
{
 override bool HasLocalEffectOnlyScript() { return true; }
 override bool CanBePerformedScript(IEntity user)
 {
  return user && GetSpawner() && vector.Distance(GetOwner().GetOrigin(), user.GetOrigin()) <= 8;
 }
	// Concrete action classes override this to select their operation.
	protected BCMM_Training_EBuilderOperation GetOperation() { return BCMM_Training_EBuilderOperation.CLEAR; }

	// Ask the component for a live label so the menu displays current selections,
	// counts, preset occupancy, and the number of tracked casualties.
	override bool GetActionNameScript(out string outName)
	{
		BCMM_Training_SpawnerComponent spawner = GetSpawner();
		if (!spawner) return super.GetActionNameScript(outName);
		outName = spawner.GetOperationLabel(GetOperation());
		return true;
	}

	// Execute locally on a listen server, or send a validated request through the
	// local player controller when this action is performed by a remote client.
	override void PerformAction(IEntity pOwnerEntity, IEntity pUserEntity)
	{
		if (!pOwnerEntity || !pUserEntity || pOwnerEntity!=GetOwner() || vector.Distance(pOwnerEntity.GetOrigin(),pUserEntity.GetOrigin())>8) return;
		BCMM_Training_SpawnerComponent spawner = GetSpawner();
		if (!spawner) return;
		if (Replication.IsServer()) { spawner.RequestBuilderOperation(GetOperation()); return; }
		SCR_PlayerController controller = SCR_PlayerController.Cast(GetGame().GetPlayerController());
		if (controller) controller.BCMM_Training_RequestBuilderOperation(pOwnerEntity, GetOperation());
	}
}

// One small action type is provided for every menu entry. Keeping the operation
// mapping here lets all entries reuse the display and networking logic above.
class BCMM_Training_CycleBodyPartAction : BCMM_Training_BaseBuilderAction { override protected BCMM_Training_EBuilderOperation GetOperation() { return BCMM_Training_EBuilderOperation.CYCLE_BODY_PART; } }
class BCMM_Training_CycleSeverityAction : BCMM_Training_BaseBuilderAction { override protected BCMM_Training_EBuilderOperation GetOperation() { return BCMM_Training_EBuilderOperation.CYCLE_SEVERITY; } }
class BCMM_Training_ToggleBleedingAction : BCMM_Training_BaseBuilderAction { override protected BCMM_Training_EBuilderOperation GetOperation() { return BCMM_Training_EBuilderOperation.TOGGLE_BLEEDING; } }
class BCMM_Training_AddWoundAction : BCMM_Training_BaseBuilderAction { override protected BCMM_Training_EBuilderOperation GetOperation() { return BCMM_Training_EBuilderOperation.ADD_WOUND; } }
class BCMM_Training_CyclePneumothoraxAction : BCMM_Training_BaseBuilderAction { override protected BCMM_Training_EBuilderOperation GetOperation() { return BCMM_Training_EBuilderOperation.CYCLE_PNEUMOTHORAX; } }
class BCMM_Training_ToggleAirwayObstructionAction : BCMM_Training_BaseBuilderAction { override protected BCMM_Training_EBuilderOperation GetOperation() { return BCMM_Training_EBuilderOperation.TOGGLE_AIRWAY_OBSTRUCTION; } }
class BCMM_Training_ToggleAirwayOcclusionAction : BCMM_Training_BaseBuilderAction { override protected BCMM_Training_EBuilderOperation GetOperation() { return BCMM_Training_EBuilderOperation.TOGGLE_AIRWAY_OCCLUSION; } }
class BCMM_Training_CycleBloodLossAction : BCMM_Training_BaseBuilderAction { override protected BCMM_Training_EBuilderOperation GetOperation() { return BCMM_Training_EBuilderOperation.CYCLE_BLOOD_LOSS; } }
class BCMM_Training_CycleConsciousnessAction : BCMM_Training_BaseBuilderAction { override protected BCMM_Training_EBuilderOperation GetOperation() { return BCMM_Training_EBuilderOperation.CYCLE_CONSCIOUSNESS; } }
class BCMM_Training_CycleRandomCountAction : BCMM_Training_BaseBuilderAction { override protected BCMM_Training_EBuilderOperation GetOperation() { return BCMM_Training_EBuilderOperation.CYCLE_RANDOM_COUNT; } }
class BCMM_Training_SpawnRandomGroupAction : BCMM_Training_BaseBuilderAction { override protected BCMM_Training_EBuilderOperation GetOperation() { return BCMM_Training_EBuilderOperation.SPAWN_RANDOM_GROUP; } }
class BCMM_Training_CycleConfiguredCountAction : BCMM_Training_BaseBuilderAction { override protected BCMM_Training_EBuilderOperation GetOperation() { return BCMM_Training_EBuilderOperation.CYCLE_CONFIGURED_COUNT; } }
class BCMM_Training_ClearSpawnedCasualtiesAction : BCMM_Training_BaseBuilderAction { override protected BCMM_Training_EBuilderOperation GetOperation() { return BCMM_Training_EBuilderOperation.CLEAR_SPAWNED_CASUALTIES; } }
class BCMM_Training_CyclePresetSlotAction : BCMM_Training_BaseBuilderAction { override protected BCMM_Training_EBuilderOperation GetOperation() { return BCMM_Training_EBuilderOperation.CYCLE_PRESET_SLOT; } }
class BCMM_Training_SavePresetAction : BCMM_Training_BaseBuilderAction { override protected BCMM_Training_EBuilderOperation GetOperation() { return BCMM_Training_EBuilderOperation.SAVE_PRESET; } }
class BCMM_Training_LoadPresetAction : BCMM_Training_BaseBuilderAction { override protected BCMM_Training_EBuilderOperation GetOperation() { return BCMM_Training_EBuilderOperation.LOAD_PRESET; } }
class BCMM_Training_DeletePresetAction : BCMM_Training_BaseBuilderAction { override protected BCMM_Training_EBuilderOperation GetOperation() { return BCMM_Training_EBuilderOperation.DELETE_PRESET; } }
class BCMM_Training_ClearBuilderAction : BCMM_Training_BaseBuilderAction { override protected BCMM_Training_EBuilderOperation GetOperation() { return BCMM_Training_EBuilderOperation.CLEAR; } }
class BCMM_Training_SpawnConfiguredAction : BCMM_Training_BaseBuilderAction { override protected BCMM_Training_EBuilderOperation GetOperation() { return BCMM_Training_EBuilderOperation.SPAWN_CONFIGURED; } }
