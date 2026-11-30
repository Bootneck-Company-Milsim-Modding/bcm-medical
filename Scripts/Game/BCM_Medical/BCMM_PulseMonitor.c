// The original reusable sensor travels with its patient. A pending native
// inventory operation reserves both endpoints until its result is known.
class BCMM_PulseMonitorSession : ScriptedInventoryOperationCallback
{
 protected static ref array<ref BCMM_PulseMonitorSession> s_Active = {};
 IEntity Patient;
 IEntity Device;
 int Region;
 bool Moving;
 bool Removing;
 bool FromPatientKit;
 SCR_PlayerController Operator;
 static BCMM_PulseMonitorSession Find(IEntity patient)
 {
  foreach (BCMM_PulseMonitorSession session : s_Active) if (session.Patient == patient) return session;
  return null;
 }
 static void Start(IEntity actor, IEntity patient, IEntity device, SCR_PlayerController player = null, int region = BCMM_BodyRegion.LEFT_ARM)
 {
  if (!Replication.IsServer() || !actor || !patient || !device || Find(patient)) return;
  foreach (BCMM_PulseMonitorSession held : s_Active) if (held.Device == device) return;
  BCMM_PulseMonitorSession session = new BCMM_PulseMonitorSession();
  session.Region = region; session.Patient = patient; session.Device = device; session.Operator = player;
  s_Active.Insert(session);
  session.FromPatientKit = actor == patient;
  session.Move(actor, patient);
 }
 static bool Remove(IEntity actor, IEntity patient, SCR_PlayerController player)
 {
  BCMM_PulseMonitorSession session = Find(patient);
  if (!Replication.IsServer() || !BCMM_TreatmentAccess.CanReach(actor, patient) || !session || session.Moving) return false;
  session.Operator = player; session.Removing = true;
  if (session.FromPatientKit) session.Move(patient, patient);
  else session.Move(patient, actor);
  return true;
 }
 protected void Move(IEntity from, IEntity to)
 {
  InventoryStorageManagerComponent source = InventoryStorageManagerComponent.Cast(from.FindComponent(InventoryStorageManagerComponent));
  InventoryStorageManagerComponent destination = InventoryStorageManagerComponent.Cast(to.FindComponent(InventoryStorageManagerComponent));
  Moving = true;
  if (source && destination && source.Contains(Device))
  {
   if (from == to) { OnComplete(); return; }
   BaseInventoryStorageComponent storage = destination.FindStorageForItem(Device, EStoragePurpose.PURPOSE_ANY);
   if (storage && source.TryMoveItemToStorage(Device, storage, -1, this)) return;
  }
  if (Moving) OnFailed();
 }
 override protected void OnComplete()
 {
  if (!Moving) return;
  Moving = false;
  if (Removing) { if (Operator) Operator.BCMM_TreatmentFeedback("Pulse oximeter removed."); Stop(); }
  else { if (Operator) Operator.BCMM_TreatmentFeedback("Pulse oximeter attached."); Update(); }
 }
 override protected void OnFailed()
 {
  if (!Moving) return;
  Moving = false;
  if (Operator) Operator.BCMM_TreatmentFeedback("Cannot move the pulse oximeter. Check available inventory space.");
  if (!Removing) Stop();
  Removing = false;
 }
 protected bool Valid()
 {
  if (!Patient || !Device) return false;
  InventoryStorageManagerComponent inventory = InventoryStorageManagerComponent.Cast(Patient.FindComponent(InventoryStorageManagerComponent));
  SCR_CharacterDamageManagerComponent medical = SCR_CharacterDamageManagerComponent.Cast(Patient.FindComponent(SCR_CharacterDamageManagerComponent));
  return inventory && (Moving || inventory.Contains(Device)) && medical && !medical.IsDestroyed() && !medical.BCMM_GetPatient().Terminal;
 }
 protected void Update()
 {
  if (!Valid()) { Stop(); return; }
  SCR_CharacterDamageManagerComponent.Cast(Patient.FindComponent(SCR_CharacterDamageManagerComponent)).BCMM_SetPulseMonitor(true, Region);
  GetGame().GetCallqueue().CallLater(Update, 250);
 }
 protected void Stop()
 {
  if (Patient)
  {
   SCR_CharacterDamageManagerComponent medical = SCR_CharacterDamageManagerComponent.Cast(Patient.FindComponent(SCR_CharacterDamageManagerComponent));
   if (medical) medical.BCMM_SetPulseMonitor(false);
  }
  GetGame().GetCallqueue().Remove(Update);
  s_Active.RemoveItem(this);
 }
}
modded class SCR_CharacterDamageManagerComponent
{
 [RplProp(onRplName: "BCMM_PulseMonitorChanged")] protected bool m_BCMMPulseMonitor;
 [RplProp()] protected ref array<int> m_BCMMRegionVisuals = {0, 0, 0, 0, 0, 0, 0};
 bool BCMM_PulseMonitorActive() { return m_BCMMPulseMonitor; }
 [RplProp()] protected int m_BCMMPulseRegion = BCMM_BodyRegion.LEFT_ARM;
 int BCMM_PulseRegion() { return m_BCMMPulseRegion; }
 void BCMM_SetPulseMonitor(bool active, int region = BCMM_BodyRegion.LEFT_ARM)
 {
  if (!Replication.IsServer() || active == m_BCMMPulseMonitor) return;
  m_BCMMPulseRegion = region;
  m_BCMMPulseMonitor = active;
  BCMM_PulseMonitorChanged(); Replication.BumpMe();
 }
 protected void BCMM_PulseMonitorChanged()
 {
  GetGame().GetCallqueue().Remove(BCMM_PulseAudioTick);
  if (m_BCMMPulseMonitor) GetGame().GetCallqueue().CallLater(BCMM_PulseAudioTick, 50);
 }
 protected void BCMM_PulseAudioTick()
 {
  if (!m_BCMMPulseMonitor || !GetOwner()) return;
  float pulse = BCMM_OximeterPulse();
  PlayerController player = GetGame().GetPlayerController();
  if (pulse > 0 && player && player.GetControlledEntity() && BCMM_TreatmentAccess.Setting("pulseOximeterSoundEnabled") > 0.5 && vector.Distance(player.GetControlledEntity().GetOrigin(), GetOwner().GetOrigin()) <= BCMM_TreatmentAccess.Setting("pulseOximeterAudibleMetres"))
   AudioSystem.PlaySound("{6AB4B3F3FD219301}Sounds/Medical/BCMM_Pulse.wav");
  float interval = 250;
  if (pulse > 0) interval = 60000 / Math.Clamp(pulse, 20, 300);
  GetGame().GetCallqueue().CallLater(BCMM_PulseAudioTick, interval);
 }
 int BCMM_RegionVisual(int region)
 {
  if (!m_BCMMRegionVisuals.IsIndexValid(region)) return 0;
  return m_BCMMRegionVisuals[region];
 }
 void BCMM_PublishRegionVisuals()
 {
  if (!Replication.IsServer() || !m_BCMMPatient) return;
  bool changed;
  m_BCMMPatient.ArmFractureMask = 0;
  for (int region = 0; region < 7; region++)
  {
   int flags = 0;
   if (region == BCMM_BodyRegion.LEFT_LEG && m_BCMMPatient.LeftLeg.Broken) { flags = 1; if (m_BCMMPatient.LeftLeg.Splinted) flags |= 2; }
   if (region == BCMM_BodyRegion.RIGHT_LEG && m_BCMMPatient.RightLeg.Broken) { flags = 1; if (m_BCMMPatient.RightLeg.Splinted) flags |= 2; }
   if (region==BCMM_BodyRegion.LEFT_ARM || region==BCMM_BodyRegion.RIGHT_ARM)
   {
    array<HitZone> zones={};
    GetHitZonesOfGroupFromOwner(BCMM_ClinicalChecks.NativeGroup(region),zones);
    foreach (HitZone zone : zones)
    {
     if (!zone || zone.GetDamageState()!=EDamageState.DESTROYED) continue;
     flags |= 1;
     m_BCMMPatient.ArmFractureMask |= (1 << region);
     break;
    }
   }
   if (GetGroupTourniquetted(BCMM_ClinicalChecks.NativeGroup(region))) flags |= 16;
   for (int index = 0; index < m_BCMMPatient.WoundCount(); index++)
   {
    BCMM_Wound wound = m_BCMMPatient.WoundAt(index);
    if (!wound || wound.BodyZone != region) continue;
    if (wound.Sutured) flags |= 8;
    else if (wound.Bandaged) flags |= 4;
    else if (wound.FlowMlPerSecond() > 0) flags |= 32;
   }
   if (m_BCMMRegionVisuals[region] != flags) { m_BCMMRegionVisuals[region] = flags; changed = true; }
  }
  if (changed) Replication.BumpMe();
 }
}

class BCMM_VisualStatusBridge
{
 static void Publish(SCR_CharacterDamageManagerComponent medical) { if (medical) { medical.BCMM_PublishRegionVisuals(); medical.BCMM_PublishAppliedEquipment(); } }
}

// Original BCM replicated clinical presentation. Cosmetics never contain usable items.
modded class SCR_CharacterDamageManagerComponent
{
 [RplProp()] protected int m_BCMMAppliedEquipment;
 [RplProp()] protected int m_BCMMIVRegion = BCMM_BodyRegion.LEFT_ARM;
 int BCMM_AppliedEquipment() { return m_BCMMAppliedEquipment; }
 int BCMM_IVRegion() { return m_BCMMIVRegion; }
 void BCMM_PublishAppliedEquipment()
 {
  if(!Replication.IsServer()) { return; }
  BCMM_Patient patient=BCMM_GetPatient();if(!patient) { return; }
  int flags;
  if(patient.Equipment.PadsAttached) { flags |= 1; }
  if(patient.LeftChest.Sealed) { flags |= 2; }
  if(patient.RightChest.Sealed) { flags |= 4; }
  if(patient.LeftLeg.Broken && patient.LeftLeg.Splinted) { flags |= 8; }
  if(patient.RightLeg.Broken && patient.RightLeg.Splinted) { flags |= 16; }
  if(patient.Equipment.VascularAccess) { flags |= 32; }
  if(patient.Equipment.OxygenActive) { flags |= 64; }
  if (patient.Equipment.AirwayAdjunct) flags |= 128;
  if (patient.Equipment.LeftDecompressed) flags |= 1024;
  if (patient.Equipment.RightDecompressed) flags |= 2048;
  if (patient.Equipment.LeftDrain) flags |= 256;
  if (patient.Equipment.RightDrain) flags |= 512;
  int region=patient.Equipment.VascularAccessRegion;
  if(flags!=m_BCMMAppliedEquipment || region!=m_BCMMIVRegion)
  {
   m_BCMMAppliedEquipment=flags;m_BCMMIVRegion=region;Replication.BumpMe();
  }
 }
}
