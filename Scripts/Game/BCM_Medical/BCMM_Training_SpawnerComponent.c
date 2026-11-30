enum BCMM_Training_EBodyPart { HEAD, CHEST, ABDOMEN, LEFT_ARM, RIGHT_ARM, LEFT_LEG, RIGHT_LEG }
enum BCMM_Training_ESeverity { MINOR, MODERATE, SEVERE, CRITICAL }
enum BCMM_Training_EPneumothorax { NONE, MILD, MODERATE, SEVERE, TENSION }
enum BCMM_Training_EBloodLoss { NONE, CLASS_1, CLASS_2, CLASS_3, CLASS_4 }
enum BCMM_Training_EConsciousness { CONSCIOUS, UNCONSCIOUS, CARDIAC_ARREST, DEAD }

enum BCMM_Training_EBuilderOperation
{
	CYCLE_BODY_PART,
	CYCLE_SEVERITY,
	TOGGLE_BLEEDING,
	ADD_WOUND,
	CYCLE_PNEUMOTHORAX,
	TOGGLE_AIRWAY_OBSTRUCTION,
	TOGGLE_AIRWAY_OCCLUSION,
	CYCLE_BLOOD_LOSS,
	CYCLE_CONSCIOUSNESS,
	CYCLE_RANDOM_COUNT,
	SPAWN_RANDOM_GROUP,
	CYCLE_CONFIGURED_COUNT,
	CLEAR_SPAWNED_CASUALTIES,
	CYCLE_PRESET_SLOT,
	SAVE_PRESET,
	LOAD_PRESET,
	DELETE_PRESET,
	CLEAR,
	SPAWN_CONFIGURED
}

class BCMM_Training_CasualtySpec
{
	ref array<BCMM_Training_EBodyPart> m_aBodyParts = {};
	ref array<BCMM_Training_ESeverity> m_aSeverities = {};
	ref array<bool> m_aBleeding = {};
	BCMM_Training_EPneumothorax m_ePneumothorax;
	BCMM_Training_EBloodLoss m_eBloodLoss;
	BCMM_Training_EConsciousness m_eConsciousness;
	bool m_bAirwayObstructed;
	bool m_bAirwayOccluded;

	void AddWound(BCMM_Training_EBodyPart bodyPart, BCMM_Training_ESeverity severity, bool bleeding)
	{
		m_aBodyParts.Insert(bodyPart);
		m_aSeverities.Insert(severity);
		m_aBleeding.Insert(bleeding);
	}
}

class BCMM_Training_SpawnerComponentClass : ScriptComponentClass {}

class BCMM_Training_SpawnerComponent : ScriptComponent
{
 static ref array<BCMM_Training_SpawnerComponent> Boards = {};
 static bool InTrainingArea(IEntity actor, IEntity patient)
 {
  if(!actor || !patient || BCMM_ExamBoardComponent.IsExamPatient(patient)) return false;
  foreach(BCMM_Training_SpawnerComponent board : Boards)
   if(board && board.GetOwner() && vector.Distance(actor.GetOrigin(),board.GetOwner().GetOrigin())<=50 && vector.Distance(patient.GetOrigin(),board.GetOwner().GetOrigin())<=50) return true;
  return false;
 }
 void ~BCMM_Training_SpawnerComponent() { Boards.RemoveItem(this); }

	[Attribute("{26A9756790131354}Prefabs/Characters/Factions/BLUFOR/US_Army/Character_US_Rifleman.et", UIWidgets.ResourceNamePicker, "Casualty character prefab", "et")]
	protected ResourceName m_sCasualtyPrefab;
	[Attribute("8", UIWidgets.EditBox, "Cooldown in seconds")]
	protected float m_fCooldownSeconds;

	[RplProp()] protected BCMM_Training_EBodyPart m_eSelectedBodyPart;
	[RplProp()] protected BCMM_Training_ESeverity m_eSelectedSeverity = BCMM_Training_ESeverity.MODERATE;
	[RplProp()] protected bool m_bSelectedBleeding = true;
	[RplProp()] protected BCMM_Training_EPneumothorax m_eSelectedPneumothorax;
	[RplProp()] protected bool m_bSelectedAirwayObstruction;
	[RplProp()] protected bool m_bSelectedAirwayOcclusion;
	[RplProp()] protected BCMM_Training_EBloodLoss m_eSelectedBloodLoss;
	[RplProp()] protected BCMM_Training_EConsciousness m_eSelectedConsciousness;
	[RplProp()] protected int m_iConfiguredWoundCount;
	[RplProp()] protected int m_iRandomCasualtyCount = 1;
	[RplProp()] protected int m_iConfiguredCasualtyCount = 1;
	[RplProp()] protected int m_iTrackedCasualtyCount;
	[RplProp()] protected int m_iSelectedPresetSlot = 1;
	[RplProp()] protected int m_iOccupiedPresetMask;
	[RplProp(onRplName: "OnMenuRevisionChanged")] protected int m_iMenuRevision;

	protected ref array<BCMM_Training_EBodyPart> m_aConfiguredBodyParts = {};
	protected ref array<BCMM_Training_ESeverity> m_aConfiguredSeverities = {};
	protected ref array<bool> m_aConfiguredBleeding = {};
	protected ref array<ref BCMM_Training_CasualtySpec> m_aSavedPresets = {};
	protected ref array<SCR_ChimeraCharacter> m_aSpawnedCasualties = {};
	protected float m_fNextAllowedTimeMS;
	protected static const int PROFILE_APPLY_DELAY_MS = 250;
	protected static const int MAX_CONFIGURED_WOUNDS = 21;
	protected static const int PRESET_SLOT_COUNT = 5;
	protected static const string PRESET_FILE = "$profile:BCMMedicalNativeTrainingPresets.json";

	override protected void OnPostInit(IEntity owner)
	{
		super.OnPostInit(owner);
		SetEventMask(owner, EntityEvent.INIT);
	}

	override protected void EOnInit(IEntity owner)
	{
		super.EOnInit(owner);
  if(GetGame().InPlayMode()) Boards.Insert(this);
		if (!GetGame().InPlayMode() || !Replication.IsServer()) return;
		LoadPresetsFromDisk();
	}

	protected void EnableAICardiacArrestForTraining()
	{

	}

	bool CanSpawn()
	{
		return GetOwner() && GetOwner().GetWorld() && GetOwner().GetWorld().GetWorldTime() >= m_fNextAllowedTimeMS;
	}

	string GetOperationLabel(BCMM_Training_EBuilderOperation operation)
	{
		switch (operation)
		{
			case BCMM_Training_EBuilderOperation.CYCLE_BODY_PART: return "Wound location: " + GetBodyPartName(m_eSelectedBodyPart);
			case BCMM_Training_EBuilderOperation.CYCLE_SEVERITY: return "Wound severity: " + GetSeverityName(m_eSelectedSeverity);
			case BCMM_Training_EBuilderOperation.TOGGLE_BLEEDING: return "Wound bleeding: " + GetOnOff(m_bSelectedBleeding);
			case BCMM_Training_EBuilderOperation.ADD_WOUND: return string.Format("Add wound (%1/%2 wounds)", m_iConfiguredWoundCount, MAX_CONFIGURED_WOUNDS);
			case BCMM_Training_EBuilderOperation.CYCLE_PNEUMOTHORAX: return "Chest injury: " + GetPneumothoraxName(m_eSelectedPneumothorax);
			case BCMM_Training_EBuilderOperation.TOGGLE_AIRWAY_OBSTRUCTION: return "Tongue obstruction: " + GetOnOff(m_bSelectedAirwayObstruction);
			case BCMM_Training_EBuilderOperation.TOGGLE_AIRWAY_OCCLUSION: return "Vomit occlusion: " + GetOnOff(m_bSelectedAirwayOcclusion);
			case BCMM_Training_EBuilderOperation.CYCLE_BLOOD_LOSS: return "Starting blood loss: " + GetBloodLossName(m_eSelectedBloodLoss);
			case BCMM_Training_EBuilderOperation.CYCLE_CONSCIOUSNESS: return "Initial state: " + GetConsciousnessName(m_eSelectedConsciousness);
			case BCMM_Training_EBuilderOperation.CYCLE_RANDOM_COUNT: return string.Format("Random casualty count: %1", m_iRandomCasualtyCount);
			case BCMM_Training_EBuilderOperation.SPAWN_RANDOM_GROUP: return string.Format("Spawn %1 random casualties", m_iRandomCasualtyCount);
			case BCMM_Training_EBuilderOperation.CYCLE_CONFIGURED_COUNT: return string.Format("Configured casualty count: %1", m_iConfiguredCasualtyCount);
			case BCMM_Training_EBuilderOperation.CLEAR_SPAWNED_CASUALTIES: return string.Format("Clear spawned casualties (%1)", m_iTrackedCasualtyCount);
			case BCMM_Training_EBuilderOperation.CYCLE_PRESET_SLOT: return string.Format("Preset slot: %1 (%2)", m_iSelectedPresetSlot, GetPresetStateName());
			case BCMM_Training_EBuilderOperation.SAVE_PRESET: return string.Format("Save build to slot %1", m_iSelectedPresetSlot);
			case BCMM_Training_EBuilderOperation.LOAD_PRESET: return string.Format("Load build from slot %1", m_iSelectedPresetSlot);
			case BCMM_Training_EBuilderOperation.DELETE_PRESET: return string.Format("Delete preset slot %1", m_iSelectedPresetSlot);
			case BCMM_Training_EBuilderOperation.CLEAR: return "Clear configured casualty";
			case BCMM_Training_EBuilderOperation.SPAWN_CONFIGURED: return string.Format("Spawn configured casualty (%1 wounds)", m_iConfiguredWoundCount);
		}
		return "Configure casualty";
	}

	void RequestBuilderOperation(BCMM_Training_EBuilderOperation operation)
	{
		if (!Replication.IsServer()) return;
		switch (operation)
		{
			case BCMM_Training_EBuilderOperation.CYCLE_BODY_PART: m_eSelectedBodyPart = (m_eSelectedBodyPart + 1) % 7; break;
			case BCMM_Training_EBuilderOperation.CYCLE_SEVERITY: m_eSelectedSeverity = (m_eSelectedSeverity + 1) % 4; break;
			case BCMM_Training_EBuilderOperation.TOGGLE_BLEEDING: m_bSelectedBleeding = !m_bSelectedBleeding; break;
			case BCMM_Training_EBuilderOperation.ADD_WOUND:
				AddConfiguredWound();
				break;
			case BCMM_Training_EBuilderOperation.CYCLE_PNEUMOTHORAX: m_eSelectedPneumothorax = (m_eSelectedPneumothorax + 1) % 5; break;
			case BCMM_Training_EBuilderOperation.TOGGLE_AIRWAY_OBSTRUCTION: m_bSelectedAirwayObstruction = !m_bSelectedAirwayObstruction; break;
			case BCMM_Training_EBuilderOperation.TOGGLE_AIRWAY_OCCLUSION: m_bSelectedAirwayOcclusion = !m_bSelectedAirwayOcclusion; break;
			case BCMM_Training_EBuilderOperation.CYCLE_BLOOD_LOSS: m_eSelectedBloodLoss = (m_eSelectedBloodLoss + 1) % 5; break;
			case BCMM_Training_EBuilderOperation.CYCLE_CONSCIOUSNESS: m_eSelectedConsciousness = (m_eSelectedConsciousness + 1) % 3; break;
			case BCMM_Training_EBuilderOperation.CYCLE_RANDOM_COUNT: m_iRandomCasualtyCount = (m_iRandomCasualtyCount % 12) + 1; break;
			case BCMM_Training_EBuilderOperation.SPAWN_RANDOM_GROUP: SpawnRandomGroup(); break;
			case BCMM_Training_EBuilderOperation.CYCLE_CONFIGURED_COUNT: m_iConfiguredCasualtyCount = (m_iConfiguredCasualtyCount % 12) + 1; break;
			case BCMM_Training_EBuilderOperation.CLEAR_SPAWNED_CASUALTIES: ClearSpawnedCasualties(); break;
			case BCMM_Training_EBuilderOperation.CYCLE_PRESET_SLOT: m_iSelectedPresetSlot = (m_iSelectedPresetSlot % PRESET_SLOT_COUNT) + 1; break;
			case BCMM_Training_EBuilderOperation.SAVE_PRESET: SaveCurrentPreset(); break;
			case BCMM_Training_EBuilderOperation.LOAD_PRESET: LoadSelectedPreset(); break;
			case BCMM_Training_EBuilderOperation.DELETE_PRESET: DeleteSelectedPreset(); break;
			case BCMM_Training_EBuilderOperation.CLEAR: ClearBuilder(); break;
			case BCMM_Training_EBuilderOperation.SPAWN_CONFIGURED: SpawnConfigured(); break;
		}
		m_iMenuRevision++;
		Replication.BumpMe();
		RefreshLocalInteractionMenu();
	}

	protected void OnMenuRevisionChanged()
	{
		RefreshLocalInteractionMenu();
	}

	protected void RefreshLocalInteractionMenu()
	{
		PlayerController playerController = GetGame().GetPlayerController();
		if (!playerController) return;

		SCR_HUDManagerComponent hudManager = SCR_HUDManagerComponent.Cast(playerController.GetHUDManagerComponent());
		if (!hudManager) return;

		SCR_ActionMenuInteractionDisplay actionMenu = SCR_ActionMenuInteractionDisplay.Cast(hudManager.FindInfoDisplay(SCR_ActionMenuInteractionDisplay));
		if (actionMenu) actionMenu.ForceUpdateUI();
	}

	protected void AddConfiguredWound()
	{
		if (m_iConfiguredWoundCount >= MAX_CONFIGURED_WOUNDS) return;
		m_aConfiguredBodyParts.Insert(m_eSelectedBodyPart);
		m_aConfiguredSeverities.Insert(m_eSelectedSeverity);
		m_aConfiguredBleeding.Insert(m_bSelectedBleeding);
		m_iConfiguredWoundCount++;
	}

	protected void SpawnConfigured()
	{
		if (!CanSpawn()) return;
		BeginCooldown();
		for (int i = 0; i < m_iConfiguredCasualtyCount; i++)
			GetGame().GetCallqueue().CallLater(SpawnOne, i * 450, false, BuildCurrentSpec(), GetSpawnOffset(i, m_iConfiguredCasualtyCount));
	}

	protected BCMM_Training_CasualtySpec BuildCurrentSpec()
	{
		BCMM_Training_CasualtySpec spec = new BCMM_Training_CasualtySpec();
		for (int i = 0; i < m_iConfiguredWoundCount; i++)
			spec.AddWound(m_aConfiguredBodyParts[i], m_aConfiguredSeverities[i], m_aConfiguredBleeding[i]);
		spec.m_ePneumothorax = m_eSelectedPneumothorax;
		spec.m_bAirwayObstructed = m_bSelectedAirwayObstruction;
		spec.m_bAirwayOccluded = m_bSelectedAirwayOcclusion;
		spec.m_eBloodLoss = m_eSelectedBloodLoss;
		spec.m_eConsciousness = m_eSelectedConsciousness;
		return spec;
	}

	protected void EnsurePresetSlots()
	{
		while (m_aSavedPresets.Count() < PRESET_SLOT_COUNT) m_aSavedPresets.Insert(null);
		while (m_aSavedPresets.Count() > PRESET_SLOT_COUNT) m_aSavedPresets.RemoveOrdered(m_aSavedPresets.Count() - 1);
		UpdateOccupiedPresetMask();
	}

	protected void SaveCurrentPreset()
	{
		EnsurePresetSlots();
		m_aSavedPresets[m_iSelectedPresetSlot - 1] = BuildCurrentSpec();
		UpdateOccupiedPresetMask();
		SavePresetsToDisk();
	}

	protected void LoadSelectedPreset()
	{
		EnsurePresetSlots();
		BCMM_Training_CasualtySpec spec = m_aSavedPresets[m_iSelectedPresetSlot - 1];
		if (!spec) return;
		m_aConfiguredBodyParts.Clear(); m_aConfiguredSeverities.Clear(); m_aConfiguredBleeding.Clear();
		for (int i = 0; i < spec.m_aBodyParts.Count() && i < MAX_CONFIGURED_WOUNDS; i++)
		{
			m_aConfiguredBodyParts.Insert(spec.m_aBodyParts[i]);
			m_aConfiguredSeverities.Insert(spec.m_aSeverities[i]);
			m_aConfiguredBleeding.Insert(spec.m_aBleeding[i]);
		}
		m_iConfiguredWoundCount = m_aConfiguredBodyParts.Count();
		if (m_iConfiguredWoundCount > 0)
		{
			m_eSelectedBodyPart = m_aConfiguredBodyParts[0];
			m_eSelectedSeverity = m_aConfiguredSeverities[0];
			m_bSelectedBleeding = m_aConfiguredBleeding[0];
		}
		else
		{
			m_eSelectedBodyPart = BCMM_Training_EBodyPart.HEAD;
			m_eSelectedSeverity = BCMM_Training_ESeverity.MODERATE;
			m_bSelectedBleeding = true;
		}
		m_eSelectedPneumothorax = spec.m_ePneumothorax;
		m_bSelectedAirwayObstruction = spec.m_bAirwayObstructed;
		m_bSelectedAirwayOcclusion = spec.m_bAirwayOccluded;
		m_eSelectedBloodLoss = spec.m_eBloodLoss;
		m_eSelectedConsciousness = spec.m_eConsciousness;
	}

	protected void DeleteSelectedPreset()
	{
		EnsurePresetSlots();
		m_aSavedPresets[m_iSelectedPresetSlot - 1] = null;
		UpdateOccupiedPresetMask();
		SavePresetsToDisk();
	}

	protected void UpdateOccupiedPresetMask()
	{
		m_iOccupiedPresetMask = 0;
		for (int i = 0; i < m_aSavedPresets.Count(); i++)
			if (m_aSavedPresets[i]) m_iOccupiedPresetMask |= 1 << i;
	}

	protected string GetPresetStateName()
	{
		if ((m_iOccupiedPresetMask & (1 << (m_iSelectedPresetSlot - 1))) != 0) return "saved";
		return "empty";
	}

	protected void SavePresetsToDisk()
	{
		JsonSaveContext context = new JsonSaveContext();
		context.WriteValue("version", 1);
		context.WriteValue("presets", m_aSavedPresets);
		if (!context.SaveToFile(PRESET_FILE)) Print("BCM Casualty Simulator: failed to save preset file", LogLevel.ERROR);
	}

	protected void LoadPresetsFromDisk()
	{
		JsonLoadContext context = new JsonLoadContext();
		if (context.LoadFromFile(PRESET_FILE)) context.ReadValue("presets", m_aSavedPresets);
		EnsurePresetSlots();
		Replication.BumpMe();
	}

	protected void BeginCooldown() { m_fNextAllowedTimeMS = GetOwner().GetWorld().GetWorldTime() + (m_fCooldownSeconds * 1000); }

	protected void ClearBuilder()
	{
		m_aConfiguredBodyParts.Clear(); m_aConfiguredSeverities.Clear(); m_aConfiguredBleeding.Clear();
		m_iConfiguredWoundCount = 0;
		m_eSelectedBodyPart = BCMM_Training_EBodyPart.HEAD;
		m_eSelectedSeverity = BCMM_Training_ESeverity.MODERATE;
		m_bSelectedBleeding = true;
		m_eSelectedPneumothorax = BCMM_Training_EPneumothorax.NONE;
		m_bSelectedAirwayObstruction = false; m_bSelectedAirwayOcclusion = false;
		m_eSelectedBloodLoss = BCMM_Training_EBloodLoss.NONE;
		m_eSelectedConsciousness = BCMM_Training_EConsciousness.CONSCIOUS;
	}

	protected void SpawnRandomGroup()
	{
		if (!CanSpawn()) return;
		BeginCooldown();
		for (int i = 0; i < m_iRandomCasualtyCount; i++)
		{
			GetGame().GetCallqueue().CallLater(SpawnOne, i * 450, false, CreateRandomSpec(), GetSpawnOffset(i, m_iRandomCasualtyCount));
		}
	}

	protected vector GetSpawnOffset(int index, int total)
	{
		if (total <= 1) return "0 0 2.5";
		int row = index / 4;
		int column = index % 4;
		return Vector(-4.5 + column * 3, 0, 3 + row * 3);
	}

	protected void ClearSpawnedCasualties()
	{
		GetGame().GetCallqueue().Remove(SpawnOne);
		for (int i = m_aSpawnedCasualties.Count() - 1; i >= 0; i--)
		{
			SCR_ChimeraCharacter casualty = m_aSpawnedCasualties[i];
			if (casualty) SCR_EntityHelper.DeleteEntityAndChildren(casualty);
		}
		m_aSpawnedCasualties.Clear();
		m_iTrackedCasualtyCount = 0;
	}

	protected BCMM_Training_CasualtySpec CreateRandomSpec()
	{
		BCMM_Training_CasualtySpec spec = new BCMM_Training_CasualtySpec();
		int woundCount = Math.RandomIntInclusive(1, 4);
		spec.m_eBloodLoss = Math.RandomIntInclusive(0, 4);
		int consciousnessRoll = Math.RandomIntInclusive(0, 99);
		if (consciousnessRoll < 5) spec.m_eConsciousness = BCMM_Training_EConsciousness.DEAD;
		else if (consciousnessRoll < 12) spec.m_eConsciousness = BCMM_Training_EConsciousness.CARDIAC_ARREST;
		else if (spec.m_eBloodLoss >= BCMM_Training_EBloodLoss.CLASS_3 || consciousnessRoll < 40) spec.m_eConsciousness = BCMM_Training_EConsciousness.UNCONSCIOUS;
		for (int i = 0; i < woundCount; i++)
		{
			BCMM_Training_ESeverity severity = Math.RandomIntInclusive(0, 3);
			BCMM_Training_EBodyPart bodyPart = Math.RandomIntInclusive(0, 6);
			spec.AddWound(bodyPart, severity, Math.RandomIntInclusive(0, 99) < 75);
		}
		int breathingRoll = Math.RandomIntInclusive(0, 99);
		if (breathingRoll < 35) spec.m_ePneumothorax = Math.RandomIntInclusive(1, 4);
		else if (breathingRoll < 47) spec.m_bAirwayObstructed = true;
		else if (breathingRoll < 57) spec.m_bAirwayOccluded = true;
		return spec;
	}

	protected void SpawnOne(BCMM_Training_CasualtySpec spec, vector localOffset)
	{
		SCR_ChimeraCharacter casualty = SpawnCasualty(localOffset);
		if (!casualty) return;
		m_aSpawnedCasualties.Insert(casualty);
		m_iTrackedCasualtyCount = m_aSpawnedCasualties.Count();
		Replication.BumpMe();
		GetGame().GetCallqueue().CallLater(PrepareCasualty, PROFILE_APPLY_DELAY_MS, false, casualty, spec);
	}

	protected SCR_ChimeraCharacter SpawnCasualty(vector localOffset)
	{
		if (!Replication.IsServer()) return null;
		Resource casualtyResource = Resource.Load(m_sCasualtyPrefab);
		if (!casualtyResource || !casualtyResource.IsValid()) { Print("BCM Casualty Simulator: casualty prefab could not be loaded", LogLevel.ERROR); return null; }
		EntitySpawnParams params = new EntitySpawnParams(); params.TransformMode = ETransformMode.WORLD;
		GetOwner().GetWorldTransform(params.Transform);
		// The examination board is scaled down; its casualty still spawns at full size.
		params.Transform[0] = params.Transform[0].Normalized();
		params.Transform[1] = params.Transform[1].Normalized();
		params.Transform[2] = params.Transform[2].Normalized();
		params.Transform[3] = GetOwner().GetOrigin() + params.Transform[0] * localOffset[0] + params.Transform[1] * localOffset[1] + params.Transform[2] * localOffset[2];
		SCR_TerrainHelper.SnapToTerrain(params.Transform);
		IEntity spawned = GetGame().SpawnEntityPrefab(casualtyResource, GetOwner().GetWorld(), params);
		SCR_ChimeraCharacter casualty = SCR_ChimeraCharacter.Cast(spawned);
		if (!casualty)
		{
			if (spawned) SCR_EntityHelper.DeleteEntityAndChildren(spawned);
			Print("BCM Casualty Simulator: casualty spawn failed", LogLevel.ERROR);
		}
		return casualty;
	}

	protected void RemoveWeapons(SCR_ChimeraCharacter casualty)
	{
		if (!casualty || !Replication.IsServer()) return;

		SCR_InventoryStorageManagerComponent inventoryManager = SCR_InventoryStorageManagerComponent.Cast(casualty.FindComponent(SCR_InventoryStorageManagerComponent));
		if (!inventoryManager) return;

		array<IEntity> inventoryItems = {};
		inventoryManager.GetItems(inventoryItems);
		for (int i = inventoryItems.Count() - 1; i >= 0; i--)
		{
			IEntity item = inventoryItems[i];
			if (!item || !item.FindComponent(BaseWeaponComponent)) continue;
			inventoryManager.TryDeleteItem(item);
		}
	}

	protected void PrepareCasualty(SCR_ChimeraCharacter casualty, BCMM_Training_CasualtySpec spec)
	{
		if (!casualty || !spec || !Replication.IsServer()) return;
		RemoveWeapons(casualty);
		ApplySpec(casualty, spec);
	}

	protected void ApplySpec(SCR_ChimeraCharacter casualty, BCMM_Training_CasualtySpec spec)
	{
		if (!casualty || !spec || !Replication.IsServer()) return;
		for (int i = 0; i < spec.m_aBodyParts.Count(); i++) AddWound(casualty, spec.m_aBodyParts[i], spec.m_aSeverities[i], spec.m_aBleeding[i]);
		SetPneumothorax(casualty, spec.m_ePneumothorax); SetAirway(casualty, spec.m_bAirwayObstructed, spec.m_bAirwayOccluded); SetBloodLoss(casualty, spec.m_eBloodLoss);
		if (spec.m_eConsciousness == BCMM_Training_EConsciousness.UNCONSCIOUS) ForceUnconscious(casualty);
		else if (spec.m_eConsciousness == BCMM_Training_EConsciousness.CARDIAC_ARREST) SetCardiacArrest(casualty);
		else if (spec.m_eConsciousness == BCMM_Training_EConsciousness.DEAD) KillCasualty(casualty);
	}

	protected void AddWound(SCR_ChimeraCharacter casualty, BCMM_Training_EBodyPart bodyPart, BCMM_Training_ESeverity severity, bool bleeding)
	{
		SCR_CharacterDamageManagerComponent damageManager = SCR_CharacterDamageManagerComponent.Cast(casualty.GetDamageManager()); if (!damageManager) return;
		array<HitZone> zones={};
		damageManager.GetHitZonesOfGroupFromOwner(BCMM_ClinicalChecks.NativeGroup(bodyPart),zones);
		if(zones.IsEmpty())return;
		SCR_CharacterHitZone hitZone=SCR_CharacterHitZone.Cast(zones[0]);if(!hitZone)return;
		float health = 0.75;
		if (severity == BCMM_Training_ESeverity.MODERATE) health = 0.5; else if (severity == BCMM_Training_ESeverity.SEVERE) health = 0.25; else if (severity == BCMM_Training_ESeverity.CRITICAL) health = 0.08;
		hitZone.SetHealthScaled(Math.Min(hitZone.GetHealthScaled(), health));
		damageManager.BCMM_ApplyTrainingWound(hitZone,bodyPart,1-health,bleeding);
	}

	protected void SetPneumothorax(SCR_ChimeraCharacter casualty, BCMM_Training_EPneumothorax state)
	{

  SCR_CharacterDamageManagerComponent medical = SCR_CharacterDamageManagerComponent.Cast(casualty.GetDamageManager());
  if (!medical || state==BCMM_Training_EPneumothorax.NONE) return;
  BCMM_ChestSide chest=medical.BCMM_GetPatient().LeftChest;
  chest.OpenWound=true;
  chest.CollapseFraction=0.2;
  if(state==BCMM_Training_EPneumothorax.MODERATE) chest.CollapseFraction=0.4;
  else if(state==BCMM_Training_EPneumothorax.SEVERE) chest.CollapseFraction=0.65;
  else if(state==BCMM_Training_EPneumothorax.TENSION) chest.CollapseFraction=0.75;
  chest.Tension=state==BCMM_Training_EPneumothorax.TENSION;

	}

	protected void SetAirway(SCR_ChimeraCharacter casualty, bool obstructed, bool occluded)
	{

  SCR_CharacterDamageManagerComponent medical=SCR_CharacterDamageManagerComponent.Cast(casualty.GetDamageManager());
  if(!medical) return;
  BCMM_Patient patient=medical.BCMM_GetPatient();
  patient.Airway=BCMM_AirwayCondition.PATENT;
  if(obstructed) patient.Airway=BCMM_AirwayCondition.SOFT_TISSUE_OBSTRUCTION;
  if(occluded) patient.Airway=BCMM_AirwayCondition.FOREIGN_MATERIAL_OCCLUSION;

	}

	protected void SetBloodLoss(SCR_ChimeraCharacter casualty, BCMM_Training_EBloodLoss bloodLoss)
	{
		SCR_CharacterDamageManagerComponent damageManager = SCR_CharacterDamageManagerComponent.Cast(casualty.GetDamageManager()); if (!damageManager || !damageManager.GetBloodHitZone() || bloodLoss == BCMM_Training_EBloodLoss.NONE) return;
		float volume = 0.85; if (bloodLoss == BCMM_Training_EBloodLoss.CLASS_2) volume = 0.68; else if (bloodLoss == BCMM_Training_EBloodLoss.CLASS_3) volume = 0.48; else if (bloodLoss == BCMM_Training_EBloodLoss.CLASS_4) volume = 0.28;
		damageManager.GetBloodHitZone().SetHealthScaled(volume);
	}

	protected void ForceUnconscious(SCR_ChimeraCharacter casualty)
	{
		SCR_CharacterDamageManagerComponent damageManager = SCR_CharacterDamageManagerComponent.Cast(casualty.GetDamageManager()); if (damageManager && damageManager.GetResilienceHitZone()) damageManager.GetResilienceHitZone().SetHealthScaled(0);
	}

	protected void SetCardiacArrest(SCR_ChimeraCharacter casualty)
	{

  SCR_CharacterDamageManagerComponent medical=SCR_CharacterDamageManagerComponent.Cast(casualty.GetDamageManager());
  if(!medical) return;
  BCMM_Patient patient=medical.BCMM_GetPatient();
  patient.HasSpontaneousCirculation=false;
  patient.Rhythm=BCMM_CardiacRhythm.VENTRICULAR_FIBRILLATION;
  patient.HeartRate=0;
  patient.SystolicPressure=0;
  patient.RespiratoryRate=0;
  ForceUnconscious(casualty);

	}

	protected void KillCasualty(SCR_ChimeraCharacter casualty)
	{
		SCR_CharacterDamageManagerComponent damageManager = SCR_CharacterDamageManagerComponent.Cast(casualty.GetDamageManager());
		if (!damageManager) return;

		damageManager.Kill(damageManager.GetInstigator());
	}

	protected string GetBodyPartHitZone(BCMM_Training_EBodyPart value)
	{
		switch (value) { case BCMM_Training_EBodyPart.HEAD: return "Head"; case BCMM_Training_EBodyPart.CHEST: return "Chest"; case BCMM_Training_EBodyPart.ABDOMEN: return "Abdomen"; case BCMM_Training_EBodyPart.LEFT_ARM: return "LeftArm"; case BCMM_Training_EBodyPart.RIGHT_ARM: return "RightArm"; case BCMM_Training_EBodyPart.LEFT_LEG: return "LeftLeg"; case BCMM_Training_EBodyPart.RIGHT_LEG: return "RightLeg"; } return "Chest";
	}
	protected string GetBodyPartName(BCMM_Training_EBodyPart value)
	{
		switch (value) { case BCMM_Training_EBodyPart.HEAD: return "Head"; case BCMM_Training_EBodyPart.CHEST: return "Chest"; case BCMM_Training_EBodyPart.ABDOMEN: return "Abdomen"; case BCMM_Training_EBodyPart.LEFT_ARM: return "Left arm"; case BCMM_Training_EBodyPart.RIGHT_ARM: return "Right arm"; case BCMM_Training_EBodyPart.LEFT_LEG: return "Left leg"; case BCMM_Training_EBodyPart.RIGHT_LEG: return "Right leg"; } return "Unknown";
	}
	protected string GetSeverityName(BCMM_Training_ESeverity value)
	{
		switch (value)
		{
			case BCMM_Training_ESeverity.MINOR: return "Minor";
			case BCMM_Training_ESeverity.MODERATE: return "Moderate";
			case BCMM_Training_ESeverity.SEVERE: return "Severe";
			case BCMM_Training_ESeverity.CRITICAL: return "Critical";
		}
		return "Unknown";
	}

	protected string GetPneumothoraxName(BCMM_Training_EPneumothorax value)
	{
		switch (value)
		{
			case BCMM_Training_EPneumothorax.NONE: return "None";
			case BCMM_Training_EPneumothorax.MILD: return "Mild pneumothorax";
			case BCMM_Training_EPneumothorax.MODERATE: return "Moderate pneumothorax";
			case BCMM_Training_EPneumothorax.SEVERE: return "Severe pneumothorax";
			case BCMM_Training_EPneumothorax.TENSION: return "Tension pneumothorax";
		}
		return "Unknown";
	}

	protected string GetBloodLossName(BCMM_Training_EBloodLoss value)
	{
		switch (value)
		{
			case BCMM_Training_EBloodLoss.NONE: return "None";
			case BCMM_Training_EBloodLoss.CLASS_1: return "Class I";
			case BCMM_Training_EBloodLoss.CLASS_2: return "Class II";
			case BCMM_Training_EBloodLoss.CLASS_3: return "Class III";
			case BCMM_Training_EBloodLoss.CLASS_4: return "Class IV";
		}
		return "Unknown";
	}

	protected string GetConsciousnessName(BCMM_Training_EConsciousness value)
	{
		switch (value)
		{
			case BCMM_Training_EConsciousness.CONSCIOUS: return "Conscious";
			case BCMM_Training_EConsciousness.UNCONSCIOUS: return "Unconscious";
			case BCMM_Training_EConsciousness.CARDIAC_ARREST: return "Cardiac arrest";
			case BCMM_Training_EConsciousness.DEAD: return "Dead";
		}
		return "Unknown";
	}

	protected string GetOnOff(bool value)
	{
		if (value)
			return "On";
		else
			return "Off";
	}
}


// The board registers each configured wound separately, including repeated hits
// to one limb. Native blood loss and BCM wound repair share the same injury.
modded class SCR_CharacterDamageManagerComponent
{
 void BCMM_ApplyTrainingWound(SCR_CharacterHitZone zone,int region,float severity,bool bleeding)
 {
  if(!Replication.IsServer() || !zone || IsDestroyed())return;
  float rate;
  if(bleeding)rate=zone.GetMaxBleedingRate()*severity*GetBleedingScale();
  BCMM_AddNativeWound(zone,region,BCMM_InjuryCause.GUNSHOT,rate);
  if(bleeding)AddBleedingEffectOnHitZone(zone);
  if(severity>=0.75)
  {
   if(region==BCMM_BodyRegion.LEFT_LEG)m_BCMMPatient.LeftLeg.Broken=true;
   if(region==BCMM_BodyRegion.RIGHT_LEG)m_BCMMPatient.RightLeg.Broken=true;
  }
  BCMM_PublishFractures();
 }
}
