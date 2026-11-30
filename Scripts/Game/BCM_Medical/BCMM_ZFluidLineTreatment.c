// Original timed native inventory connection and guarded line removal.
class BCMM_FluidAttachment
{
 static IEntity Bag(IEntity patient)
 {
  if(!patient)return null;
  SCR_SalineStorageComponent storage=SCR_SalineStorageComponent.Cast(patient.FindComponent(SCR_SalineStorageComponent));
  if(!storage)return null;
  array<IEntity> items={};storage.GetAll(items);
  foreach(IEntity item:items)
  {
   BCMM_EquipmentItemComponent source=BCMM_EquipmentItemComponent.Cast(item.FindComponent(BCMM_EquipmentItemComponent));
   if(source && source.IsFluidBag())return item;
  }
  return null;
 }
 static SCR_SalineBagStorageSlot Slot(IEntity patient,IEntity source,int region)
 {
  if(!patient || !source)return null;
  SCR_SalineStorageComponent storage=SCR_SalineStorageComponent.Cast(patient.FindComponent(SCR_SalineStorageComponent));
  if(!storage)return null;
  SCR_SalineBagStorageSlot fallback;
  for(int i=0;i<storage.GetSlotsCount();i++)
  {
   SCR_SalineBagStorageSlot slot=SCR_SalineBagStorageSlot.Cast(storage.GetSlot(i));
   if(!slot || (slot.GetAttachedEntity() && slot.GetAttachedEntity()!=source) || !storage.CanStoreItem(source,slot.GetID()))continue;
   if(slot.GetAssociatedHZGroup()==BCMM_ClinicalChecks.NativeGroup(region))return slot;
   // Stock characters expose a right-arm bag slot, even for left-arm IV access.
   if(slot.GetAssociatedHZGroup()==ECharacterHitZoneGroup.RIGHTARM)fallback=slot;
  }
  return fallback;
 }
 static bool Attached(IEntity patient,IEntity source)
 {
  if(!patient || !source)return false;
  SCR_SalineStorageComponent storage=SCR_SalineStorageComponent.Cast(patient.FindComponent(SCR_SalineStorageComponent));
  if(!storage)return false;
  array<IEntity> attached={};storage.GetAll(attached);return attached.Contains(source);
 }
 static bool Stow(IEntity patient,IEntity actor,IEntity source)
 {
  if(!Attached(patient,source))return true;
  InventoryStorageManagerComponent from=InventoryStorageManagerComponent.Cast(patient.FindComponent(InventoryStorageManagerComponent));
  array<IEntity> owners={patient,actor};
  foreach(IEntity owner:owners)
  {
   if(!owner)continue;
   InventoryStorageManagerComponent inventory=InventoryStorageManagerComponent.Cast(owner.FindComponent(InventoryStorageManagerComponent));
   if(!inventory)continue;
   array<BaseInventoryStorageComponent> stores={};inventory.GetStorages(stores,EStoragePurpose.PURPOSE_DEPOSIT);
   foreach(BaseInventoryStorageComponent store:stores)
    if(!SCR_SalineStorageComponent.Cast(store) && store.CanStoreItem(source,-1) && from.TryMoveItemToStorage(source,store))return true;
  }
  return false;
 }
}
class BCMM_FluidLineConnection : BCMM_SplintTreatment
{
 protected int m_FluidAction;
 protected int m_AccessRegion;
 protected ref BCMM_Patient m_Model;
 static bool BeginLine(IEntity actor,IEntity patient,int fluidAction,int region,SCR_PlayerController player=null)
 {
  if(!Replication.IsServer() || (player && player.GetControlledEntity()!=actor) || !BCMM_EquipmentPolicy.IsInfusion(fluidAction) || !BCMM_TreatmentAccess.CanReach(actor,patient) || !BCMM_MedicRole.Allows(actor,"medicOnlyFluids") || BCMM_FluidLineSession.ForPatient(patient) || BCMM_FluidLineTransfer.PatientPending(patient))
  {
   return false;
  }
  IEntity source=BCMM_EquipmentTreatment.FindEquipment(SCR_PlayerController.BCMM_KitOwner(player,actor,patient),BCMM_EquipmentPolicy.Kind(fluidAction));
  if(!source || BCMM_SplintTreatment.IsReservedSupply(source) || BCMM_FluidLineSession.UsesSource(source) || BCMM_FluidLineTransfer.SourcePending(source))
  {
   return false;
  }
  SCR_CharacterDamageManagerComponent medical=SCR_CharacterDamageManagerComponent.Cast(patient.FindComponent(SCR_CharacterDamageManagerComponent));
  if(!medical)
  {
   return false;
  }
  BCMM_FluidLineConnection operation=new BCMM_FluidLineConnection();
  operation.m_Actor=actor;
  operation.m_Target=patient;
  operation.m_Kit=source;
  operation.m_FluidAction=fluidAction;
  operation.m_AccessRegion=region;
  operation.m_Model=medical.BCMM_GetPatient();
  if(!operation.StillEligible())
  {
   return false;
  }
  return StartOperation(operation,actor,patient,source,BCMM_TreatmentAccess.Setting("fluidLineConnectionSeconds"),player);
 }
 override protected bool ConsumesKit()
 {
  return false;
 }
 override protected int ProcedureRegion()
 {
  return m_AccessRegion;
 }
 override protected string ProcedureName()
 {
  return "Connect fluid line";
 }
 override protected bool StillEligible()
 {
  if(BCMM_TreatmentAccess.Setting("continuousFluidLinesEnabled")<0.5 || !BCMM_MedicRole.Allows(m_Actor,"medicOnlyFluids") || BCMM_FluidLineSession.ForPatient(m_Target) || BCMM_FluidLineTransfer.PatientPending(m_Target) || BCMM_FluidLineSession.UsesSource(m_Kit) || BCMM_FluidLineTransfer.SourcePending(m_Kit))
  {
   return false;
  }
  SCR_CharacterDamageManagerComponent medical;
  if(m_Target)
  {
   medical=SCR_CharacterDamageManagerComponent.Cast(m_Target.FindComponent(SCR_CharacterDamageManagerComponent));
  }
  InventoryStorageManagerComponent inventory;
  if(m_Target)
  {
   inventory=InventoryStorageManagerComponent.Cast(m_Target.FindComponent(InventoryStorageManagerComponent));
  }
  BCMM_EquipmentItemComponent source;
  if(m_Kit)
  {
   source=BCMM_EquipmentItemComponent.Cast(m_Kit.FindComponent(BCMM_EquipmentItemComponent));
  }
  if(!medical || medical.IsDestroyed() || !medical.GetBloodHitZone() || medical.BCMM_GetPatient()!=m_Model || !m_Model || !m_Model.Equipment.VascularAccess || m_Model.Equipment.VascularAccessRegion!=m_AccessRegion || !BCMM_EquipmentPolicy.IsAccessRegion(m_AccessRegion) || !inventory || !source || !source.IsFluidBag() || source.FluidRemainingMl()<=0.05)
  {
   return false;
  }
  BCMM_Settings settings=new BCMM_Settings();
  SCR_BaseGameMode mode=SCR_BaseGameMode.Cast(GetGame().GetGameMode());
  if(mode)
  {
   mode.BCMM_CopySettings(settings);
  }
  return BCMM_FluidAttachment.Slot(m_Target,m_Kit,m_AccessRegion) && BCMM_ClinicalSafety.FluidDenial(m_Model,medical.GetBloodHitZone().GetHealthScaled(),settings,BCMM_EquipmentPolicy.FluidType(m_FluidAction)).IsEmpty();
 }
 override protected void ApplyProcedure()
 {
  if(!StillEligible())
  {
   return;
  }
  BCMM_ProcedureAnimation.End(m_Player,m_Actor,m_Kit,m_ProcedureToken);
  BCMM_FluidLineTransfer.Move(m_Inventory.GetOwner(),m_Target,m_Kit,m_Model,m_AccessRegion,m_Player);
 }
}
class BCMM_FluidLineTransfer : ScriptedInventoryOperationCallback
{
 protected static ref array<ref BCMM_FluidLineTransfer> s_Pending=
 {
 };
 protected IEntity m_Patient;
 protected IEntity m_Source;
 protected ref BCMM_Patient m_Model;
 protected int m_Region;
 protected SCR_PlayerController m_Player;
 protected bool m_Completed;
 static bool PatientPending(IEntity patient)
 {
  foreach(BCMM_FluidLineTransfer pending:s_Pending)
  {
   if(pending.m_Patient==patient)
   {
    return true;
   }
  }
  return false;
 }
 static bool SourcePending(IEntity source)
 {
  foreach(BCMM_FluidLineTransfer pending:s_Pending)
  {
   if(pending.m_Source==source)
   {
    return true;
   }
  }
  return false;
 }
 static bool Move(IEntity actor,IEntity patient,IEntity source,BCMM_Patient model,int region,SCR_PlayerController player)
 {
  if(!Replication.IsServer() || !actor || !patient || !source || PatientPending(patient) || SourcePending(source))
  {
   return false;
  }
  InventoryStorageManagerComponent from=InventoryStorageManagerComponent.Cast(actor.FindComponent(InventoryStorageManagerComponent));
  InventoryStorageManagerComponent to=InventoryStorageManagerComponent.Cast(patient.FindComponent(InventoryStorageManagerComponent));
  if(!from || !to || !from.Contains(source))
  {
   return false;
  }
  if(BCMM_FluidAttachment.Attached(patient,source))
  {
   return BCMM_FluidLineSession.Start(patient,source,region);
  }
  SCR_SalineStorageComponent storage=SCR_SalineStorageComponent.Cast(patient.FindComponent(SCR_SalineStorageComponent));
  SCR_SalineBagStorageSlot slot=BCMM_FluidAttachment.Slot(patient,source,region);
  if(!storage || !slot)
  {
   return false;
  }
  BCMM_FluidLineTransfer transfer=new BCMM_FluidLineTransfer();
  transfer.m_Patient=patient;
  transfer.m_Source=source;
  transfer.m_Model=model;
  transfer.m_Region=region;
  transfer.m_Player=player;
  s_Pending.Insert(transfer);
  if(!from.TryMoveItemToStorage(source,storage,slot.GetID(),transfer))
  {
   transfer.OnFailed();
   return false;
  }
  return true;
 }
 override protected void OnComplete()
 {
  if(m_Completed)
  {
   return;
  }
  m_Completed=true;
  SCR_CharacterDamageManagerComponent medical;
  if(m_Patient)
  {
   medical=SCR_CharacterDamageManagerComponent.Cast(m_Patient.FindComponent(SCR_CharacterDamageManagerComponent));
  }
  bool connected=medical && medical.BCMM_GetPatient()==m_Model && BCMM_FluidAttachment.Attached(m_Patient,m_Source) && BCMM_FluidLineSession.Start(m_Patient,m_Source,m_Region);
  if(m_Player)
  {
   if(connected)
   {
    m_Player.BCMM_TreatmentFeedback("Fluid bag attached to the patient's arm. Infusion continues; your hands are free for other treatment.");
   }
   else m_Player.BCMM_TreatmentFeedback("Fluid line could not start. Check the original bag in the patient's inventory.");
  }
  s_Pending.RemoveItem(this);
 }
 override protected void OnFailed()
 {
  if(m_Completed)
  {
   return;
  }
  m_Completed=true;
  if(m_Player)
  {
   m_Player.BCMM_TreatmentFeedback("Fluid line transfer failed; no replacement bag was created.");
  }
  s_Pending.RemoveItem(this);
 }
}
class BCMM_FluidLineRemoval : BCMM_SplintTreatment
{
 protected ref BCMM_FluidLineSession m_Line;
 protected IEntity m_Source;
 protected int m_Region;
 static bool BeginRemoval(IEntity actor,IEntity patient,int region,SCR_PlayerController player=null)
 {
  if(!Replication.IsServer() || (player && player.GetControlledEntity()!=actor) || !BCMM_TreatmentAccess.CanReach(actor,patient) || !BCMM_MedicRole.Allows(actor,"medicOnlyFluids"))
  {
   return false;
  }
  BCMM_FluidLineSession line=BCMM_FluidLineSession.ForPatient(patient);
  IEntity source=BCMM_FluidAttachment.Bag(patient);
  if(line)source=line.Source();
  SCR_CharacterDamageManagerComponent medical=SCR_CharacterDamageManagerComponent.Cast(patient.FindComponent(SCR_CharacterDamageManagerComponent));
  if(!source || !medical || (line && line.AccessRegion()!=region) || (!line && medical.BCMM_GetPatient().Equipment.VascularAccessRegion!=region))
  {
   return false;
  }
  BCMM_FluidLineRemoval operation=new BCMM_FluidLineRemoval();
  operation.m_Line=line;
  operation.m_Source=source;
  operation.m_Region=region;
  return StartOperation(operation,actor,patient,null,BCMM_TreatmentAccess.Setting("fluidLineRemovalSeconds"),player);
 }
 override protected bool RequiresInventorySupply()
 {
  return false;
 }
 override protected bool RequiresNativeAnimation()
 {
  return false;
 }
 override protected bool ConsumesKit()
 {
  return false;
 }
 override protected int ProcedureRegion()
 {
  return m_Region;
 }
 override protected string ProcedureName()
 {
  return "Disconnect fluid line";
 }
 override protected bool StillEligible()
 {
  return m_Source && BCMM_FluidLineSession.ForPatient(m_Target)==m_Line && (m_Line || BCMM_FluidAttachment.Attached(m_Target,m_Source)) && BCMM_MedicRole.Allows(m_Actor,"medicOnlyFluids");
 }
 override protected void ApplyProcedure()
 {
  if(StillEligible())
  {
   BCMM_FluidLineSession.StopForPatient(m_Target);
   if(!BCMM_FluidAttachment.Stow(m_Target,m_Actor,m_Source) && m_Player)m_Player.BCMM_TreatmentFeedback("Infusion stopped. No storage space: retrieve the disconnected bag from the patient's arm through inventory.");
  }
 }
}
