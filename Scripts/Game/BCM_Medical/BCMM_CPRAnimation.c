// Original BCM graph orchestration. Native loiter replication owns graph playback.
class BCMM_CPRPlayback
{
 ref SCR_LoiterCustomAnimData Data;
 float RequestedAt;
}
class BCMM_CPRAnimation
{
 static const ResourceName GRAPH = "{6AB4B3F3FD216103}Source/Animations/Workspaces/BCMM_CPR.agr";
 static const ResourceName INSTANCE = "{6AB4B3F3FD216104}Source/Animations/Workspaces/BCMM_CPR.asi";
 protected static ref map<IEntity, ref BCMM_CPRPlayback> s_Playbacks = new map<IEntity, ref BCMM_CPRPlayback>();
 protected static ref map<IEntity, SCR_CharacterCommandLoiter> s_Releasing = new map<IEntity, SCR_CharacterCommandLoiter>();
 static void Reset() { s_Playbacks.Clear(); s_Releasing.Clear(); }
 static bool IsPlaying(IEntity actor, ResourceName graph = GRAPH)
 {
  BCMM_CPRPlayback playback;
  ChimeraCharacter character = ChimeraCharacter.Cast(actor);
  if (!character || !s_Playbacks.Find(actor, playback)) return false;
  return playback.Data && playback.Data.m_sGraphName == graph && IsActive(actor, graph);
 }
 // Server and proxies do not own the local playback map. Check the native
 // context as well as the command so another loiter cannot keep CPR alive.
 static bool IsActive(IEntity actor, ResourceName graph = GRAPH)
 {
  ChimeraCharacter character = ChimeraCharacter.Cast(actor);
  if (!character) return false;
  SCR_CharacterControllerComponent controller = SCR_CharacterControllerComponent.Cast(character.GetCharacterController());
  return controller && controller.IsLoitering() && controller.GetScrInputContext().m_CustomAnimData && controller.GetScrInputContext().m_CustomAnimData.m_sGraphName == graph;
 }
 static bool Start(IEntity actor, IEntity patient = null, ResourceName graph = GRAPH, ResourceName instance = INSTANCE)
 {
  ChimeraCharacter character = ChimeraCharacter.Cast(actor);
  if (!character) return false;
  if (!BCMM_FieldClips.OwnedGraph(graph)) return false;
  BCMM_CPRPlayback existing;
  if (s_Playbacks.Find(actor, existing))
  {
   if (!existing.Data || existing.Data.m_sGraphName != graph) return false;
   if (IsActive(actor, graph)) return true;
   // Give native playback time to start, then let the owner heartbeat retry a missed command.
   if (graph == GRAPH && GetGame().GetWorld().GetWorldTime() - existing.RequestedAt < 1000) return true;
   // Keep the pending request while native weapon holstering or entry is
   // still preparing. Dropping it here loses ownership of a delayed start.
   // Replace it only once the controller can accept a retry below.
  }
  SCR_CharacterControllerComponent controller = SCR_CharacterControllerComponent.Cast(character.GetCharacterController());
  if (!controller || !controller.CanPlayLoiterAnimation(ELoiteringType.CUSTOM) || controller.IsLoitering()) return false;
  RplComponent replication = character.GetRplComponent();
  if (replication && !replication.IsOwner()) return false;
  CharacterAnimationComponent animation = character.GetAnimationComponent();
  TAnimGraphCommand command = animation.BindCommand("CMD_Gesture_NPC");
  if (command == -1) return false;
  s_Playbacks.Remove(actor);
  SCR_LoiterCustomAnimData data = SCR_LoiterCustomAnimData.CreateInstance(commandID: command, commandValue: -1, graphName: graph, graphInstanceName: instance);
  animation.SetVariableInt(animation.BindVariableInt("NPC_Speech"), 1);
  BCMM_CPRPlayback playback = new BCMM_CPRPlayback();
  playback.Data = data;
  playback.RequestedAt = GetGame().GetWorld().GetWorldTime();
  vector transform[4];
  actor.GetWorldTransform(transform);
  if (patient && patient != actor)
  {
   vector centre = patient.GetOrigin();
   Animation bones = patient.GetAnimation();
   vector bone[4];
   if (bones && bones.GetBoneMatrix(bones.GetBoneIndex("Spine4"), bone))
   {
    vector parent[4];
    patient.GetWorldTransform(parent);
    vector localPoint = bone[3];
    centre = parent[3] + parent[0] * localPoint[0] + parent[1] * localPoint[1] + parent[2] * localPoint[2];
   }
   vector direction = centre - actor.GetOrigin();
   direction[1] = 0;
   if (graph == GRAPH)
   {
    vector patientFrame[4]; patient.GetWorldTransform(patientFrame);
    vector side = patientFrame[0]; side[1] = 0; side.Normalize();
    vector approach = actor.GetOrigin() - centre;
    if (vector.Dot(approach, side) >= 0) direction = -side;
    else direction = side;
   }
   if (direction.LengthSq() > 0.001)
   {
    vector angles = direction.VectorToAngles();
    Math3D.AnglesToMatrix(angles, transform);
    controller.GetInputContext().SetHeadingAngle(angles[0] * Math.DEG2RAD);
   }
   transform[3] = actor.GetOrigin();
   if (graph == GRAPH && direction.LengthSq() > 0.001)
   {
    // Approach the nearest side of the chest, never through the casualty.
    // The working pose reaches forward from this kneeling root.
    direction.Normalize();
    vector contact = centre - direction * 0.65;
    contact[1] = actor.GetOrigin()[1];
    array<IEntity> excluded = {actor, patient};
    TraceParam floor = new TraceParam();
    floor.Start = contact + "0 0.75 0"; floor.End = contact - "0 1.25 0";
    floor.Flags = TraceFlags.WORLD | TraceFlags.ENTS;
    floor.LayerMask = EPhysicsLayerPresets.Projectile; floor.ExcludeArray = excluded;
    float hit = actor.GetWorld().TraceMove(floor);
    if (hit >= 1 || floor.TraceNorm[1] < 0.5) return false;
    contact = floor.Start + (floor.End - floor.Start) * hit;
    TraceSphere clearance = new TraceSphere(); clearance.Radius = 0.2;
    clearance.Start = actor.GetOrigin() + "0 0.45 0";
    clearance.End = contact + "0 0.45 0";
    clearance.Flags = TraceFlags.WORLD | TraceFlags.ENTS;
    clearance.LayerMask = EPhysicsLayerPresets.Projectile; clearance.ExcludeArray = excluded;
    if (actor.GetWorld().TraceMove(clearance) < 0.99) return false;
    transform[3] = contact;
    vector current[4]; actor.GetWorldTransform(current);
    if (vector.DistanceSqXZ(current[3], contact) > 0.01)
    {
     character.Teleport(transform);
     // Let the native move command settle; the active CPR lease retries.
     return false;
    }
    string visualQA;
    if (System.GetCLIParam("bcmmIsland", visualQA))
     PrintFormat("BCMM_CPR_ALIGNMENT centre=%1 actor=%2 target=%3 floor=%4", centre, actor.GetOrigin(), contact, floor.TraceEnt);

   }
  }
  s_Playbacks.Set(actor, playback);
  controller.StartLoitering(null, ELoiteringType.CUSTOM, true, false, false, transform, false, data);
  return true;
 }
 // A finite native release window also bounds interruption cleanup. The exact
 // command identity prevents a delayed callback ending a later interaction.
 protected static void FinishRelease(ChimeraCharacter character, SCR_CharacterCommandLoiter expected, bool fastExit)
 {
  if (!character || !expected) return;
  CharacterAnimationComponent animation = character.GetAnimationComponent();
  if (s_Releasing.Get(character) != expected) return;
  s_Releasing.Remove(character);
  if (animation.GetCommandScripted() != expected) return;
  // Experimental keeps blending the native lower-body exit after FinishLoiter.
  // Hand it back once the authored rise is under way.
  if (fastExit) expected.StopLoitering(true);
  else expected.FinishLoiter();
  // Native loiter completion now follows the owner's replicated input order.
  // Proxies must not submit a second finish for the same command.
  RplComponent replication = character.GetRplComponent();
  SCR_CharacterControllerComponent controller = SCR_CharacterControllerComponent.Cast(character.GetCharacterController());
  if (controller && (!replication || replication.IsOwner())) controller.RequestFinishLoitering();
 }
 static void Stop(IEntity actor, ResourceName graph = GRAPH)
 {
  BCMM_CPRPlayback playback;
  s_Playbacks.Find(actor, playback);
  if (playback && playback.Data && playback.Data.m_sGraphName != graph) return;
  s_Playbacks.Remove(actor);
  ChimeraCharacter character = ChimeraCharacter.Cast(actor);
  if (!character) return;
  SCR_CharacterControllerComponent controller = SCR_CharacterControllerComponent.Cast(character.GetCharacterController());
  if (controller && !controller.IsLoitering() && controller.GetScrInputContext().m_CustomAnimData && controller.GetScrInputContext().m_CustomAnimData.m_sGraphName == graph)
  {
   controller.GetScrInputContext().m_iLoiteringType = -1;
   controller.GetScrInputContext().m_CustomAnimData = SCR_LoiterCustomAnimData.Default;
  }
  if (controller && controller.IsLoitering() && controller.GetScrInputContext().m_CustomAnimData && controller.GetScrInputContext().m_CustomAnimData.m_sGraphName == graph)
  {
   CharacterAnimationComponent animation = character.GetAnimationComponent();
   animation.SetVariableInt(animation.BindVariableInt("NPC_Speech"), -1);
   SCR_CharacterCommandLoiter current = SCR_CharacterCommandLoiter.Cast(animation.GetCommandScripted());
   if (!current || s_Releasing.Get(actor) == current) return;
   s_Releasing.Set(actor, current);
   // The CPR graph has its own get-up clip. Sending the native gesture exit
   // simultaneously blends a second lower-body transition over the feet.
   if (graph == GRAPH)
   {
    GetGame().GetCallqueue().CallLater(FinishRelease, 400, false, character, current, true);
    return;
   }
   current.StopLoitering(false);
   GetGame().GetCallqueue().CallLater(FinishRelease, 1200, false, character, current, false);
  }
 }
}
