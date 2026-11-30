// Selected-region native bandaging: the engine owns equip, animation, effect and consumption.
class BCMM_Bandaging
{
 static IEntity FindBandage(IEntity actor, bool tourniquet = false)
 {
  if (!actor) return null;
  InventoryStorageManagerComponent inventory = InventoryStorageManagerComponent.Cast(actor.FindComponent(InventoryStorageManagerComponent));
  if (!inventory) return null;
  array<IEntity> items = {};
  inventory.GetItems(items, EStoragePurpose.PURPOSE_ANY);
  foreach (IEntity item : items)
  {
   if (!item || BCMM_SplintTreatment.IsReservedSupply(item)) continue;
   SCR_ConsumableItemComponent consumable = SCR_ConsumableItemComponent.Cast(item.FindComponent(SCR_ConsumableItemComponent));
   if (!consumable) continue;
   if (tourniquet && SCR_ConsumableTourniquet.Cast(consumable.GetConsumableEffect())) return item;
   if (!tourniquet && SCR_ConsumableBandage.Cast(consumable.GetConsumableEffect())) return item;
  }
  return null;
 }
 static bool HasOpenWound(SCR_CharacterDamageManagerComponent medical, int region)
 {
  if (!medical || region<0 || region>6) return false;
  if (medical.GetGroupDamageOverTime(BCMM_ClinicalChecks.NativeGroup(region), EDamageType.BLEEDING)>0) return true;
  BCMM_Patient patient=medical.BCMM_GetPatient();
  for (int i=0;i<patient.WoundCount();i++)
  {
   BCMM_Wound wound=patient.WoundAt(i);
   if (wound && wound.BodyZone==region && !wound.Sutured && !wound.Bandaged && wound.UncontrolledFlowMlPerSecond>0) return true;
  }
  return false;
 }
 static bool CanBegin(IEntity actor, IEntity target, int region, bool tourniquet = false)
 {
  if (region < 0 || region > 6 || !BCMM_TreatmentAccess.CanReach(actor, target)) return false;
  ChimeraCharacter user = ChimeraCharacter.Cast(actor);
  if (user.GetCharacterController().IsUsingItem() || BCMM_SplintTreatment.IsBusy(actor, target)) return false;
  SCR_CharacterDamageManagerComponent medical = SCR_CharacterDamageManagerComponent.Cast(target.FindComponent(SCR_CharacterDamageManagerComponent));
  if (!medical || medical.IsDestroyed()) return false;
  if (tourniquet)
  {
   if (region < BCMM_BodyRegion.LEFT_ARM || medical.GetGroupTourniquetted(BCMM_ClinicalChecks.NativeGroup(region))) return false;
   if (Replication.IsServer()) return medical.GetGroupDamageOverTime(BCMM_ClinicalChecks.NativeGroup(region), EDamageType.BLEEDING) > 0;
  }
  if (!Replication.IsServer()) return true;
  return HasOpenWound(medical, region);
 }
 static bool Animate(IEntity actor, IEntity target, IEntity item, int region, bool tourniquet = false)
 {
  return BCMM_BandageAnimationSession.Begin(actor, target, item, region, tourniquet);
 }
 static bool UseEquipped(IEntity actor, IEntity target, IEntity item, int region, bool tourniquet = false)
 {
  if (!CanBegin(actor, target, region, tourniquet) || !item) { Print("BCMM_NATIVE_BANDAGE refused eligibility"); return false; }
  InventoryStorageManagerComponent inventory = InventoryStorageManagerComponent.Cast(actor.FindComponent(InventoryStorageManagerComponent));
  bool held = ChimeraCharacter.Cast(actor).GetCharacterController().GetAttachedGadgetAtLeftHandSlot() == item;
  if (!inventory || (!inventory.Contains(item) && !held)) { Print("BCMM_NATIVE_BANDAGE refused ownership"); return false; }
  SCR_ConsumableItemComponent consumable = SCR_ConsumableItemComponent.Cast(item.FindComponent(SCR_ConsumableItemComponent));
  if (!consumable) return false;
  SCR_ConsumableEffectHealthItems effect = SCR_ConsumableEffectHealthItems.Cast(consumable.GetConsumableEffect());
  if (tourniquet && !SCR_ConsumableTourniquet.Cast(effect)) return false;
  if (!tourniquet && !SCR_ConsumableBandage.Cast(effect)) return false;
  if (!effect) return false;
  consumable.SetTargetCharacter(target);
  ItemUseParameters params = effect.GetAnimationParameters(item, target, BCMM_ClinicalChecks.NativeGroup(region));
  if (!params) { Print("BCMM_NATIVE_BANDAGE missing region animation parameters"); return false; }
  if (actor != target)
  {
   params.SetCommandID(effect.GetApplyToOtherAnimCmnd(actor));
   if (ChimeraCharacter.Cast(target).GetCharacterController().IsUnconscious()) params.SetCommandID(effect.GetReviveAnimCmnd(actor));
  }
  params.SetAllowMovementDuringAction(false);
  params.SetMaxAnimLength(BCMM_MedicRole.Duration(actor, BCMM_TreatmentAccess.Setting("bandageApplicationSeconds"), target));
  return effect.ActivateEffect(target, actor, item, params);
 }
}
class BCMM_BandageAnimationSession
{
 protected static ref array<ref BCMM_BandageAnimationSession> s_Active = {};
 static void Reset()
 {
  foreach (BCMM_BandageAnimationSession session : s_Active) session.Actor = null;
  s_Active.Clear();
 }
 IEntity Actor;
 IEntity Target;
 IEntity Item;
 int Region;
 bool Tourniquet;
 float Deadline;
 static bool Begin(IEntity actor, IEntity target, IEntity item, int region, bool tourniquet = false)
 {
  if (!item || !BCMM_Bandaging.CanBegin(actor, target, region, tourniquet)) return false;
  foreach (BCMM_BandageAnimationSession pending : s_Active) if (pending.Actor == actor || (pending.Target == target && pending.Region == region)) return false;
  BCMM_BandageAnimationSession session = new BCMM_BandageAnimationSession();
  session.Actor = actor; session.Target = target; session.Item = item; session.Region = region; session.Tourniquet = tourniquet;
  session.Deadline = GetGame().GetWorld().GetWorldTime() * 0.001 + 8;
  s_Active.Insert(session);
  SCR_GadgetManagerComponent manager = SCR_GadgetManagerComponent.GetGadgetManager(actor);
  if (!manager) { s_Active.RemoveItem(session); return false; }
  manager.SetGadgetMode(item, EGadgetMode.IN_HAND);
  RplComponent actorRpl = RplComponent.Cast(actor.FindComponent(RplComponent));
  PrintFormat("BCMM_NATIVE_BANDAGE actor_owner=%1 proxy=%2", actorRpl && actorRpl.IsOwner(), actorRpl && actorRpl.IsProxy());
  GetGame().GetCallqueue().CallLater(session.TryStart, 100);
  return true;
 }
 protected void TryStart()
 {
  if (!Actor || !Target || !Item || !BCMM_Bandaging.CanBegin(Actor, Target, Region, Tourniquet)) { Finish(); return; }
  CharacterControllerComponent controller = ChimeraCharacter.Cast(Actor).GetCharacterController();
  if (controller.GetAttachedGadgetAtLeftHandSlot() == Item && controller.CanUseItem() && !controller.IsChangingItem())
  {
   bool started = BCMM_Bandaging.UseEquipped(Actor, Target, Item, Region, Tourniquet);
   if (started)
   {
    PrintFormat("BCMM_NATIVE_BANDAGE animation_started=1 region=%1", Region);
    Finish();
    return;
   }
  }
  if (GetGame().GetWorld().GetWorldTime() * 0.001 >= Deadline) { PrintFormat("BCMM_NATIVE_BANDAGE equip timeout held=%1 ready=%2 changing=%3", controller.GetAttachedGadgetAtLeftHandSlot() == Item, controller.CanUseItem(), controller.IsChangingItem()); Finish(); return; }
  GetGame().GetCallqueue().CallLater(TryStart, 100);
 }
 protected void Finish() { s_Active.RemoveItem(this); }
}
modded class SCR_PlayerController
{
 protected IEntity m_BCMMServerBandageItem;
 protected IEntity m_BCMMServerBandageActor;
 protected IEntity m_BCMMServerBandageTarget;
 protected float m_BCMMServerBandageDeadline;
 protected bool m_BCMMServerBandageBegan;
 protected void BCMM_MonitorBandage()
 {
  if (!m_BCMMServerBandageItem || GetControlledEntity() != m_BCMMServerBandageActor)
  {
   m_BCMMServerBandageItem = null;
   return;
  }
  CharacterControllerComponent controller = ChimeraCharacter.Cast(m_BCMMServerBandageActor).GetCharacterController();
  bool usingItem = controller.IsUsingItem();
  float now = GetGame().GetWorld().GetWorldTime() * 0.001;
  if (usingItem && !m_BCMMServerBandageBegan)
  {
   m_BCMMServerBandageBegan = true;
   m_BCMMServerBandageDeadline = now + BCMM_MedicRole.Duration(m_BCMMServerBandageActor, BCMM_TreatmentAccess.Setting("bandageApplicationSeconds"), m_BCMMServerBandageTarget) + 8;
  }
  if ((m_BCMMServerBandageBegan && !usingItem) || now >= m_BCMMServerBandageDeadline)
  {
   m_BCMMServerBandageItem = null;
   return;
  }
  GetGame().GetCallqueue().CallLater(BCMM_MonitorBandage, 100);
 }
 void BCMM_RequestBandage(IEntity target, int region, bool tourniquet = false)
 {
  if (GetGame().GetPlayerController() == this && target) Rpc(BCMM_BandageRequest, BCMM_BodyBagComponent.Id(target), region, tourniquet);
 }
 [RplRpc(RplChannel.Reliable, RplRcver.Server)]
 protected void BCMM_BandageRequest(RplId targetId, int region, bool tourniquet)
 {
  if (m_BCMMServerBandageItem) return;
  IEntity actor = GetControlledEntity();
  IEntity target = BCMM_BodyBagComponent.Resolve(targetId);
  IEntity source=SCR_PlayerController.BCMM_KitOwner(this,actor,target);
  IEntity kit = BCMM_Bandaging.FindBandage(source, tourniquet);
  if (!kit || !BCMM_Bandaging.CanBegin(actor, target, region, tourniquet))
  {
   if (tourniquet) BCMM_BandageFeedback.Send(this, "Cannot apply tourniquet: select a bleeding limb and carry a tourniquet.");
   else BCMM_BandageFeedback.Send(this, "Cannot bandage: check selected region, range and a field dressing in your inventory.");
   return;
  }
  SCR_CharacterDamageManagerComponent selectedMedical=SCR_CharacterDamageManagerComponent.Cast(target.FindComponent(SCR_CharacterDamageManagerComponent));
  if (tourniquet && source != actor)
  {
   BCMM_BandageFeedback.Send(this, "Move the tourniquet to your inventory and select your own supplies to apply it.");
   return;
  }
  if (!tourniquet && (source!=actor || BCMM_MedicRole.Duration(actor,BCMM_TreatmentAccess.Setting("bandageApplicationSeconds"),target)<3 || selectedMedical.GetGroupDamageOverTime(BCMM_ClinicalChecks.NativeGroup(region),EDamageType.BLEEDING)<=0))
  {
   if (!BCMM_PatientDressing.BeginFromKit(this,actor,target,kit,region)) BCMM_BandageFeedback.Send(this,"Patient dressing unavailable.");
   return;
  }
  m_BCMMServerBandageItem = kit;
  m_BCMMServerBandageActor = actor;
  m_BCMMServerBandageTarget = target;
  m_BCMMServerBandageBegan = false;
  m_BCMMServerBandageDeadline = GetGame().GetWorld().GetWorldTime() * 0.001 + 8;
  GetGame().GetCallqueue().CallLater(BCMM_MonitorBandage, 100);
  SCR_ConsumableItemComponent serverConsumable = SCR_ConsumableItemComponent.Cast(kit.FindComponent(SCR_ConsumableItemComponent));
  serverConsumable.SetTargetCharacter(target);
  SCR_GadgetManagerComponent manager = SCR_GadgetManagerComponent.GetGadgetManager(actor);
  if (manager) manager.SetGadgetMode(kit, EGadgetMode.IN_HAND);
  if (GetGame().GetPlayerController() == this) BCMM_ReceiveBandageStart(targetId, BCMM_BodyBagComponent.Id(kit), region, tourniquet);
  else Rpc(BCMM_ReceiveBandageStart, targetId, BCMM_BodyBagComponent.Id(kit), region, tourniquet);
 }
 protected RplId m_BCMMPendingBandageTarget;
 protected RplId m_BCMMPendingBandageKit;
 protected int m_BCMMPendingBandageRegion;
 protected bool m_BCMMPendingTourniquet;
 protected float m_BCMMPendingBandageDeadline;
 [RplRpc(RplChannel.Reliable, RplRcver.Owner)]
 protected void BCMM_ReceiveBandageStart(RplId targetId, RplId kitId, int region, bool tourniquet)
 {
  m_BCMMPendingBandageTarget = targetId;
  m_BCMMPendingBandageKit = kitId;
  m_BCMMPendingBandageRegion = region;
  m_BCMMPendingTourniquet = tourniquet;
  m_BCMMPendingBandageDeadline = GetGame().GetWorld().GetWorldTime() * 0.001 + 8;
  BCMM_RetryBandageStart();
 }
 protected void BCMM_RetryBandageStart()
 {
  IEntity target = BCMM_BodyBagComponent.Resolve(m_BCMMPendingBandageTarget);
  IEntity kit = BCMM_BodyBagComponent.Resolve(m_BCMMPendingBandageKit);
  if ((!kit || !target) && GetGame().GetWorld().GetWorldTime() * 0.001 < m_BCMMPendingBandageDeadline)
  {
   GetGame().GetCallqueue().CallLater(BCMM_RetryBandageStart, 100);
   return;
  }
  bool started = BCMM_Bandaging.Animate(GetControlledEntity(), target, kit, m_BCMMPendingBandageRegion, m_BCMMPendingTourniquet);
  PrintFormat("BCMM_NATIVE_BANDAGE owner_prepared=%1 kit=%2 target=%3", started, kit != null, target != null);
  if (!started)
  {
   BCMM_ProcedureHUD.Notify("Bandage could not start. Allow inventory to update, then try again.");
  }
 }
}
class BCMM_BandageFeedback
{
 static void Send(SCR_PlayerController player, string text) { player.BCMM_TreatmentFeedback(text); }
}
modded class SCR_PlayerController
{
 void BCMM_RequestDressingRemoval(IEntity target,int region,bool tourniquet=false)
 {
  if (target) Rpc(BCMM_RemoveDressingRequest,BCMM_BodyBagComponent.Id(target),region,tourniquet);
 }
 [RplRpc(RplChannel.Reliable,RplRcver.Server)]
 protected void BCMM_RemoveDressingRequest(RplId id,int region,bool tourniquet)
 {
  IEntity actor=GetControlledEntity(),target=BCMM_BodyBagComponent.Resolve(id);
  if (!BCMM_TreatmentAccess.CanReach(actor,target) || BCMM_SplintTreatment.IsBusy(actor,target)) return;
  SCR_CharacterDamageManagerComponent medical=SCR_CharacterDamageManagerComponent.Cast(target.FindComponent(SCR_CharacterDamageManagerComponent));
  if(!medical || region<0 || region>6) return;
  if(tourniquet)
  {
   ECharacterHitZoneGroup group=BCMM_ClinicalChecks.NativeGroup(region);
   SCR_TourniquetStorageComponent storage=SCR_TourniquetStorageComponent.Cast(target.FindComponent(SCR_TourniquetStorageComponent));
   if(storage && medical.GetGroupTourniquetted(group) && BCMM_TourniquetRemoval.ReturnToCaregiver(target,actor,storage,group))
   {
    BCMM_VisualStatusBridge.Publish(medical);
    BCMM_BandageFeedback.Send(this,"Tourniquet removed. Recheck bleeding.");
   }
   return;
  }
  if(medical.BCMM_RemoveDressing(region)) BCMM_BandageFeedback.Send(this,"Dressing removed. Check the site for bleeding.");
 }
}

class BCMM_TourniquetRemoval
{
 static bool ReturnToCaregiver(IEntity patient,IEntity actor,SCR_TourniquetStorageComponent storage,ECharacterHitZoneGroup group)
 {
  InventoryStorageManagerComponent source=InventoryStorageManagerComponent.Cast(patient.FindComponent(InventoryStorageManagerComponent));
  InventoryStorageManagerComponent receiver=InventoryStorageManagerComponent.Cast(actor.FindComponent(InventoryStorageManagerComponent));
  if(!source || !receiver)return false;
  for(int i=0;i<storage.GetSlotsCount();i++)
  {
   SCR_TourniquetStorageSlot slot=SCR_TourniquetStorageSlot.Cast(storage.GetSlot(i));
   if(!slot || slot.GetAssociatedHZGroup()!=group)continue;
   IEntity tourniquet=slot.GetAttachedEntity();
   if(!tourniquet)return false;
   BaseInventoryStorageComponent destination=receiver.FindStorageForItem(tourniquet,EStoragePurpose.PURPOSE_DEPOSIT);
   // The limb slot ID only indexes the patient's arm or leg storage.
   // Let the receiver choose an available cargo slot for the original item.
   return destination && source.TryMoveItemToStorage(tourniquet,destination,-1);
  }
  return false;
 }
}

class BCMM_PatientDressing : BCMM_SplintTreatment
{
 protected int m_Region;
 static bool BeginFromKit(SCR_PlayerController player,IEntity actor,IEntity target,IEntity kit,int region)
 {
  BCMM_PatientDressing operation=new BCMM_PatientDressing();
  operation.m_Region=region;
  return StartOperation(operation,actor,target,kit,BCMM_TreatmentAccess.Setting("bandageApplicationSeconds"),player);
 }
 override protected string ProcedureName() { return "Apply field dressing"; }
 override protected bool RequiresNativeAnimation() { return false; }
 override protected bool StillEligible()
 {
  SCR_CharacterDamageManagerComponent medical=SCR_CharacterDamageManagerComponent.Cast(m_Target.FindComponent(SCR_CharacterDamageManagerComponent));
  return medical && !medical.IsDestroyed() && BCMM_Bandaging.HasOpenWound(medical,m_Region);
 }
 override protected void ApplyProcedure()
 {
  SCR_CharacterDamageManagerComponent medical=SCR_CharacterDamageManagerComponent.Cast(m_Target.FindComponent(SCR_CharacterDamageManagerComponent));
  medical.RemoveGroupBleeding(BCMM_ClinicalChecks.NativeGroup(m_Region));
  BCMM_VisualStatusBridge.Publish(medical);
 }
}


// Revalidate native bandaging at its commit point. Two different medics may
// finish the same wound together; the later completion must keep its dressing.
modded class SCR_ConsumableItemComponent
{
 override void ApplyItemEffect(IEntity target,IEntity user,ItemUseParameters animParams,IEntity item,bool deleteItem=true)
 {
  bool tourniquet = SCR_ConsumableTourniquet.Cast(GetConsumableEffect()) != null;
  if(Replication.IsServer() && (tourniquet || SCR_ConsumableBandage.Cast(GetConsumableEffect())))
  {
   SCR_CharacterDamageManagerComponent medical;
   if(target)medical=SCR_CharacterDamageManagerComponent.Cast(target.FindComponent(SCR_CharacterDamageManagerComponent));
   bool needed;
   if(medical && !medical.IsDestroyed() && animParams)
   {
    ECharacterHitZoneGroup group=medical.FindAssociatedHitZoneGroup(animParams.GetIntParam());
    for(int region=0;region<7;region++)
     if(BCMM_ClinicalChecks.NativeGroup(region)==group)
     {
      if(tourniquet)needed=region>=BCMM_BodyRegion.LEFT_ARM && !medical.GetGroupTourniquetted(group) && medical.GetGroupDamageOverTime(group,EDamageType.BLEEDING)>0;
      else needed=BCMM_Bandaging.HasOpenWound(medical,region);
     }
   }
   if(!needed)
   {
    ModeClear(EGadgetMode.IN_HAND);
    if(m_bAlternativeModelOnAction)SetAlternativeModel(false);
    Print("BCMM_NATIVE_BANDAGE unused medical supply retained at completion");
    return;
   }
  }
  super.ApplyItemEffect(target,user,animParams,item,deleteItem);
 }
}
