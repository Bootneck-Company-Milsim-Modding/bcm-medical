// The lease outlives the component so native entity deletion cannot strand
// a surviving casualty on the non-contact collision layer.
class BCMM_StretcherCollisionLease
{
 protected static ref array<ref BCMM_StretcherCollisionLease> s_Leases={};
 protected IEntity m_Station;
 protected IEntity m_Patient;
 protected ref BCMM_TransportCollision m_Collision=new BCMM_TransportCollision();
 static BCMM_StretcherCollisionLease Begin(IEntity station,IEntity patient)
 {
  BCMM_StretcherCollisionLease lease=new BCMM_StretcherCollisionLease();
  lease.m_Station=station;lease.m_Patient=patient;
  lease.m_Collision.PreserveControllerCollision();s_Leases.Insert(lease);return lease;
 }
 void Apply(){if(m_Station && m_Patient)m_Collision.Apply(m_Patient,EPhysicsLayerPresets.FireGeo);}
 void Release()
 {
  m_Collision.Restore(m_Patient);
  m_Station=null;m_Patient=null;s_Leases.RemoveItem(this);
 }
 static void Update()
 {
  for(int i=s_Leases.Count()-1;i>=0;i--)
  {
   BCMM_StretcherCollisionLease lease=s_Leases[i];
   ChimeraCharacter patient=ChimeraCharacter.Cast(lease.m_Patient);
   if(!lease.m_Station || !patient || !patient.GetCharacterController().IsUnconscious() || patient.GetCharacterController().GetLifeState()==ECharacterLifeState.DEAD)
    lease.Release();
  }
 }
}
// Original stationary casualty placement. The native character retains inventory,
// damage, unconsciousness and movement replication; this component never heals it.
[ComponentEditorProps(category: "GameScripted/BCM Medical")]
class BCMM_StretcherComponentClass : ScriptComponentClass {}
class BCMM_StretcherComponent : ScriptComponent
{
 protected static ref array<BCMM_StretcherComponent> s_Stretchers = {};
 static const float PATIENT_HEIGHT = 0.257;
 [RplProp()] protected RplId m_Patient = RplId.Invalid();
 protected ref BCMM_StretcherCollisionLease m_OccupantCollision;
 protected IEntity m_CollisionPatient;
 protected float m_PlacementSettleUntil;
 protected float m_NextSupineRepair;
 protected int m_PatientPlacementToken;
 protected int m_LocalPatientPlacementToken;
 protected RplId m_ReleasedPatient = RplId.Invalid();
 protected RplId m_PlacementPatient = RplId.Invalid();
 protected vector m_PlacementPosition;
 protected float m_PlacementUntil;
 protected IEntity m_SearchActor;
 protected IEntity m_Nearest;
 protected float m_NearestDistance;
 override protected void OnPostInit(IEntity owner)
 {
  super.OnPostInit(owner); s_Stretchers.Insert(this);
  GetGame().GetCallqueue().CallLater(RefreshOccupant, 250, true);
 }
 override protected void OnDelete(IEntity owner)
 {
  if (GetGame())
  {
   GetGame().GetCallqueue().Remove(RefreshOccupant);
   GetGame().GetCallqueue().Remove(ConfirmSupine);
  }
  RestoreOccupantCollision();
  s_Stretchers.RemoveItem(this);
  // A stationary patient remains a native world character if the stretcher is deleted.
  super.OnDelete(owner);
 }
 IEntity Patient()
 {
  if(m_Patient==m_ReleasedPatient) { return null; }
  return BCMM_BodyBagComponent.Resolve(m_Patient);
 }
 protected void RestoreOccupantCollision()
 {
  if(m_OccupantCollision)m_OccupantCollision.Release();
  m_OccupantCollision=null;
  m_CollisionPatient=null;
 }
 protected void SyncOccupantCollision()
 {
  ChimeraCharacter patient=ChimeraCharacter.Cast(Patient());
  if(patient && (!patient.GetCharacterController().IsUnconscious() || patient.GetCharacterController().GetLifeState()==ECharacterLifeState.DEAD)) patient=null;
  if(m_CollisionPatient!=patient) RestoreOccupantCollision();
  if(!patient)return;
  m_CollisionPatient=patient;
  // Keep projectile hit geometry, but remove physical contact with the cot,
  // terrain, vehicles and other characters while the casualty is placed.
  if(!m_OccupantCollision)m_OccupantCollision=BCMM_StretcherCollisionLease.Begin(GetOwner(),patient);
  m_OccupantCollision.Apply();
 }
 protected void RefreshOccupant()
 {
  SyncOccupantCollision();
  if(!Replication.IsServer())return;
  IEntity patient = Patient();
  ChimeraCharacter character = ChimeraCharacter.Cast(patient);
  if (m_Patient != RplId.Invalid() && (!character || character.GetCharacterController().GetLifeState()==ECharacterLifeState.DEAD || !character.GetCharacterController().IsUnconscious() || (GetGame().GetWorld().GetWorldTime() >= m_PlacementSettleUntil && vector.Distance(patient.GetOrigin(), GetOwner().GetOrigin()) > 1.6)))
  { m_Patient = RplId.Invalid(); RestoreOccupantCollision(); Replication.BumpMe(); }
  else if(character)
  {
   SCR_CharacterDamageManagerComponent medical=SCR_CharacterDamageManagerComponent.Cast(patient.FindComponent(SCR_CharacterDamageManagerComponent));
   if(medical)medical.BCMM_GetPatient().InRecoveryPosition=false;
   if(GetGame().GetWorld().GetWorldTime()<m_NextSupineRepair || BCMM_RecoveryPosition.OnBack(patient))return;
   // A later unconscious animation transition can undo the initial placement
   // pose. Reconfirm it on the owning client as well as the authority.
   m_NextSupineRepair=GetGame().GetWorld().GetWorldTime()+5000;
   vector placement[4];GetOwner().GetWorldTransform(placement);
   CommitPatientPlacement(patient,placement[3]+placement[1]*PATIENT_HEIGHT,GetOwner().GetAngles());
  }
 }
 static bool OnAnotherStretcher(IEntity patient)
 {
  foreach (BCMM_StretcherComponent stretcher : s_Stretchers)
   if (stretcher && stretcher.Patient() == patient) return true;
  return false;
 }
 bool ActorCanUse(IEntity actor)
 {
  ChimeraCharacter character = ChimeraCharacter.Cast(actor);
  if (!character || GetOwner().GetParent() || character.IsInVehicle()) return false;
  CharacterControllerComponent controller = character.GetCharacterController();
  if (!controller || controller.GetLifeState() != ECharacterLifeState.ALIVE || controller.IsUnconscious() || controller.IsSwimming() || controller.IsFalling()) return false;
  if (vector.Distance(actor.GetOrigin(), GetOwner().GetOrigin()) > BCMM_TreatmentAccess.Setting("treatmentRangeMetres")) return false;
  TraceParam sight = new TraceParam();
  sight.Start = character.EyePosition(); sight.End = GetOwner().GetOrigin() + "0 0.5 0";
  sight.Flags = TraceFlags.WORLD | TraceFlags.ENTS; sight.LayerMask = EPhysicsLayerPresets.Projectile;
  array<IEntity> exclusions = {actor, GetOwner()};
  if (Patient()) exclusions.Insert(Patient());
  sight.ExcludeArray = exclusions;
  return actor.GetWorld().TraceMove(sight) >= 0.99;
 }
 bool CanPlace(IEntity actor, IEntity patient)
 {
  ChimeraCharacter casualty = ChimeraCharacter.Cast(patient);
  if (!casualty || actor == patient || Patient() || !ActorCanUse(actor) || casualty.IsInVehicle() || casualty.GetParent()) return false;
  CharacterControllerComponent controller = casualty.GetCharacterController();
  if (controller.GetLifeState() == ECharacterLifeState.DEAD || !controller.IsUnconscious()) return false;
  if (OnAnotherStretcher(patient) || BCMM_SplintTreatment.IsBusy(actor, patient)) return false;
  return BCMM_TreatmentAccess.CanReach(actor, patient);
 }
 IEntity FindCasualty(IEntity actor)
 {
  if (!ActorCanUse(actor) || Patient()) return null;
  m_SearchActor = actor; m_Nearest = null; m_NearestDistance = float.MAX;
  actor.GetWorld().QueryEntitiesBySphere(actor.GetOrigin(), BCMM_TreatmentAccess.Setting("treatmentRangeMetres"), Collect, null, EQueryEntitiesFlags.DYNAMIC);
  m_SearchActor = null; return m_Nearest;
 }
 void CommitPatientPlacement(IEntity patient,vector position,vector angles,bool unloading=false)
 {
  if(!Replication.IsServer() || !patient)return;
  m_PatientPlacementToken++;
  RplId id=BCMM_BodyBagComponent.Id(patient);
  ApplyPatientPlacement(id,position,angles,m_PatientPlacementToken,unloading);
  Rpc(ApplyPatientPlacement,id,position,angles,m_PatientPlacementToken,unloading);
  int playerId=GetGame().GetPlayerManager().GetPlayerIdFromControlledEntity(patient);
  SCR_PlayerController player=SCR_PlayerController.Cast(GetGame().GetPlayerManager().GetPlayerController(playerId));
  if(player)player.BCMM_SendCasualtyPlacement(BCMM_BodyBagComponent.Id(GetOwner()),id,position,angles,m_PatientPlacementToken,unloading);
 }
 void BCMM_ApplyConfirmedPlacement(RplId id,vector position,vector angles,int token,bool unloading)
 {
  ApplyPatientPlacement(id,position,angles,token,unloading);
 }
 [RplRpc(RplChannel.Reliable,RplRcver.Broadcast)]
 protected void ApplyPatientPlacement(RplId id,vector position,vector angles,int token,bool unloading)
 {
  if(token<=m_LocalPatientPlacementToken) { return; }
  m_LocalPatientPlacementToken=token;
  if(unloading)
  {
   m_ReleasedPatient=id;
   if(m_Patient==id) { m_Patient=RplId.Invalid(); }
  }
  else
  {
   m_ReleasedPatient=RplId.Invalid();
  }
  ChimeraCharacter patient=ChimeraCharacter.Cast(BCMM_BodyBagComponent.Resolve(id));
  if(!patient || !patient.GetCharacterController().IsUnconscious()) { return; }
  if(unloading) RestoreOccupantCollision();
  else SyncOccupantCollision();
  bool nativeOwner=patient.GetRplComponent().IsOwner();
  string fixture;
  if(System.GetCLIParam("bcmmStretcherSettingsMirror",fixture))
  {
   PrintFormat("BCMM_PLACEMENT_APPLY server=%1 owner=%2 token=%3 unload=%4 old=%5 target=%6",Replication.IsServer(),nativeOwner,token,unloading,patient.GetOrigin(),position);
  }
  if(!Replication.IsServer() && !nativeOwner) { return; }
  vector transform[4];
  if(unloading) { patient.GetWorldTransform(transform); }
  else { GetOwner().GetWorldTransform(transform); }
  transform[3]=position;
  m_PlacementPatient=RplId.Invalid();
  if(unloading)
  {
   m_PlacementPatient=id; m_PlacementPosition=position;
   m_PlacementUntil=GetGame().GetWorld().GetWorldTime()+1000;
  }
  patient.Teleport(transform);
  patient.GetCharacterController().SetMovement(0,vector.Zero);
  patient.GetCharacterController().GetInputContext().SetMovement(0,vector.Zero);
  Physics physics=patient.GetPhysics();
  if(physics && physics.IsDynamic())
  {
   physics.SetVelocity(vector.Zero);
   physics.SetAngularVelocity(vector.Zero);
  }
  if (!unloading)
  {
   patient.GetCharacterController().RefreshRagdoll(0);
   BCMM_RecoveryPosition.Apply(patient, 1, true);
   GetGame().GetCallqueue().CallLater(ConfirmSupine,800,false,id,token,4);
  }
  if(System.GetCLIParam("bcmmStretcherSettingsMirror",fixture))
  {
   PrintFormat("BCMM_PLACEMENT_APPLIED server=%1 token=%2 position=%3",Replication.IsServer(),token,patient.GetOrigin());
  }
 }
 protected void ConfirmSupine(RplId patientId,int token,int attempts)
 {
  if (token!=m_LocalPatientPlacementToken || patientId==m_ReleasedPatient) return;
  ChimeraCharacter casualty=ChimeraCharacter.Cast(BCMM_BodyBagComponent.Resolve(patientId));
  if (!casualty || !casualty.GetCharacterController().IsUnconscious() || vector.Distance(casualty.GetOrigin(),GetOwner().GetOrigin())>1.6) return;
  if (!BCMM_RecoveryPosition.OnBack(casualty)) BCMM_RecoveryPosition.Apply(casualty,1);
  if (attempts>1) GetGame().GetCallqueue().CallLater(ConfirmSupine,800,false,patientId,token,attempts-1);
 }
 void BCMM_UpdatePlacement()
 {
  if(m_PlacementPatient==RplId.Invalid()) { return; }
  if(GetGame().GetWorld().GetWorldTime()>=m_PlacementUntil)
  {
   m_PlacementPatient=RplId.Invalid(); return;
  }
  ChimeraCharacter patient=ChimeraCharacter.Cast(BCMM_BodyBagComponent.Resolve(m_PlacementPatient));
  if(!patient || !patient.GetCharacterController().IsUnconscious()) { return; }
  if(!Replication.IsServer() && !patient.GetRplComponent().IsOwner()) { return; }
  vector transform[4];patient.GetWorldTransform(transform);transform[3]=m_PlacementPosition;
  patient.Teleport(transform);
  patient.GetCharacterController().SetMovement(0,vector.Zero);
  patient.GetCharacterController().GetInputContext().SetMovement(0,vector.Zero);
  Physics physics=patient.GetPhysics();
  if(physics && physics.IsDynamic()) { physics.SetVelocity(vector.Zero);physics.SetAngularVelocity(vector.Zero); }
 }
 protected bool Collect(IEntity entity)
 {
  if (!CanPlace(m_SearchActor, entity)) return true;
  float distance = vector.Distance(m_SearchActor.GetOrigin(), entity.GetOrigin());
  if (distance < m_NearestDistance) { m_NearestDistance = distance; m_Nearest = entity; }
  return true;
 }
 protected bool ClearSpace(vector centre, IEntity patient)
 {
  // Test the full casualty footprint, not just the root point, against walls/ceilings.
  vector matrix[4]; GetOwner().GetWorldTransform(matrix);
  for (int i = -1; i <= 1; i++)
  {
   TraceSphere trace = new TraceSphere(); trace.Radius = 0.18;
   vector sideways = matrix[0] * (i * 0.16);
   trace.Start = centre + sideways - matrix[2] * 0.85 + "0 0.28 0";
   trace.End = centre + sideways + matrix[2] * 0.85 + "0 0.28 0";
   trace.Flags = TraceFlags.WORLD | TraceFlags.ENTS; trace.LayerMask = EPhysicsLayerPresets.Projectile;
   array<IEntity> exclusions = {GetOwner(), patient};
   trace.ExcludeArray = exclusions;
   if (GetOwner().GetWorld().TraceMove(trace) < 0.99) return false;
  }
  return true;
 }
 bool Place(IEntity actor, IEntity patient)
 {
  if (!Replication.IsServer() || !CanPlace(actor, patient)) return false;
  vector matrix[4]; GetOwner().GetWorldTransform(matrix);
  vector position = matrix[3] + matrix[1] * PATIENT_HEIGHT;
  if (!ClearSpace(position, patient)) return false;
  m_Patient = BCMM_BodyBagComponent.Id(patient);
  if (m_Patient == RplId.Invalid()) return false;
  SCR_CharacterDamageManagerComponent medical=SCR_CharacterDamageManagerComponent.Cast(patient.FindComponent(SCR_CharacterDamageManagerComponent));
  if (medical) medical.BCMM_GetPatient().InRecoveryPosition=false;
  // Native ragdoll replication can briefly report the pre-placement root.
  m_PlacementSettleUntil = GetGame().GetWorld().GetWorldTime() + 1000;
  m_NextSupineRepair = GetGame().GetWorld().GetWorldTime() + 5000;
  CommitPatientPlacement(patient,position,GetOwner().GetAngles());
  Replication.BumpMe(); return true;
 }
 bool Remove(IEntity actor)
 {
  if (!Replication.IsServer() || !ActorCanUse(actor)) return false;
  IEntity patient = Patient(); if (!patient || BCMM_SplintTreatment.IsBusy(actor, patient)) return false;
  vector matrix[4]; GetOwner().GetWorldTransform(matrix);
  for (int side = -1; side <= 1; side += 2)
  {
   vector position = matrix[3] + matrix[0] * (side * 1.5);
   TraceParam floor = new TraceParam(); floor.Start = position + "0 0.8 0"; floor.End = position - "0 0.6 0";
   floor.Flags = TraceFlags.WORLD | TraceFlags.ENTS; floor.LayerMask = EPhysicsLayerPresets.Projectile;
   array<IEntity> exclusions = {GetOwner(), actor, patient};
   floor.ExcludeArray = exclusions;
   float hit = GetOwner().GetWorld().TraceMove(floor);
   if (hit >= 1) continue;
   position = floor.Start + (floor.End - floor.Start) * hit + "0 0.08 0";
   if (!ClearSpace(position, patient)) continue;
   TraceSphere path = new TraceSphere(); path.Radius = 0.2;
   path.Start = patient.GetOrigin() + "0 0.35 0"; path.End = position + "0 0.35 0";
   path.Flags = TraceFlags.WORLD | TraceFlags.ENTS; path.LayerMask = EPhysicsLayerPresets.Projectile;
   path.ExcludeArray = exclusions;
   float pathHit=GetOwner().GetWorld().TraceMove(path);
   if (pathHit < 0.99) continue;
   CommitPatientPlacement(patient,position,patient.GetAngles(),true); m_Patient = RplId.Invalid(); Replication.BumpMe(); return true;
  }
  return false;
 }
}
modded class SCR_PlayerController
{
 void BCMM_SendCasualtyPlacement(RplId stretcher,RplId patient,vector position,vector angles,int token,bool unloading)
 {
  if(Replication.IsServer())Rpc(BCMM_CasualtyPlacementOwner,stretcher,patient,position,angles,token,unloading);
 }
 [RplRpc(RplChannel.Reliable,RplRcver.Owner)]
 protected void BCMM_CasualtyPlacementOwner(RplId stretcher,RplId patient,vector position,vector angles,int token,bool unloading)
 {
  IEntity entity=BCMM_BodyBagComponent.Resolve(stretcher);if(!entity)return;
  BCMM_StretcherComponent component=BCMM_StretcherComponent.Cast(entity.FindComponent(BCMM_StretcherComponent));
  if(component)component.BCMM_ApplyConfirmedPlacement(patient,position,angles,token,unloading);
 }

 void BCMM_RequestStretcher(IEntity stretcher, IEntity patient, bool unloading)
 {
  if (GetGame().GetPlayerController() == this)
   Rpc(BCMM_StretcherRequest, BCMM_BodyBagComponent.Id(stretcher), BCMM_BodyBagComponent.Id(patient), unloading);
 }
 [RplRpc(RplChannel.Reliable, RplRcver.Server)]
 protected void BCMM_StretcherRequest(RplId stretcherId, RplId patientId, bool unloading)
 {
  IEntity stretcher = BCMM_BodyBagComponent.Resolve(stretcherId); if (!stretcher) return;
  BCMM_StretcherComponent component = BCMM_StretcherComponent.Cast(stretcher.FindComponent(BCMM_StretcherComponent));
  if (!component) return;
  bool success;
  if (unloading) success = component.Remove(GetControlledEntity());
  else success = component.Place(GetControlledEntity(), BCMM_BodyBagComponent.Resolve(patientId));
  if (!success) BCMM_BandageFeedback.Send(this, "Stretcher unavailable: check casualty, range, occupancy and clear space.");
 }
}
class BCMM_PlaceOnStretcherAction : ScriptedUserAction
{
 override bool CanBeShownScript(IEntity user)
 {
  BCMM_StretcherComponent component = BCMM_StretcherComponent.Cast(GetOwner().FindComponent(BCMM_StretcherComponent));
  return component && !component.Patient();
 }
 override bool CanBePerformedScript(IEntity user)
 {
  BCMM_StretcherComponent component = BCMM_StretcherComponent.Cast(GetOwner().FindComponent(BCMM_StretcherComponent));
  return component && component.FindCasualty(user);
 }
 override void PerformAction(IEntity pOwnerEntity, IEntity pUserEntity)
 {
  BCMM_StretcherComponent component = BCMM_StretcherComponent.Cast(pOwnerEntity.FindComponent(BCMM_StretcherComponent));
  SCR_PlayerController player = SCR_PlayerController.Cast(GetGame().GetPlayerController());
  if (component && player) player.BCMM_RequestStretcher(pOwnerEntity, component.FindCasualty(pUserEntity), false);
 }
 override bool HasLocalEffectOnlyScript() { return true; }
}
class BCMM_RemoveFromStretcherAction : BCMM_PlaceOnStretcherAction
{
 override bool CanBeShownScript(IEntity user)
 {
  BCMM_StretcherComponent component = BCMM_StretcherComponent.Cast(GetOwner().FindComponent(BCMM_StretcherComponent));
  return component && component.Patient();
 }
 override bool CanBePerformedScript(IEntity user)
 {
  BCMM_StretcherComponent component = BCMM_StretcherComponent.Cast(GetOwner().FindComponent(BCMM_StretcherComponent));
  return component && component.Patient() && component.ActorCanUse(user);
 }
 override void PerformAction(IEntity pOwnerEntity, IEntity pUserEntity)
 {
  SCR_PlayerController player = SCR_PlayerController.Cast(GetGame().GetPlayerController());
  if (player) player.BCMM_RequestStretcher(pOwnerEntity, null, true);
 }
}

class BCMM_RecoveryPosition
{
 static float ChestUp(IEntity patient)
 {
  if (!patient) return -1;
  Animation bones=patient.GetAnimation();
  if (!bones) return -1;
  vector left[4],right[4],hips[4],world[4];
  if (!bones.GetBoneMatrix(bones.GetBoneIndex("LeftArm"),left) || !bones.GetBoneMatrix(bones.GetBoneIndex("RightArm"),right) || !bones.GetBoneMatrix(bones.GetBoneIndex("Hips"),hips)) return -1;
  vector normal=BCMM_GripMath.Unit(BCMM_GripMath.Cross(right[3]-left[3],(right[3]+left[3])*0.5-hips[3]));
  patient.GetWorldTransform(world);
  vector facing=world[0]*normal[0]+world[1]*normal[1]+world[2]*normal[2];
  return facing[1];
 }
 static bool OnBack(IEntity patient)
 {
  ChimeraCharacter casualty=ChimeraCharacter.Cast(patient);
  return casualty && casualty.GetCharacterController().IsUnconscious() && ChestUp(patient)>0.9;
 }
 static void Apply(ChimeraCharacter patient, int pose, bool reset=false)
 {
  if (!patient || !patient.GetCharacterController().IsUnconscious()) return;
  CharacterCommandHandlerComponent handler = patient.GetAnimationComponent().GetCommandHandler();
  if (!handler) return;
  CharacterCommandUnconscious command = handler.GetCommandModifier_Unconscious();
  if (!command) return;
  if (reset)
  {
   SCR_CharacterDamageManagerComponent medical=SCR_CharacterDamageManagerComponent.Cast(patient.FindComponent(SCR_CharacterDamageManagerComponent));
   if(medical)medical.BCMM_QueuePositionCommand(pose);
   return;
  }
  command.StartCommandUnconscious(pose);
  CharacterAnimationComponent animation=patient.GetAnimationComponent();
  animation.SetVariableInt(animation.BindVariableInt("UnconsciousPose"),pose);
 }
}
modded class SCR_CharacterDamageManagerComponent
{
 protected int m_BCMMPoseCommandGeneration;
 void BCMM_QueuePositionCommand(int pose)
 {
  ChimeraCharacter character=ChimeraCharacter.Cast(GetOwner());
  if(!character)return;
  CharacterCommandUnconscious command=character.GetAnimationComponent().GetCommandHandler().GetCommandModifier_Unconscious();
  if(!command)return;
  command.StartCommandUnconscious(-2);
  int generation=++m_BCMMPoseCommandGeneration;
  GetGame().GetCallqueue().CallLater(BCMM_CommitPositionCommand,100,false,generation,pose);
 }
 protected void BCMM_CommitPositionCommand(int generation,int pose)
 {
  if(generation!=m_BCMMPoseCommandGeneration)return;
  ChimeraCharacter character=ChimeraCharacter.Cast(GetOwner());
  if(!character || character.IsInVehicle() || BCMM_LivingTransport.ForParticipant(character))return;
  BCMM_RecoveryPosition.Apply(character,pose,false);
 }
 void BCMM_PositionCasualty(int pose)
 {
  if (!Replication.IsServer()) return;
  BCMM_GetPatient().InRecoveryPosition=pose!=1;
  BCMM_ApplyPosition(pose);
  Rpc(BCMM_ApplyPosition, pose);
 }
 [RplRpc(RplChannel.Reliable, RplRcver.Broadcast)]
 protected void BCMM_ApplyPosition(int pose)
 {
  int generation=++m_BCMMPositionGeneration;
  BCMM_RecoveryPosition.Apply(ChimeraCharacter.Cast(GetOwner()),pose,true);
  GetGame().GetCallqueue().CallLater(BCMM_VerifyPosition,750,false,generation,pose,4);
 }
 protected int m_BCMMPositionGeneration;
 protected void BCMM_VerifyPosition(int generation,int pose,int remaining)
 {
  ChimeraCharacter patient=ChimeraCharacter.Cast(GetOwner());
  if(generation!=m_BCMMPositionGeneration || !patient || !patient.GetCharacterController().IsUnconscious() || patient.IsInVehicle() || BCMM_LivingTransport.ForParticipant(patient)) return;
  if(BCMM_StretcherComponent.OnAnotherStretcher(patient)) return;
  float up=BCMM_RecoveryPosition.ChestUp(patient);
  if ((pose==1 && up<=0.9) || (pose!=1 && up>0.8)) BCMM_RecoveryPosition.Apply(patient,pose,true);
  if(remaining>1) GetGame().GetCallqueue().CallLater(BCMM_VerifyPosition,750,false,generation,pose,remaining-1);
 }
}
modded class SCR_PlayerController
{
 void BCMM_RequestPosition(IEntity target, int pose) { if (target) Rpc(BCMM_PositionRequest, BCMM_BodyBagComponent.Id(target), pose); }
 [RplRpc(RplChannel.Reliable, RplRcver.Server)]
 protected void BCMM_PositionRequest(RplId id, int pose)
 {
  if (pose != 1 && pose != 4 && pose != 5) return;
  ChimeraCharacter patient = ChimeraCharacter.Cast(BCMM_BodyBagComponent.Resolve(id));
  IEntity actor = GetControlledEntity();
  if (!patient || !patient.GetCharacterController().IsUnconscious() || !BCMM_TreatmentAccess.CanReach(actor, patient)) return;
  if (BCMM_SplintTreatment.IsBusy(actor, patient) || BCMM_StretcherComponent.OnAnotherStretcher(patient)) return;
  SCR_CharacterDamageManagerComponent medical = SCR_CharacterDamageManagerComponent.Cast(patient.FindComponent(SCR_CharacterDamageManagerComponent));
  if (medical) medical.BCMM_PositionCasualty(pose);
 }
}

class BCMM_DeployStretcherAction : ScriptedUserAction
{
 protected bool m_Deployed;
 override bool CanBePerformedScript(IEntity user)
 {
  ChimeraCharacter medic = ChimeraCharacter.Cast(user);
  if (!medic || !medic.GetCharacterController()) return false;
  if (!BCMM_MedicRole.Allows(medic, "medicOnlySurgery")) { SetCannotPerformReason("This action requires a medic."); return false; }
  InventoryItemComponent kit = InventoryItemComponent.Cast(GetOwner().FindComponent(InventoryItemComponent));
  if (m_Deployed || !kit) return false;
  if (kit.GetParentSlot() || GetOwner().GetParent()) { SetCannotPerformReason("Drop the portable stretcher on the ground first."); return false; }
  if (medic.IsInVehicle()) { SetCannotPerformReason("Exit the vehicle to deploy the stretcher."); return false; }
  return !medic.GetCharacterController().IsUnconscious() && medic.GetCharacterController().GetLifeState() == ECharacterLifeState.ALIVE && vector.Distance(user.GetOrigin(), GetOwner().GetOrigin()) <= 2;
 }
 override void PerformAction(IEntity pOwnerEntity, IEntity pUserEntity)
 {
  IEntity owner = pOwnerEntity; IEntity user = pUserEntity;
  if (!Replication.IsServer() || owner != GetOwner() || !CanBePerformedScript(user)) return;
  EntitySpawnParams placement = new EntitySpawnParams();
  placement.TransformMode = ETransformMode.WORLD;
  Math3D.AnglesToMatrix(Vector(user.GetYawPitchRoll()[0], 0, 0), placement.Transform);
  TraceParam ground = new TraceParam();
  ground.Start = owner.GetOrigin() + "0 0.5 0"; ground.End = ground.Start - "0 1.5 0";
  ground.Flags = TraceFlags.WORLD | TraceFlags.ENTS; ground.LayerMask = EPhysicsLayerPresets.Projectile;
  array<IEntity> ignored = {owner, user}; ground.ExcludeArray = ignored;
  float hit = owner.GetWorld().TraceMove(ground);
  if (hit >= 1 || ground.TraceNorm[1] < 0.8) return;
  vector normal = ground.TraceNorm.Normalized();
  placement.Transform[0] = BCMM_GripMath.Cross(normal, placement.Transform[2]).Normalized();
  placement.Transform[1] = normal;
  placement.Transform[2] = BCMM_GripMath.Cross(placement.Transform[0], normal);
  placement.Transform[3] = vector.Lerp(ground.Start, ground.End, hit);
  IEntity stretcher = GetGame().SpawnEntityPrefab(Resource.Load("{6AB4B3F3FD216011}Prefabs/Items/BCMM_FieldSurgeryStation.et"), owner.GetWorld(), placement);
  if (stretcher) { m_Deployed = true; RplComponent.DeleteRplEntity(owner, false); }
 }
}
