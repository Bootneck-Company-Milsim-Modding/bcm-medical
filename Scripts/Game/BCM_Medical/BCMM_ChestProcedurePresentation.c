// Timed chest-procedure presentation. The treatment reservation owns application and consumption.
modded class SCR_CharacterDamageManagerComponent
{
 [RplProp()] protected int m_BCMMChestProcedureToken;
 [RplProp()] protected int m_BCMMChestProcedureAction;
 [RplProp()] protected bool m_BCMMChestProcedureLeadLeft;
 [RplProp()] protected float m_BCMMChestProcedureDuration;
 [RplProp()] protected WorldTimestamp m_BCMMChestProcedureStart;
 [RplProp()] protected RplId m_BCMMChestProcedurePatient = RplId.Invalid();

 int BCMM_ChestProcedureToken() { return m_BCMMChestProcedureToken; }
 int BCMM_ChestProcedureAction() { return m_BCMMChestProcedureAction; }
 bool BCMM_ChestProcedureLeadLeft() { return m_BCMMChestProcedureLeadLeft; }
 float BCMM_ChestProcedureProgress()
 {
  ChimeraWorld world = ChimeraWorld.CastFrom(GetGame().GetWorld());
  return world.GetServerTimestamp().DiffSeconds(m_BCMMChestProcedureStart) / Math.Max(0.01, m_BCMMChestProcedureDuration);
 }
 IEntity BCMM_ChestProcedurePatient() { return BCMM_BodyBagComponent.Resolve(m_BCMMChestProcedurePatient); }

 void BCMM_BeginChestProcedureVisual(int token, int action, float duration, IEntity patient)
 {
  if (!Replication.IsServer()) return;
  m_BCMMChestProcedureStart = ChimeraWorld.CastFrom(GetGame().GetWorld()).GetServerTimestamp();
  m_BCMMChestProcedureToken = token;
  m_BCMMChestProcedureAction = action;
  m_BCMMChestProcedureLeadLeft = BCMM_PreferLeftChestHand(patient);
  m_BCMMChestProcedureDuration = duration;
  m_BCMMChestProcedurePatient = BCMM_BodyBagComponent.Id(patient);
  Replication.BumpMe();
 }

 protected bool BCMM_PreferLeftChestHand(IEntity patient)
 {
  IEntity actor = GetOwner();
  Animation skeleton = actor.GetAnimation();
  Animation targetRig = patient.GetAnimation();
  vector actorFrame[4], targetFrame[4], torso[4];
  vector leftArm[4], rightArm[4], leftKnee[4], rightKnee[4];
  if (!skeleton || !targetRig || !targetRig.GetBoneMatrix(targetRig.GetBoneIndex("Spine4"),torso)
   || !skeleton.GetBoneMatrix(skeleton.GetBoneIndex("LeftArm"),leftArm)
   || !skeleton.GetBoneMatrix(skeleton.GetBoneIndex("RightArm"),rightArm)
   || !skeleton.GetBoneMatrix(skeleton.GetBoneIndex("LeftKnee"),leftKnee)
   || !skeleton.GetBoneMatrix(skeleton.GetBoneIndex("RightKnee"),rightKnee)) return false;
  actor.GetWorldTransform(actorFrame);
  patient.GetWorldTransform(targetFrame);
  vector work = BCMM_GripMath.InversePoint(actorFrame, BCMM_GripMath.Point(targetFrame,torso[3]));
  vector lateral = BCMM_GripMath.Unit(leftArm[3] - rightArm[3]);
  vector leftPath = leftArm[3] + lateral * 0.12;
  vector rightPath = rightArm[3] - lateral * 0.12;
  float leftClearance = Math.Min(BCMM_ChestProcedurePresentation.PointToSegment(leftKnee[3],leftPath,work),
   BCMM_ChestProcedurePresentation.PointToSegment(rightKnee[3],leftPath,work));
  float rightClearance = Math.Min(BCMM_ChestProcedurePresentation.PointToSegment(leftKnee[3],rightPath,work),
   BCMM_ChestProcedurePresentation.PointToSegment(rightKnee[3],rightPath,work));
  float leftCost = vector.Distance(leftArm[3],work) + Math.Max(0,0.22-leftClearance) * 2;
  float rightCost = vector.Distance(rightArm[3],work) + Math.Max(0,0.22-rightClearance) * 2;
  return leftCost + 0.025 < rightCost;
 }


 void BCMM_EndChestProcedureVisual(int token)
 {
  if (!Replication.IsServer() || m_BCMMChestProcedureToken != token) return;
  m_BCMMChestProcedureToken = 0;
  m_BCMMChestProcedurePatient = RplId.Invalid();
  Replication.BumpMe();
 }
}


enum BCMM_ChestVisualPhase
{
 NONE,
 FLAT_SEAL,
 FAST_IO_APPLICATOR,
 FAST1_COVERED,
 FAST1_LIFT_COVER
}
class BCMM_ChestProcedurePresentation
{
 protected const ResourceName SEAL = "{67BC1170BA800011}Prefabs/MedicalVisuals/BCMM_FlatChestSeal.et";
 protected const ResourceName APPLICATOR = "{67BC1170BA800012}Prefabs/MedicalVisuals/BCMM_FastIOApplicatorVisual.et";
 protected const ResourceName COVER = "{67BC1170BA800013}Prefabs/MedicalVisuals/BCMM_FastIOCover.et";
 protected const ResourceName COVERED = "{6AB4B3F3FD21EA46}Prefabs/MedicalVisuals/BCMM_AppliedFastIO.et";
 static const ResourceName UNCOVERED = "{67BC1170BA800014}Prefabs/MedicalVisuals/BCMM_FastIOUncovered.et";
 protected IEntity m_HandProp;
 protected IEntity m_MountedProp;
 protected ResourceName m_HandPrefab;
 protected ResourceName m_MountedPrefab;
 protected int m_Token;
 protected BCMM_ChestVisualPhase m_Phase;
 protected bool m_UseLeft;
 protected float m_LeadPinch;
 protected vector m_DrawWrist;
 protected bool m_DrawCaptured;
 protected ResourceName m_HeldPrefab;
 protected vector m_HeldFrame[4];
 protected vector m_GripTarget;
 protected float m_FollowHand;
 protected float m_ToolRoll;
 protected float m_Stow;
 protected vector m_Pouch;

 int Phase() { return m_Phase; }

 bool DrivesHand(bool left) { return left == m_UseLeft; }
 float Pinch() { return m_LeadPinch; }
 vector ApplicatorAxis() { return m_HeldFrame[0]; }

 protected void Hold(ResourceName prefab, vector origin, vector x, vector y, vector z, vector grip, float follow)
 {
  m_HeldPrefab = prefab;
  m_HeldFrame[0] = x; m_HeldFrame[1] = y; m_HeldFrame[2] = z; m_HeldFrame[3] = origin;
  m_GripTarget = grip;
  m_FollowHand = follow;
 }

 // Use the solved contact after wrist limits, reach limits and blending have been applied.
 void PlaceHeldProp(vector medic[4], vector hand[4], vector contact)
 {
  if (m_HeldPrefab.IsEmpty()) return;
  vector grip = BCMM_GripMath.Point(medic,BCMM_GripMath.Point(hand,contact));
  vector x = m_HeldFrame[0], y = m_HeldFrame[1], z = m_HeldFrame[2];
  vector origin = m_HeldFrame[3] + (grip-m_GripTarget)*m_FollowHand;
  if (m_HeldPrefab == APPLICATOR)
  {
   vector acrossPalm = BCMM_GripMath.Direction(medic,hand[0]);
   if (vector.Dot(acrossPalm,x) < 0) acrossPalm = -acrossPalm;
   vector axis = BCMM_GripMath.Unit(x*(1-m_ToolRoll) + acrossPalm*m_ToolRoll);
   y = BCMM_GripMath.Unit(y-axis*vector.Dot(y,axis));
   z = BCMM_GripMath.Unit(BCMM_GripMath.Cross(axis,y));
   x = axis;
   // The handle's midpoint is +0.025 m along the original mesh's shaft.
   origin = grip-x*0.025;
  }
  origin = origin*(1-m_Stow) + m_Pouch*m_Stow;
  Show(m_HandProp,m_HandPrefab,m_HeldPrefab,origin,x,y,z);
 }

 static float PointToSegment(vector point, vector start, vector end)
 {
  vector axis = end-start;
  float progress = Math.Clamp(vector.Dot(point-start,axis) / Math.Max(axis.LengthSq(),0.00001),0,1);
  return vector.Distance(point,start+axis*progress);
 }

 protected float Ease(float value)
 {
  value = Math.Clamp(value,0,1);
  return value*value*(3-2*value);
 }

 protected vector DrawArc(float progress, vector start, vector end, vector up, vector outward)
 {
  float arc = 4*progress*(1-progress);
  return start*(1-progress) + end*progress + (up*0.12 + outward*0.06)*arc;
 }

 protected vector WristDraw(vector medic[4])
 {
  return BCMM_GripMath.Point(medic,m_DrawWrist);
 }

 void Clear()
 {
  Show(m_HandProp, m_HandPrefab, string.Empty, vector.Zero);
  Show(m_MountedProp, m_MountedPrefab, string.Empty, vector.Zero);
  m_Token = 0;
  m_DrawCaptured = false;
  m_HeldPrefab = string.Empty;
  m_Phase = BCMM_ChestVisualPhase.NONE;
 }

 protected void Show(inout IEntity prop, inout ResourceName previous, ResourceName prefab, vector origin, vector x = "1 0 0", vector y = "0 1 0", vector z = "0 0 1")
 {
  if (prop && previous != prefab)
  {
   SCR_EntityHelper.DeleteEntityAndChildren(prop);
   prop = null;
  }
  if (prefab.IsEmpty()) return;
  vector frame[4];
  frame[0] = x; frame[1] = y; frame[2] = z; frame[3] = origin;
  if (!prop)
  {
   Resource template = Resource.Load(prefab);
   if (!template || !template.IsValid()) return;
   EntitySpawnParams spawn = new EntitySpawnParams();
   spawn.TransformMode = ETransformMode.WORLD;
   for (int i = 0; i < 4; i++) spawn.Transform[i] = frame[i];
   prop = GetGame().SpawnEntityPrefab(template, GetGame().GetWorld(), spawn);
   previous = prefab;
  }
  if (prop)
  {
   prop.SetWorldTransform(frame);
   prop.Update();
  }
 }

 bool Update(IEntity actor, SCR_CharacterDamageManagerComponent medical, vector frame[4], out vector left, out vector right, out vector leftNormal, out vector rightNormal)
 {
  int token = medical.BCMM_ChestProcedureToken();
  if (m_Token != token)
  {
   Clear();
   m_Token = token;
  }
  float progress = medical.BCMM_ChestProcedureProgress();
  if (progress > 1.10) { Clear(); m_Token = token; return false; }
  progress = Math.Clamp(progress, 0, 1);
  vector across = frame[0];
  vector normal = frame[1];
  vector top = frame[2];
  vector anchor = frame[3];
  vector medic[4];
  actor.GetWorldTransform(medic);
  // Pair the two contact points with the actual shoulders so crossed approaches stay uncrossed.
  vector leftShoulder[4], rightShoulder[4];
  Animation skeleton = actor.GetAnimation();
  if (!skeleton || !skeleton.GetBoneMatrix(skeleton.GetBoneIndex("LeftArm"), leftShoulder)
   || !skeleton.GetBoneMatrix(skeleton.GetBoneIndex("RightArm"), rightShoulder)) return false;
  vector lateral = BCMM_GripMath.Direction(medic, leftShoulder[3] - rightShoulder[3]);
  lateral -= normal * vector.Dot(lateral, normal);
  lateral = BCMM_GripMath.Unit(lateral);
  m_UseLeft = medical.BCMM_ChestProcedureLeadLeft();
  float handSide = -1;
  if (m_UseLeft) handSide = 1;
  vector handOut = lateral * handSide;
  m_Stow = 0;
  m_HeldPrefab = string.Empty;
  if (!m_DrawCaptured)
  {
   string wristName = "RightHand";
   if (m_UseLeft) wristName = "LeftHand";
   vector wrist[4];
   if (!skeleton.GetBoneMatrix(skeleton.GetBoneIndex(wristName),wrist)) return false;
   m_DrawWrist = wrist[3] + Vector(handSide*0.046,0.047,0.075);
   m_DrawCaptured = true;
  }
  m_Pouch = WristDraw(medic) - handOut*0.135 + medic[1]*0.09;

  if (medical.BCMM_ChestProcedureAction() != BCMM_EquipmentProcedure.INSERT_IO)
  {
   m_Phase = BCMM_ChestVisualPhase.FLAT_SEAL;
   m_LeadPinch = 0;
   float draw = Ease(progress / 0.18);
   float approach = Ease((progress - 0.18) / 0.39);
   float press = Ease((progress - 0.58) / 0.19);
   float smooth = Ease((progress - 0.77) / 0.20);
   vector initialNormal = BCMM_GripMath.Unit(normal+top*0.67);
   vector ready = anchor + normal*0.149 + handOut*0.055 + initialNormal*0.027;
   vector prep = DrawArc(draw,WristDraw(medic),ready,medic[1],handOut);
   vector sheetNormal = BCMM_GripMath.Unit(normal + top * ((1-approach)*0.67));
   vector sheetTop = BCMM_GripMath.Unit(BCMM_GripMath.Cross(across,sheetNormal));
   float release = Ease((progress-0.88)/0.12);
   vector sheet = anchor + normal*(0.021*(1-press) + (1-approach)*0.128);
   float edge = 0.055 - 0.038*press + 0.055*smooth;
   if (progress < 0.18) sheet = prep - handOut*edge - sheetNormal*0.027;
   vector hand = sheet + handOut*edge + sheetNormal*0.027;
   m_LeadPinch = 1-Ease((progress-0.36)/0.19);
   Hold(SEAL,sheet,across,sheetNormal,sheetTop,hand,1-Ease((progress-0.32)/0.23));
   hand = DrawArc(release,hand,WristDraw(medic),normal,handOut);
   left = hand;
   right = hand;
   leftNormal = sheetNormal;
   rightNormal = sheetNormal;
   return true;
  }

  vector away = anchor - actor.GetOrigin();
  away -= normal * vector.Dot(away,normal);
  if (away.LengthSq() > 0.008) away = BCMM_GripMath.Unit(away);
  else away = vector.Zero;
  vector working;
  vector palmNormal = normal;
  m_LeadPinch = 0;
  if (progress < 0.56)
  {
   m_Phase = BCMM_ChestVisualPhase.FAST_IO_APPLICATOR;
   float draw = Ease(progress / 0.17);
   float press = Ease((progress - 0.17) / 0.24);
   float withdraw = Ease((progress - 0.42) / 0.05);
   float returnToPouch = Ease((progress - 0.47) / 0.09);
   vector ready = anchor + normal*0.20 + away*0.085;
   vector pocket = m_Pouch + handOut*0.088;
   working = anchor + normal*(0.20 - 0.10*press + 0.083*withdraw) + away*(0.085*(1-press));
   if (progress < 0.17) working = DrawArc(draw,pocket,ready,medic[1],handOut);
   if (withdraw > 0)
   {
    Show(m_MountedProp, m_MountedPrefab, COVERED, anchor, across, normal, top);
    working = DrawArc(returnToPouch,working,pocket,normal,handOut);
   }
   // The original applicator has its needle at local -X and its handle at +X.
   vector toolAxis = BCMM_GripMath.Unit(normal - away*(withdraw*0.6 + (1-draw)*0.45));
   vector toolAcross = BCMM_GripMath.Unit(across - toolAxis*vector.Dot(across,toolAxis));
   vector toolUp = BCMM_GripMath.Unit(BCMM_GripMath.Cross(toolAxis,toolAcross));
   m_ToolRoll = Math.Max(1-Ease((progress-0.18)/0.16),Ease((progress-0.43)/0.06))*0.86;
   m_Stow = Math.Max(1-Ease(progress/0.055),Ease((progress-0.525)/0.035));
   m_LeadPinch = 1-m_Stow;
   Hold(APPLICATOR,working,toolAxis,toolAcross,toolUp,working,1);
   palmNormal = handOut;
  }
  else if (progress < 0.70)
  {
   m_Phase = BCMM_ChestVisualPhase.FAST1_COVERED;
   float transfer = Ease((progress - 0.56) / 0.12);
   Show(m_HandProp, m_HandPrefab, string.Empty, vector.Zero);
   Show(m_MountedProp, m_MountedPrefab, COVERED, anchor, across, normal, top);
   vector pocketStart = m_Pouch + handOut*0.088;
   vector coverGrip = anchor + normal*0.022 + handOut*0.026;
   working = DrawArc(transfer,pocketStart,coverGrip,normal,handOut);
   palmNormal = BCMM_GripMath.Unit(handOut * (1 - transfer) + normal * transfer);
   m_LeadPinch = transfer;
  }
  else
  {
   m_Phase = BCMM_ChestVisualPhase.FAST1_LIFT_COVER;
   float pull = Ease((progress - 0.70) / 0.14);
   float lift = Ease(pull / 0.56);
   float sweep = Ease((pull - 0.24) / 0.76);
   vector cap = anchor + normal * (lift * 0.22) + handOut * (sweep * 0.074) + away * (sweep * 0.086);
   vector tilt = BCMM_GripMath.Unit(normal + top * pull * 0.69);
   vector capTop = BCMM_GripMath.Unit(BCMM_GripMath.Cross(across, tilt));
   vector coverGrip = cap + tilt*0.022 + handOut*0.026;
   float returnCover = Ease((progress-0.84)/0.15);
   working = DrawArc(returnCover,coverGrip,m_Pouch+handOut*0.088,normal,handOut);
   palmNormal = tilt;
   m_LeadPinch = 1;
   Show(m_MountedProp, m_MountedPrefab, UNCOVERED, anchor, across, normal, top);
   m_Stow = Ease((progress-0.95)/0.04);
   Hold(COVER,cap+(working-coverGrip),across,tilt,capTop,working,1-Ease((0.74-progress)/0.04));
  }
  left = working;
  right = working;
  leftNormal = palmNormal;
  rightNormal = palmNormal;
  return true;
 }
}

