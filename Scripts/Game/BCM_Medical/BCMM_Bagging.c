// Original BCM body-bag item marker and sealed remains.
[ComponentEditorProps(category: "GameScripted/BCM Medical")]
class BCMM_EmptyBagComponentClass : ScriptComponentClass {}
class BCMM_EmptyBagComponent : ScriptComponent {}
enum BCMM_BaggingPhase { WAITING, CONSUME, COMMITTING, FINISHED }
class BCMM_BaggingOperation : ScriptedInventoryOperationCallback
{
 protected static ref array<ref BCMM_BaggingOperation> s_Active = {};
 protected IEntity m_Actor;
 protected IEntity m_Corpse;
 protected IEntity m_Empty;
 protected int m_PlayerId;
 protected PlayerController m_PlayerController;
 protected IEntity m_Bag;
 protected SCR_InventoryStorageManagerComponent m_ActorInventory;
 protected BCMM_BodyBagComponent m_Identity;
 protected BCMM_BaggingPhase m_Phase;
 protected bool m_RequiresHold;
 protected float m_HoldDeadline;
 protected float m_HoldDuration;
 static bool IsBusy(IEntity corpse)
 {
  foreach (BCMM_BaggingOperation operation : s_Active)
   if (operation.m_Corpse == corpse && operation.m_Phase != BCMM_BaggingPhase.FINISHED) return true;
  return false;
 }
 static float Setting(string key)
 {
  SCR_BaseGameMode mode = SCR_BaseGameMode.Cast(GetGame().GetGameMode());
  if (mode) return mode.BCMM_ReadSetting(key);
  BCMM_Settings defaults = new BCMM_Settings();
  return defaults.Get(key);
 }
 static IEntity FindEmpty(IEntity actor)
 {
  if (!actor) return null;
  SCR_InventoryStorageManagerComponent inventory = SCR_InventoryStorageManagerComponent.Cast(actor.FindComponent(SCR_InventoryStorageManagerComponent));
  if (!inventory) return null;
  array<IEntity> items = {};
  inventory.GetItems(items, EStoragePurpose.PURPOSE_ANY);
  foreach (IEntity item : items)
   if (item && item.FindComponent(BCMM_EmptyBagComponent)) return item;
  return null;
 }
 static bool CanBegin(IEntity actor, IEntity corpse, bool checkBusy = true)
 {
  if (!actor || !corpse || actor == corpse || (checkBusy && IsBusy(corpse))) return false;
  ChimeraCharacter user = ChimeraCharacter.Cast(actor);
  ChimeraCharacter dead = ChimeraCharacter.Cast(corpse);
  if (!user || !dead || !user.GetCharacterController() || !dead.GetCharacterController()) return false;
  if (user.GetCharacterController().GetLifeState() != ECharacterLifeState.ALIVE || user.GetCharacterController().IsUnconscious() || SCR_CompartmentAccessComponent.GetVehicleIn(user)) return false;
  if (dead.GetCharacterController().GetLifeState() != ECharacterLifeState.DEAD || SCR_CompartmentAccessComponent.GetVehicleIn(dead) || corpse.GetParent()) return false;
  IEntity folded = FindEmpty(actor);
  if (!folded || vector.Distance(actor.GetOrigin(), corpse.GetOrigin()) > Setting("baggingRangeMetres")) return false;
  if (checkBusy)
   foreach (BCMM_BaggingOperation operation : s_Active)
    if (operation.m_Actor == actor || operation.m_Empty == folded) return false;
  return true;
 }
 static bool Begin(IEntity actor, IEntity corpse, bool requireHold = false)
 {
  if (!Replication.IsServer() || !CanBegin(actor, corpse)) return false;
  BCMM_BaggingOperation operation = new BCMM_BaggingOperation();
  operation.m_Actor = actor;
  operation.m_Corpse = corpse;
  operation.m_Empty = FindEmpty(actor);
  operation.m_RequiresHold = requireHold;
  operation.m_HoldDuration = Setting("baggingDurationSeconds");
  operation.m_HoldDeadline = GetGame().GetWorld().GetWorldTime() * 0.001 + operation.m_HoldDuration;
  operation.m_PlayerId = GetGame().GetPlayerManager().GetPlayerIdFromControlledEntity(actor);
  if (operation.m_PlayerId > 0)
  {
   operation.m_PlayerController = GetGame().GetPlayerManager().GetPlayerController(operation.m_PlayerId);
   if (!operation.m_PlayerController || operation.m_PlayerController.GetControlledEntity() != actor) return false;
  }
  operation.m_ActorInventory = SCR_InventoryStorageManagerComponent.Cast(actor.FindComponent(SCR_InventoryStorageManagerComponent));
  if (!operation.m_ActorInventory) return false;
  s_Active.Insert(operation);
  BCMM_RemainsProtection.ObserveCorpse(corpse);
  SCR_GarbageSystem garbage = SCR_GarbageSystem.GetByEntityWorld(corpse);
  if (garbage) garbage.UpdateBlacklist(corpse, true);
  if (requireHold) GetGame().GetCallqueue().CallLater(operation.CheckHold, 100);
  else GetGame().GetCallqueue().CallLater(operation.CreateBag, operation.m_HoldDuration * 1000);
  return true;
 }
 protected void CheckHold()
 {
  if (m_Phase != BCMM_BaggingPhase.WAITING) return;
  if (!StillValid() || GetGame().GetWorld().GetWorldTime() * 0.001 > m_HoldDeadline + 5) { Release(); return; }
  GetGame().GetCallqueue().CallLater(CheckHold, 100);
 }
 static void HoldResponse(IEntity actor, IEntity corpse, bool complete)
 {
  if (!Replication.IsServer()) return;
  foreach (BCMM_BaggingOperation operation : s_Active)
  {
   if (operation.m_Actor != actor || operation.m_Corpse != corpse || !operation.m_RequiresHold || operation.m_Phase != BCMM_BaggingPhase.WAITING) continue;
   if (!complete) { operation.Release(); return; }
   // The native fill circle is presentation. Authority owns the elapsed time.
   if (GetGame().GetWorld().GetWorldTime() * 0.001 < operation.m_HoldDeadline - 0.1 || !operation.StillValid()) { operation.Release(); return; }
   operation.CreateBag();
   return;
  }
 }
 protected bool StillValid()
 {
  if (!m_Actor || !m_Corpse || !m_Empty || !m_ActorInventory || !m_ActorInventory.Contains(m_Empty)) return false;
  // Bind delayed work to the original connection and controlled character.
  // A disconnect or possession change must not let the abandoned body finish it.
  PlayerManager players = GetGame().GetPlayerManager();
  if (m_PlayerId > 0)
  {
   if (!m_PlayerController || players.GetPlayerController(m_PlayerId) != m_PlayerController || m_PlayerController.GetControlledEntity() != m_Actor) return false;
  }
  else if (players.GetPlayerIdFromControlledEntity(m_Actor) > 0) return false;
  ChimeraCharacter user = ChimeraCharacter.Cast(m_Actor);
  ChimeraCharacter dead = ChimeraCharacter.Cast(m_Corpse);
  return user && dead && user.GetCharacterController().GetLifeState() == ECharacterLifeState.ALIVE && !user.GetCharacterController().IsUnconscious() && !SCR_CompartmentAccessComponent.GetVehicleIn(user) && dead.GetCharacterController().GetLifeState() == ECharacterLifeState.DEAD && !SCR_CompartmentAccessComponent.GetVehicleIn(dead) && !m_Corpse.GetParent() && vector.Distance(m_Actor.GetOrigin(), m_Corpse.GetOrigin()) <= Setting("baggingRangeMetres");
 }
 protected void CreateBag()
 {
  if (!StillValid())
  {
   Print("BCMM bagging cancelled: casualty, performer, kit or range changed before completion");
   Release();
   return;
  }
  EntitySpawnParams spawn = new EntitySpawnParams();
  spawn.TransformMode = ETransformMode.WORLD;
  Math3D.AnglesToMatrix(Vector(m_Corpse.GetYawPitchRoll()[0], 0, 0), spawn.Transform);
  spawn.Transform[3] = m_Corpse.GetOrigin() + "0 0.15 0";
  m_Bag = GetGame().SpawnEntityPrefab(Resource.Load("{6AB4B3F3FD216001}Prefabs/BodyBags/BCMM_FilledBodyBag.et"), GetGame().GetWorld(), spawn);
  if (!m_Bag) { Release(); return; }
  m_Identity = BCMM_BodyBagComponent.Cast(m_Bag.FindComponent(BCMM_BodyBagComponent));
  if (!m_Identity) { SCR_EntityHelper.DeleteEntityAndChildren(m_Bag); Release(); return; }
  m_Identity.SetReady(false);
  SCR_CharacterDamageManagerComponent medical = SCR_CharacterDamageManagerComponent.Cast(m_Corpse.FindComponent(SCR_CharacterDamageManagerComponent));
  string name;
  if (medical) name = medical.BCMM_DeceasedName();
  if (name.IsEmpty())
  {
   CharacterIdentityComponent identity = CharacterIdentityComponent.Cast(m_Corpse.FindComponent(CharacterIdentityComponent));
   if (identity && identity.GetIdentity()) name = identity.GetIdentity().GetFullName();
  }
  if (name.IsEmpty()) name = "Unknown casualty";
  m_Identity.SetDeceasedName(name);
  m_Phase = BCMM_BaggingPhase.CONSUME;
  if (!m_ActorInventory.TryDeleteItem(m_Empty, this) && m_Phase == BCMM_BaggingPhase.CONSUME) CancelBag();
 }
 override protected void OnComplete()
 {
  if (m_Phase != BCMM_BaggingPhase.CONSUME) return;
  m_Phase = BCMM_BaggingPhase.COMMITTING;
  GetGame().GetCallqueue().CallLater(Commit, 1);
 }
 // Delete only this casualty's current inventory and recorded loose death
 // drops. Equipment already picked up by another character is left alone.
 protected void DeleteEquipment()
 {
  if (!m_Corpse) return;
  array<IEntity> items = {};
  SCR_InventoryStorageManagerComponent inventory = SCR_InventoryStorageManagerComponent.Cast(m_Corpse.FindComponent(SCR_InventoryStorageManagerComponent));
  if (inventory) inventory.GetItems(items, EStoragePurpose.PURPOSE_ANY);
  SCR_CharacterDamageManagerComponent medical = SCR_CharacterDamageManagerComponent.Cast(m_Corpse.FindComponent(SCR_CharacterDamageManagerComponent));
  array<IEntity> recorded = {};
  if (medical) medical.BCMM_CopyDeathEquipment(recorded);
  foreach (IEntity dropped : recorded)
  {
   if (!dropped || items.Contains(dropped)) continue;
   InventoryItemComponent item = InventoryItemComponent.Cast(dropped.FindComponent(InventoryItemComponent));
   if (item && !item.GetParentSlot() && !dropped.GetParent() && medical.BCMM_WithinRecoveryRange(dropped)) items.Insert(dropped);
  }
  foreach (IEntity equipment : items)
   if (equipment && !equipment.IsDeleted()) SCR_EntityHelper.DeleteEntityAndChildren(equipment);
 }
 protected void Commit()
 {
  if (m_Phase != BCMM_BaggingPhase.COMMITTING) return;
  // Consume the folded bag before permanently disposing of the casualty.
  if (!m_Corpse || !m_Bag || !m_Identity) { CancelBag(); return; }
  SCR_BaseGameMode mode=SCR_BaseGameMode.Cast(GetGame().GetGameMode());
  if(mode && !mode.BCMM_TransferRemains(m_Corpse,m_Bag))
  {
   Print("BCMM bagging retained original remains: death record transfer failed",LogLevel.ERROR);
   CancelBag();
   return;
  }
  DeleteEquipment();
  if (m_Identity) m_Identity.SetReady(true);
  // Remove equipped clothing, attachments and all remaining children too.
  if (m_Corpse) SCR_EntityHelper.DeleteEntityAndChildren(m_Corpse);
  // A newly spawned root rigid body can remain asleep at the ragdoll's
  // elevated pivot. Wake it only after the corpse has been removed.
  if (m_Bag && m_Bag.GetPhysics())
  {
   TraceParam floor = new TraceParam();
   floor.Start = m_Bag.GetOrigin() + "0 1 0"; floor.End = floor.Start - "0 4 0";
   floor.Flags = TraceFlags.WORLD | TraceFlags.ENTS; floor.LayerMask = EPhysicsLayerPresets.Projectile;
   array<IEntity> ignore = {};
   BCMM_NativeBagDrag.ExcludeHierarchy(m_Bag, ignore);
   BCMM_NativeBagDrag.ExcludeHierarchy(m_Actor, ignore);
   floor.ExcludeArray = ignore;
   float hit = m_Bag.GetWorld().TraceMove(floor);
   if (hit < 1 && floor.TraceNorm[1] > 0.3)
   {
    vector frame[4]; m_Bag.GetWorldTransform(frame);
    vector normal = floor.TraceNorm.Normalized();
    vector right = BCMM_GripMath.Cross(normal, frame[2]).Normalized();
    vector minimum, maximum; m_Bag.GetBounds(minimum, maximum);
    frame[0] = right; frame[1] = normal; frame[2] = BCMM_GripMath.Cross(right, normal);
    frame[3] = vector.Lerp(floor.Start, floor.End, hit) + normal * (0.02 - minimum[1]);
    m_Bag.SetWorldTransform(frame);
    m_Bag.GetPhysics().SetAngularVelocity(vector.Zero);
   }
   if (hit < 1 && floor.TraceNorm[1] > 0.3)
   {
    m_Bag.GetPhysics().SetVelocity(vector.Zero);
    m_Bag.GetPhysics().SetActive(ActiveState.INACTIVE);
   }
   else m_Bag.GetPhysics().SetActive(ActiveState.ACTIVE);
  }
  Print("BCMM bagging corpse removal complete");
  Release();
 }
 override protected void OnFailed()
 {
  if (m_Phase == BCMM_BaggingPhase.CONSUME) CancelBag();
 }
 protected void CancelBag()
 {
  if (m_Phase == BCMM_BaggingPhase.FINISHED) return;
  if (m_Bag) SCR_EntityHelper.DeleteEntityAndChildren(m_Bag);
  Release();
 }
 protected void Release()
 {
  if (m_Phase == BCMM_BaggingPhase.FINISHED) return;
  m_Phase = BCMM_BaggingPhase.FINISHED;
  if (m_Corpse)
  {
   SCR_GarbageSystem garbage = SCR_GarbageSystem.GetByEntityWorld(m_Corpse);
   if (garbage && !BCMM_RemainsProtection.ShouldProtect(m_Corpse)) garbage.UpdateBlacklist(m_Corpse, false);
  }
  s_Active.RemoveItem(this);
 }
}
modded class SCR_PlayerController
{
 void BCMM_RequestBagging(IEntity corpse, int phase = 0)
 {
  if (GetGame().GetPlayerController() == this && corpse) Rpc(BCMM_BaggingRequest, BCMM_BodyBagComponent.Id(corpse), phase);
 }
 [RplRpc(RplChannel.Reliable, RplRcver.Server)]
 protected void BCMM_BaggingRequest(RplId corpse, int phase)
 {
  IEntity target = BCMM_BodyBagComponent.Resolve(corpse);
  if (phase == 0) BCMM_BaggingOperation.Begin(GetControlledEntity(), target, true);
  else if (phase == 1 || phase == 2) BCMM_BaggingOperation.HoldResponse(GetControlledEntity(), target, phase == 1);
 }
}
class BCMM_BagCorpseAction : ScriptedUserAction
{
 protected IEntity m_HoldingActor;
 protected float m_HoldSeconds = 12;
 override bool CanBeShownScript(IEntity user) { return BCMM_BaggingOperation.CanBegin(user, GetOwner(), m_HoldingActor != user); }
 override void OnActionStart(IEntity pUserEntity)
 {
  m_HoldingActor = pUserEntity;
  m_HoldSeconds = Math.Max(1, BCMM_BaggingOperation.Setting("baggingDurationSeconds"));
  SCR_PlayerController player = SCR_PlayerController.Cast(GetGame().GetPlayerController());
  if (player && player.GetControlledEntity() == pUserEntity) player.BCMM_RequestBagging(GetOwner());
 }
 override float GetActionProgressScript(float fProgress, float timeSlice) { return fProgress + timeSlice * GetActionDuration() / m_HoldSeconds; }
 override void OnActionCanceled(IEntity pOwnerEntity, IEntity pUserEntity)
 {
  m_HoldingActor = null;
  SCR_PlayerController player = SCR_PlayerController.Cast(GetGame().GetPlayerController());
  if (player && player.GetControlledEntity() == pUserEntity) player.BCMM_RequestBagging(pOwnerEntity, 2);
 }
 override void PerformAction(IEntity pOwnerEntity, IEntity pUserEntity)
 {
  SCR_PlayerController player = SCR_PlayerController.Cast(GetGame().GetPlayerController());
  m_HoldingActor = null;
  if (player) player.BCMM_RequestBagging(pOwnerEntity, 1);
 }
 override bool HasLocalEffectOnlyScript() { return true; }
}
