// Native rebindable action. Tap/hold filters are personal engine bindings.
modded enum SCR_EActionPrefixType { BCMM_MEDICAL_OPEN = 684002 }
class BCMM_MedicalInput : Managed
{
 protected static ref BCMM_MedicalInput s_Instance;
 protected static bool s_OpenHeld;
 protected static bool s_ReleaseHeld;
 static void Update()
 {
  InputManager input = GetGame().GetInputManager();
  PlayerController player = GetGame().GetPlayerController();
  if (!input || !player || !ChimeraCharacter.Cast(player.GetControlledEntity())) return;
  if (BCMM_MedicalMenu.Current()) return;
  if (GetGame().GetMenuManager().IsAnyMenuOpen() || SCR_EditorManagerEntity.IsOpenedInstance()) return;
  input.ActivateContext("BCMM_MedicalGameplayContext");
  Ensure();
  s_Instance.ReadShortcuts(input, null);
 }
 protected void ReadShortcuts(InputManager input, BCMM_MedicalMenu panel)
 {
  bool open = ShortcutPressed(input, "BCMM_OpenMedical");
  bool release = ShortcutPressed(input, "BCMM_ReleaseCasualty");
  if (open && !s_OpenHeld)
  {
   if (panel) GetGame().GetCallqueue().CallLater(CloseCurrentPanel,0,false,panel);
   else OpenMedical();
  }
  if (release && !s_ReleaseHeld) ReleaseCasualty();
  s_OpenHeld = open;
  s_ReleaseHeld = release;
 }
 protected bool ShortcutPressed(InputManager input, string action)
 {
  return input.GetActionTriggered(action);
 }
 static void UpdateMenu(BCMM_MedicalMenu panel)
 {
  InputManager input = GetGame().GetInputManager();
  if (!input || GetGame().GetMenuManager().GetTopMenu() != panel) return;
  Ensure();
  s_Instance.ReadShortcuts(input, panel);
 }
 static void Ensure()
 {
  if (!s_Instance) s_Instance = new BCMM_MedicalInput();
 }
 static void Reset()
 {
  s_Instance = null;
  s_OpenHeld = false;
  s_ReleaseHeld = false;
  BCMM_ProcedureHUD.Reset();
 }
 protected static void ReleaseCasualty()
 {
  SCR_PlayerController player = SCR_PlayerController.Cast(GetGame().GetPlayerController());
  if (player) { player.BCMM_RequestLivingTransport(null, 6); player.BCMM_RequestReleaseBag(); }
 }
 protected void OpenMedical()
 {
  SCR_PlayerController player = SCR_PlayerController.Cast(GetGame().GetPlayerController());
  if (!player || !player.GetControlledEntity()) return;
  ChimeraCharacter actor = ChimeraCharacter.Cast(player.GetControlledEntity());
  if (!actor || actor.GetCharacterController().IsUnconscious() || actor.GetCharacterController().GetLifeState() != ECharacterLifeState.ALIVE) return;
  IEntity target = BCMM_AssessmentTargets.LookingAt(actor);
  if (!target) target = actor;
  GetGame().GetCallqueue().CallLater(OpenPanel,0,false,actor,target);
 }
 protected static void OpenPanel(IEntity actor, IEntity target)
 {
  PlayerController player = GetGame().GetPlayerController();
  if (!player || !actor || player.GetControlledEntity() != actor || GetGame().GetMenuManager().IsAnyMenuOpen() || SCR_EditorManagerEntity.IsOpenedInstance()) return;
  if (!target) target = actor;
  BCMM_MedicalMenu.Open(target);
 }
 protected static void CloseCurrentPanel(BCMM_MedicalMenu panel)
 {
  if(panel && BCMM_MedicalMenu.Current()==panel)panel.Close();
 }
}
class BCMM_AssessmentTargets
{
 static IEntity LookingAt(IEntity actor)
 {
  CameraBase camera = GetGame().GetCameraManager().CurrentCamera();
  if (!camera || !actor) return null;
  vector transform[4];
  camera.GetWorldTransform(transform);
  TraceParam trace = new TraceParam();
  trace.Start = transform[3];
  trace.End = trace.Start + transform[2] * (BCMM_TreatmentAccess.Setting("treatmentRangeMetres") + vector.Distance(trace.Start, actor.GetOrigin()));
  trace.Flags = TraceFlags.WORLD | TraceFlags.ENTS;
  trace.LayerMask = EPhysicsLayerPresets.Projectile;
  trace.Exclude = actor;
  actor.GetWorld().TraceMove(trace);
  IEntity hit = trace.TraceEnt;
  for (int guard = 0; hit && guard < 16; guard++)
  {
   if (ChimeraCharacter.Cast(hit) && BCMM_TreatmentAccess.CanExamine(actor, hit)) return hit;
   hit = hit.GetParent();
  }
  return null;
 }
 static void Collect(IEntity actor, notnull array<IEntity> targets)
 {
  targets.Clear();
  if (!actor) return;
  targets.Insert(actor);
  // Sidebar discovery is restricted to occupants of the same vehicle.
  // Direct look-at targeting remains the independent H-key path.
  IEntity vehicle = SCR_CompartmentAccessComponent.GetVehicleIn(actor);
  if (!vehicle) return;
  BaseCompartmentManagerComponent manager = BaseCompartmentManagerComponent.Cast(vehicle.FindComponent(BaseCompartmentManagerComponent));
  if (!manager) return;
  array<BaseCompartmentSlot> slots = {};
  manager.GetCompartments(slots);
  foreach (BaseCompartmentSlot slot : slots)
  {
   if (!slot) continue;
   IEntity occupant = slot.GetOccupant();
   if (ChimeraCharacter.Cast(occupant) && !targets.Contains(occupant) && BCMM_TreatmentAccess.CanExamine(actor, occupant)) targets.Insert(occupant);
  }
 }
}
modded class ArmaReforgerScripted
{
 override void OnUpdate(BaseWorld world, float timeslice)
 {
  super.OnUpdate(world, timeslice);
  if (!world.IsEditMode()) { BCMM_MedicalInput.Update(); BCMM_ProcedureHUD.Update(); }
 }
}
// A bounded local discovery query; every entry still obeys authoritative examination access.
class BCMM_NearbyPatients
{
 protected IEntity m_Actor;
 protected ref array<IEntity> m_Found = {};
 static void Add(IEntity actor, notnull array<IEntity> targets)
 {
  BCMM_NearbyPatients query = new BCMM_NearbyPatients();
  query.m_Actor = actor;
  actor.GetWorld().QueryEntitiesBySphere(actor.GetOrigin(), BCMM_TreatmentAccess.Setting("treatmentRangeMetres"), query.Collect, null, EQueryEntitiesFlags.DYNAMIC);
  // Nearest first; self and directly aimed patient retain their existing priority.
  while (!query.m_Found.IsEmpty())
  {
   int closest;
   float distance = float.MAX;
   for (int i = 0; i < query.m_Found.Count(); i++)
   {
    float candidate = vector.Distance(actor.GetOrigin(), query.m_Found[i].GetOrigin());
    if (candidate < distance) { closest = i; distance = candidate; }
   }
   IEntity patient = query.m_Found[closest];
   query.m_Found.Remove(closest);
   if (!targets.Contains(patient)) targets.Insert(patient);
  }
 }
 protected bool Collect(IEntity entity)
 {
  ChimeraCharacter patient = ChimeraCharacter.Cast(entity);
  if (patient && !m_Found.Contains(patient) && BCMM_TreatmentAccess.CanExamine(m_Actor, patient)) m_Found.Insert(patient);
  return true;
 }
}
