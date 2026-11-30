// Original BCM procedural arm animation. Native locomotion and medical authority remain unchanged.
class BCMM_GripLiveBone
{
 string Name;string Parent;int Index;int ParentIndex;
 vector Matrix[4];vector Local[4];vector Goal[4];vector Final[4];
 bool Captured;bool Planned;bool HasGoal;bool HasLocalGoal;
 void BCMM_GripLiveBone(string name,int index) { Name=name;Index=index;Parent=BCMM_GripPoseData.Parent(name); }
}
class BCMM_GripMath
{
 static vector Cross(vector a,vector b) { return Vector(a[1]*b[2]-a[2]*b[1],a[2]*b[0]-a[0]*b[2],a[0]*b[1]-a[1]*b[0]); }
 static vector Direction(vector m[4],vector v) { return m[0]*v[0]+m[1]*v[1]+m[2]*v[2]; }
 static vector Point(vector m[4],vector v) { return m[3]+Direction(m,v); }
 static vector InverseDirection(vector m[4],vector v) { return Vector(vector.Dot(v,m[0]),vector.Dot(v,m[1]),vector.Dot(v,m[2])); }
 static vector InversePoint(vector m[4],vector v) { return InverseDirection(m,v-m[3]); }
 static vector Unit(vector v) { float n=v.Length(); if(n<0.00001) { return "0 1 0"; } return v/n; }
 static vector Rotate(vector value,vector from,vector to)
 {
  from=Unit(from);to=Unit(to);float c=Math.Clamp(vector.Dot(from,to),-1,1);
  vector cross=BCMM_GripMath.Cross(from,to);float sine=cross.Length();
  if(sine<0.00001)
  {
   if(c>0) { return value; }
   vector axis=BCMM_GripMath.Cross(from,"0 1 0");if(axis.LengthSq()<0.0001) { axis=BCMM_GripMath.Cross(from,"1 0 0"); }
   axis=Unit(axis);return axis*(2*vector.Dot(axis,value))-value;
  }
  vector axis=cross/sine;
  return value*c+BCMM_GripMath.Cross(axis,value)*sine+axis*vector.Dot(axis,value)*(1-c);
 }
 static bool Invert(vector m[4],out vector result[4])
 {
  vector a=Cross(m[1],m[2]);float determinant=vector.Dot(m[0],a);
  if(!(Math.AbsFloat(determinant)>0.000001 && Math.AbsFloat(determinant)<1000)) { return false; }
  vector b=Cross(m[2],m[0])/determinant;vector c=Cross(m[0],m[1])/determinant;a=a/determinant;
  result[0]=Vector(a[0],b[0],c[0]);result[1]=Vector(a[1],b[1],c[1]);result[2]=Vector(a[2],b[2],c[2]);
  result[3]=-Direction(result,m[3]);return true;
 }
 static void Compose(vector a[4],vector b[4],out vector result[4])
 {
  for(int i=0;i<3;i++) { result[i]=Direction(a,b[i]); }
  result[3]=Point(a,b[3]);
 }
 static void Blend(vector a[4],vector b[4],float weight,out vector result[4])
 {
  result[0]=Unit(a[0]*(1-weight)+b[0]*weight);
  vector up=a[1]*(1-weight)+b[1]*weight;
  result[2]=Unit(BCMM_GripMath.Cross(result[0],up));result[1]=Unit(BCMM_GripMath.Cross(result[2],result[0]));
  result[3]=a[3]*(1-weight)+b[3]*weight;
 }
}
[ComponentEditorProps(category:"GameScripted/BCM Medical")]
class BCMM_CharacterPresentationComponentClass:ScriptComponentClass {}
class BCMM_CharacterPresentationComponent:ScriptComponent
{
 protected static ref array<BCMM_CharacterPresentationComponent> s_Active={};
 protected ref array<ref BCMM_GripLiveBone> m_Bones={};
 protected ref array<ref BCMM_GripPoseBone> m_LeftFingers={};
 protected ref array<ref BCMM_GripPoseBone> m_RightFingers={};
 protected vector m_LeftTemplate[4];protected vector m_RightTemplate[4];
 protected vector m_LeftPalm;protected vector m_RightPalm;
 protected vector m_LeftTarget;protected vector m_RightTarget;
 protected vector m_StretcherFrame[4];
 protected float m_GripWeight;
 protected float m_PoseWeight;
 protected int m_MedicalHeadIndex = -1;
 protected vector m_AttentionPoint;
 protected bool m_Initialised;
 protected IEntity m_VentilationProp;
 protected float m_VentilationSupport;
 protected bool m_BVMGrip;
 protected bool m_LeftDriven, m_RightDriven;
 protected int m_ChestGripPhase;
 protected float m_ChestPinch;
 protected float m_MedicalVestWidth, m_MedicalVestDepth;
 protected float m_BVMSqueeze;
 protected bool m_HadMedicalGrip;
 protected vector m_LeftSurface, m_RightSurface, m_MedicalLeft;
 protected vector m_LeftContact, m_RightContact;
 protected vector m_LeftElbowPole, m_RightElbowPole;
 protected ref BCMM_ChestProcedurePresentation m_ChestProcedure = new BCMM_ChestProcedurePresentation();
 protected int m_LeanSpine = -1;
 protected bool m_LeanApplied;
 protected vector m_LeanPivot;
 protected vector m_LeanDirection;
 protected float m_LeanAmount;
 protected float m_SmoothedLean;
 protected vector m_SmoothedLeanDirection;
 protected bool m_NativeTorsoReady;
 protected vector m_NativeSpine[4];
 protected vector m_NativeChest[4];
 protected ref BCMM_AppliedVisuals m_EquipmentVisuals;
 protected bool m_LoggedRawPose;
 protected bool m_ModifiersApplied;
 protected float m_LastPoseTime;
 protected vector m_FirstMovingFoot;
 protected bool m_TrackedFoot;
 protected float m_NativeFootTravel;
 override void OnPostInit(IEntity owner)
 {
  super.OnPostInit(owner);s_Active.Insert(this);m_EquipmentVisuals=new BCMM_AppliedVisuals(owner);
 }
 override protected void OnDelete(IEntity owner)
 {
  if(m_EquipmentVisuals) { m_EquipmentVisuals.Clear(); }
  m_ChestProcedure.Clear();
  s_Active.RemoveItem(this);super.OnDelete(owner);
 }
 static void UpdateAll(float timeSlice)
 {
  foreach (BCMM_CharacterPresentationComponent component : s_Active)
  {
   component.m_VentilationProp = null;
   if (component.m_EquipmentVisuals) component.m_EquipmentVisuals.Update();
  }
  foreach (BCMM_CharacterPresentationComponent casualty : s_Active)
  {
   IEntity prop = casualty.m_EquipmentVisuals.VentilationProp();
   if (!prop) continue;
   IEntity target = casualty.GetOwner();
   if (!target) continue;
   SCR_CharacterDamageManagerComponent medical = SCR_CharacterDamageManagerComponent.Cast(target.FindComponent(SCR_CharacterDamageManagerComponent));
   IEntity medic;
   if (medical) medic = medical.BCMM_VentilationMedic();
   if (!medic) continue;
   BCMM_CharacterPresentationComponent presenter = BCMM_CharacterPresentationComponent.Cast(medic.FindComponent(BCMM_CharacterPresentationComponent));
   if (presenter)
   {
    presenter.m_VentilationProp = prop;
    float approach = BCMM_AppliedVisuals.BVMApproachSeconds(medical.BCMM_VentilationVisualSeconds());
    float support = Math.Clamp((medical.BCMM_VentilationVisualElapsed()-approach*0.24)/Math.Max(0.01,approach*0.66),0,1);
    presenter.m_VentilationSupport = support*support*(3-2*support);
   }
  }
  foreach (BCMM_CharacterPresentationComponent presenter : s_Active)
   if (presenter.GetOwner()) presenter.UpdateFrame(timeSlice);
 }
 protected bool Initialise()
 {
  Animation animation=GetOwner().GetAnimation();if(!animation) { return false; }
  array<string> names={};animation.GetBoneNames(names);
  foreach(string name:names)
  {
   if(name=="LeftShoulder" || name=="RightShoulder" || name.StartsWith("LeftArm") || name.StartsWith("LeftForeArm") || name.StartsWith("LeftHand") || name.StartsWith("RightArm") || name.StartsWith("RightForeArm") || name.StartsWith("RightHand"))
   {
    if(name.Contains("Volume") || name.EndsWith("4") || name.EndsWith("5") || name.Contains("Prop") || name.Contains("Inbetween")) { continue; }
    BCMM_GripLiveBone bone=new BCMM_GripLiveBone(name,animation.GetBoneIndex(name));bone.ParentIndex=animation.GetBoneIndex(bone.Parent);m_Bones.Insert(bone);
   }
  }
  BCMM_GripPoseData.Read(true,m_LeftTemplate,m_LeftPalm,m_LeftFingers);
  BCMM_GripPoseData.Read(false,m_RightTemplate,m_RightPalm,m_RightFingers);
  m_Initialised=true;return true;
 }
 protected BCMM_GripLiveBone Bone(string name)
 {
  foreach(BCMM_GripLiveBone bone:m_Bones) { if(bone.Name==name) { return bone; } }
  return null;
 }
 void UpdateFrame(float timeSlice)
 {
  IEntity owner=GetOwner();
  string developingGrip;
  bool testStretcher = System.GetCLIParam("bcmmGripPresentationCheck", developingGrip);
  if (!m_VentilationProp && !m_HadMedicalGrip && !testStretcher && !m_ChestProcedure.Phase())
  {
   SCR_CharacterDamageManagerComponent medical = SCR_CharacterDamageManagerComponent.Cast(owner.FindComponent(SCR_CharacterDamageManagerComponent));
   if (!medical || !medical.BCMM_ChestProcedureToken()) return;
  }
  if(!m_Initialised && !Initialise()) { return; }
  BCMM_StretcherComponent stretcher;
  if (testStretcher) stretcher = BCMM_StretcherComponent.ForCarrier(owner);
  Animation skeleton = owner.GetAnimation();
  if (!skeleton) return;
  ClearMedicalGaze(skeleton);
  ClearVentilationLean(skeleton);

  m_NativeTorsoReady = false;
  bool medicalGrip = SetChestProcedureTargets();
  if (!medicalGrip && m_VentilationProp) medicalGrip = SetVentilationTargets();
  if (medicalGrip)
  {
   float easing = Math.Clamp(timeSlice * 12,0,1);
   if (m_LeanAmount > 0)
   {
    if (m_SmoothedLeanDirection.LengthSq() < 0.001) m_SmoothedLeanDirection = m_LeanDirection;
    else m_SmoothedLeanDirection = BCMM_GripMath.Unit(m_SmoothedLeanDirection * (1-easing) + m_LeanDirection * easing);
   }
   m_SmoothedLean += (m_LeanAmount-m_SmoothedLean) * easing;
  }
  // Scale the last solved lean and the arms by the same release weight.
  // Reusing the already blended lean here would decay it again every frame.
  if (m_SmoothedLean > 0.001 && (m_NativeTorsoReady || CaptureNativeTorso(skeleton)))
  {
   m_LeanPivot = m_NativeSpine[3];
   m_LeanDirection = m_SmoothedLeanDirection;
   m_LeanAmount = m_SmoothedLean;
  }
  else m_LeanAmount = 0;
  bool active = stretcher && stretcher.IsCarried() && BCMM_TreatmentAccess.Setting("stretcherGripAnimationEnabled") > 0.5;
  m_HadMedicalGrip = medicalGrip || (m_HadMedicalGrip && m_GripWeight > 0);
  float blend=Math.Max(0.05,BCMM_TreatmentAccess.Setting("stretcherGripBlendSeconds"));
  if (m_HadMedicalGrip && !active)
  {
   blend = 0.46;
   if (!medicalGrip) blend = 0.52;
  }
  float step=Math.Clamp(timeSlice,0,0.1)/blend;
  if(active)
  {
   m_GripWeight=Math.Min(1,m_GripWeight+step);
   stretcher.GetOwner().GetWorldTransform(m_StretcherFrame);
   vector carrier[4];owner.GetWorldTransform(carrier);
   Animation animation=owner.GetAnimation();vector shoulder[4];
   if(!animation.GetBoneMatrix(animation.GetBoneIndex("LeftArm"),shoulder)) { return; }
   float leftSide=1;
   if(vector.Dot(BCMM_GripMath.Direction(carrier,shoulder[3]),m_StretcherFrame[0])<0) { leftSide=-1; }
   float end=-1.13;
   if(vector.Dot(owner.GetOrigin()-m_StretcherFrame[3],m_StretcherFrame[2])>0) { end=1.13; }
   m_LeftTarget=BCMM_GripMath.Point(m_StretcherFrame,Vector(leftSide*0.30,0.37,end));
   m_RightTarget=BCMM_GripMath.Point(m_StretcherFrame,Vector(-leftSide*0.30,0.37,end));
  }
  else if (medicalGrip) { m_GripWeight = Math.Min(1, m_GripWeight + step); }
  else { m_GripWeight=Math.Max(0,m_GripWeight-step); }
  if(m_GripWeight<=0)
  {
   if(m_ModifiersApplied) { ClearModifiers(); }
   m_BVMGrip = false;
   m_LeftDriven = false;
   m_RightDriven = false;
   m_ChestGripPhase = BCMM_ChestVisualPhase.NONE;
   m_SmoothedLean = 0;
   m_SmoothedLeanDirection = vector.Zero;
   m_LeftElbowPole = vector.Zero;
   m_RightElbowPole = vector.Zero;
   return;
  }
  if (m_HadMedicalGrip) UpdateMedicalVest();
  m_PoseWeight = m_GripWeight;
  if (m_HadMedicalGrip) m_PoseWeight = m_GripWeight*m_GripWeight*(3-2*m_GripWeight);
  m_LeanAmount *= m_PoseWeight;
  foreach(BCMM_GripLiveBone captured:m_Bones)
  {
   captured.Captured=false;captured.Planned=false;captured.HasGoal=false;captured.HasLocalGoal=false;
   skeleton.GetBoneLocalMatrix(captured.Index,captured.Local);
  }
  foreach(BCMM_GripLiveBone nativeBone:m_Bones) { Capture(nativeBone); }
  if (m_LeanAmount > 0)
  {
   foreach (BCMM_GripLiveBone arm : m_Bones) LeanFrame(arm.Matrix);
  }
  ChimeraCharacter character=ChimeraCharacter.Cast(owner);
  if(active && character && character.GetCharacterController().GetVelocity().Length()>0.15)
  {
   vector foot[4];
   if(skeleton.GetBoneMatrix(skeleton.GetBoneIndex("LeftFoot"),foot))
   {
    if(!m_TrackedFoot) { m_FirstMovingFoot=foot[3];m_TrackedFoot=true; }
    m_NativeFootTravel=Math.Max(m_NativeFootTravel,vector.Distance(m_FirstMovingFoot,foot[3]));
   }
  }
  if (active || m_LeftDriven)
  {
   // The squeezing hand brings the bag in. The support hand joins at the mask.
   float pose = m_PoseWeight;
   if (m_BVMGrip && m_VentilationProp) m_PoseWeight *= m_VentilationSupport;
   ApplyArm(true,m_LeftTarget,m_LeftTemplate,m_LeftPalm,m_LeftFingers);
   m_PoseWeight = pose;
  }
  if (active || m_RightDriven) ApplyArm(false,m_RightTarget,m_RightTemplate,m_RightPalm,m_RightFingers);
  ApplyModifiers();
  if (medicalGrip && m_ChestGripPhase != BCMM_ChestVisualPhase.NONE)
  {
   bool left = m_LeftDriven;
   BCMM_GripLiveBone workingHand = Bone("RightHand");
   vector contact = m_RightContact;
   if (left)
   {
    workingHand = Bone("LeftHand");
    contact = m_LeftContact;
   }
   vector carrier[4];
   owner.GetWorldTransform(carrier);
   if (workingHand && workingHand.Planned) m_ChestProcedure.PlaceHeldProp(carrier,workingHand.Final,contact);
  }
  ApplyVentilationLean(skeleton);
  if (m_HadMedicalGrip) ApplyMedicalGaze(skeleton);
  m_LastPoseTime=owner.GetWorld().GetWorldTime();
 }
 protected bool SetChestProcedureTargets()
 {
  IEntity actor = GetOwner();
  SCR_CharacterDamageManagerComponent medical = SCR_CharacterDamageManagerComponent.Cast(actor.FindComponent(SCR_CharacterDamageManagerComponent));
  if (!medical || !medical.BCMM_ChestProcedureToken())
  {
   if (m_ChestProcedure.Phase()) m_ChestProcedure.Clear();
   return false;
  }
  PlayerController player = GetGame().GetPlayerController();
  IEntity target = medical.BCMM_ChestProcedurePatient();
  int action = medical.BCMM_ChestProcedureAction();
  if (!player || !player.GetControlledEntity() || !target || BCMM_TreatmentAccess.Setting("equipmentVisualsEnabled") < 0.5
   || vector.Distance(player.GetControlledEntity().GetOrigin(), target.GetOrigin()) > BCMM_TreatmentAccess.Setting("equipmentVisualRangeMetres"))
  {
   if (m_ChestProcedure.Phase()) m_ChestProcedure.Clear();
   return false;
  }
  BCMM_CharacterPresentationComponent patient = BCMM_CharacterPresentationComponent.Cast(target.FindComponent(BCMM_CharacterPresentationComponent));
  if (!patient || !patient.m_EquipmentVisuals.ChestProcedureFrame(action, m_StretcherFrame))
  {
   if (m_ChestProcedure.Phase()) m_ChestProcedure.Clear();
   return false;
  }

  vector left, right, leftNormal, rightNormal;
  if (!m_ChestProcedure.Update(actor, medical, m_StretcherFrame, left, right, leftNormal, rightNormal)) return false;
  bool grip = SetMedicalGrip(left,right,leftNormal,rightNormal,m_ChestProcedure.DrivesHand(true),m_ChestProcedure.DrivesHand(false));
  if (grip)
  {
   m_BVMGrip = false;
   m_ChestGripPhase = m_ChestProcedure.Phase();
   m_ChestPinch = m_ChestProcedure.Pinch();
  }
  return grip;
 }

 int ChestProcedurePhase() { return m_ChestProcedure.Phase(); }


 protected bool SetVentilationTargets()
 {
  IEntity owner = GetOwner();
  Animation arms = owner.GetAnimation();
  Animation bvm = m_VentilationProp.GetAnimation();
  vector actor[4], leftShoulder[4], rightShoulder[4], bag[4];
  if (!arms || !bvm) return false;
  if (!arms.GetBoneMatrix(arms.GetBoneIndex("LeftArm"), leftShoulder)) return false;
  if (!arms.GetBoneMatrix(arms.GetBoneIndex("RightArm"), rightShoulder)) return false;
  owner.GetWorldTransform(actor);
  m_VentilationProp.GetWorldTransform(m_StretcherFrame);

  vector left = BCMM_GripMath.Point(actor, leftShoulder[3]);
  vector right = BCMM_GripMath.Point(actor, rightShoulder[3]);
  float supportSide = 1;
  float squeezeSide = 1;
  string squeezeBone = "Bag_Cage_00";
  if (vector.Dot(left - m_StretcherFrame[3], m_StretcherFrame[0]) < 0) supportSide = -1;
  if (vector.Dot(right - m_StretcherFrame[3], m_StretcherFrame[0]) < 0)
  {
   squeezeSide = -1;
   squeezeBone = "Bag_Cage_04";
  }
  if (!bvm.GetBoneMatrix(bvm.GetBoneIndex(squeezeBone), bag)) return false;

  // Brace the near mask rim and follow the near bag wall through its squeeze.
  vector support = BCMM_GripMath.Point(m_StretcherFrame, Vector(supportSide * 0.054, -0.064, -0.087));
  vector squeeze = BCMM_GripMath.Point(m_StretcherFrame, bag[3] + Vector(squeezeSide * 0.009, 0.024, 0.035));
  vector leftNormal = BCMM_GripMath.Unit(m_StretcherFrame[0] * supportSide + m_StretcherFrame[1] * 0.35);
  vector rightNormal = BCMM_GripMath.Unit(m_StretcherFrame[0] * squeezeSide + m_StretcherFrame[1] * 0.28);
  bool grip = SetMedicalGrip(support,squeeze,leftNormal,rightNormal);
  if (grip)
  {
   m_BVMGrip = true;
   m_ChestGripPhase = BCMM_ChestVisualPhase.NONE;
   m_ChestPinch = 0;
   // The hand follows the same animated cage as the squeeze target.
   // The authored X radius goes from 45 mm at rest to 17 mm compressed.
   m_BVMSqueeze = Math.Clamp((0.045-Math.AbsFloat(bag[3][0]))/0.028,0,1);
  }
  return grip;
 }

 protected float MedicalReach(vector left, vector right, vector leftTarget, vector rightTarget, bool driveLeft, bool driveRight)
 {
  float reach = 0;
  if (driveLeft) reach = vector.Distance(left,leftTarget);
  if (driveRight) reach = Math.Max(reach,vector.Distance(right,rightTarget));
  return reach;
 }

 protected bool SetMedicalGrip(vector support, vector squeeze, vector leftNormal, vector rightNormal, bool driveLeft = true, bool driveRight = true)
 {
  IEntity owner = GetOwner();
  Animation arms = owner.GetAnimation();
  vector actor[4], leftShoulder[4], rightShoulder[4];
  if (!arms || !arms.GetBoneMatrix(arms.GetBoneIndex("LeftArm"), leftShoulder)
   || !arms.GetBoneMatrix(arms.GetBoneIndex("RightArm"), rightShoulder)) return false;
  owner.GetWorldTransform(actor);
  vector left = BCMM_GripMath.Point(actor, leftShoulder[3]);
  vector right = BCMM_GripMath.Point(actor, rightShoulder[3]);
  float facing = vector.Dot(actor[2], (support + squeeze) * 0.5 - actor[3]);
  if (facing < -0.22) return false;
  m_LeanAmount = 0;
  ChimeraCharacter character = ChimeraCharacter.Cast(owner);
  if (character && character.GetCharacterController().GetStance() == ECharacterStance.CROUCH && m_StretcherFrame[1][1] > 0.65)
  {
   if (CaptureNativeTorso(arms))
   {
    ReadNativeUpperArm(arms, "Left", leftShoulder);
    ReadNativeUpperArm(arms, "Right", rightShoulder);
    left = BCMM_GripMath.Point(actor, leftShoulder[3]);
    right = BCMM_GripMath.Point(actor, rightShoulder[3]);
    vector toward = BCMM_GripMath.InversePoint(actor, (support+squeeze)*0.5) - m_NativeSpine[3];
    toward[1] = 0;
    if (toward.LengthSq() > 0.015)
    {
     m_LeanPivot = m_NativeSpine[3];
     m_LeanDirection = BCMM_GripMath.Unit(toward);
     float bestReach = MedicalReach(left,right,support,squeeze,driveLeft,driveRight);
     float bestLean = 0;
     for (int candidate = 1; candidate <= 15; candidate++)
     {
      // Preserve the normal crouch when both hands can already reach.
      if (candidate > 6 && bestReach <= 0.60) break;
      if (driveLeft != driveRight && bestReach <= 0.54) break;
      m_LeanAmount = candidate * 0.09;
      vector projectedLeft = BCMM_GripMath.Point(actor, LeanPoint(leftShoulder[3]));
      vector projectedRight = BCMM_GripMath.Point(actor, LeanPoint(rightShoulder[3]));
      float testedReach = MedicalReach(projectedLeft,projectedRight,support,squeeze,driveLeft,driveRight);
      if (testedReach >= bestReach) continue;
      bestReach = testedReach;
      bestLean = m_LeanAmount;
      left = projectedLeft;
      right = projectedRight;
     }
     m_LeanAmount = bestLean;
    }
   }
  }
  // Allow a little movement after contact so a moving prop or settling
  // casualty does not make the pose flicker at the reach boundary.
  float reach = 0.82;
  if (m_HadMedicalGrip && m_GripWeight > 0.5) reach = 0.89;
  if (MedicalReach(left,right,support,squeeze,driveLeft,driveRight) > reach) return false;
  m_LeftDriven = driveLeft;
  m_RightDriven = driveRight;
  m_MedicalLeft = BCMM_GripMath.Unit(leftShoulder[3] - rightShoulder[3]);
  m_AttentionPoint = (support+squeeze)*0.5;
  m_LeftTarget = support;
  m_RightTarget = squeeze;
  m_LeftSurface = leftNormal;
  m_RightSurface = rightNormal;
  return true;
 }

 // Start from native local transforms. The model-space bone matrix can
 // still include the previous frame's cosmetic correction.
 protected bool CaptureNativeTorso(Animation skeleton)
 {
  vector parent[4], local[4], combined[4];
  if (!skeleton.GetBoneMatrix(skeleton.GetBoneIndex("Hips"), parent)) return false;
  for (int i=1; i<=5; i++)
  {
   int index = skeleton.GetBoneIndex("Spine"+i.ToString());
   if (!skeleton.GetBoneLocalMatrix(index, local)) return false;
   BCMM_GripMath.Compose(parent, local, combined);
   for (int row=0; row<4; row++) parent[row] = combined[row];
   if (i==1)
   {
    m_LeanSpine = index;
    for (int spineRow=0; spineRow<4; spineRow++) m_NativeSpine[spineRow] = combined[spineRow];
   }
  }
  for (int chestRow=0; chestRow<4; chestRow++) m_NativeChest[chestRow] = parent[chestRow];
  m_NativeTorsoReady = true;
  return true;
 }

 protected void ReadNativeUpperArm(Animation skeleton, string side, inout vector upperArm[4])
 {
  vector clavicle[4], upperLocal[4], shoulder[4];
  if (!skeleton.GetBoneLocalMatrix(skeleton.GetBoneIndex(side+"Shoulder"), clavicle)) return;
  if (!skeleton.GetBoneLocalMatrix(skeleton.GetBoneIndex(side+"Arm"), upperLocal)) return;
  BCMM_GripMath.Compose(m_NativeChest, clavicle, shoulder);
  BCMM_GripMath.Compose(shoulder, upperLocal, upperArm);
 }

 protected void ReadGripParent(BCMM_GripLiveBone bone, out vector frame[4])
 {
  if (m_NativeTorsoReady && bone.Parent == "Spine5")
  {
   for (int row=0; row<4; row++) frame[row] = m_NativeChest[row];
   return;
  }
  GetOwner().GetAnimation().GetBoneMatrix(bone.ParentIndex, frame);
 }

 protected vector LeanVector(vector direction)
 {
  vector up = BCMM_GripMath.Unit(Vector(0, 1, 0) + m_LeanDirection*m_LeanAmount);
  return BCMM_GripMath.Rotate(direction, "0 1 0", up);
 }

 protected vector LeanPoint(vector position)
 {
  return m_LeanPivot + LeanVector(position - m_LeanPivot);
 }

 protected void LeanFrame(inout vector frame[4])
 {
  if (m_LeanAmount <= 0) return;
  for (int i = 0; i < 3; i++) frame[i] = LeanVector(frame[i]);
  frame[3] = LeanPoint(frame[3]);
 }

 protected void ApplyVentilationLean(Animation skeleton)
 {
  if (m_LeanAmount <= 0) return;
  vector goal[4], inverse[4], modifier[4];
  if (!m_NativeTorsoReady || !BCMM_GripMath.Invert(m_NativeSpine, inverse)) return;
  for (int row = 0; row < 4; row++) goal[row] = m_NativeSpine[row];
  LeanFrame(goal);
  BCMM_GripMath.Compose(inverse, goal, modifier);
  m_LeanApplied = skeleton.SetBoneMatrix(GetOwner(), m_LeanSpine, modifier);
 }

 protected void ClearVentilationLean(Animation skeleton)
 {
  if (!m_LeanApplied) return;
  vector identity[4];
  Math3D.MatrixIdentity4(identity);
  skeleton.SetBoneMatrix(GetOwner(), m_LeanSpine, identity);
  m_LeanApplied = false;
 }

 protected void Capture(BCMM_GripLiveBone bone)
 {
  if(bone.Captured) { return; }
  vector parent[4];BCMM_GripLiveBone ancestor=Bone(bone.Parent);
  if(ancestor) { Capture(ancestor);for(int i=0;i<4;i++) { parent[i]=ancestor.Matrix[i]; } }
  else { ReadGripParent(bone,parent); }
  BCMM_GripMath.Compose(parent,bone.Local,bone.Matrix);bone.Captured=true;
 }
 protected void Plan(BCMM_GripLiveBone bone)
 {
  if(bone.Planned) { return; }
  vector parent[4];BCMM_GripLiveBone ancestor=Bone(bone.Parent);
  if(ancestor) { Plan(ancestor);for(int i=0;i<4;i++) { parent[i]=ancestor.Final[i]; } }
  else { ReadGripParent(bone,parent);LeanFrame(parent); }
  if (bone.HasLocalGoal) BCMM_GripMath.Compose(parent, bone.Goal, bone.Final);
  else if(bone.HasGoal) { for(int j=0;j<4;j++) { bone.Final[j]=bone.Goal[j]; } }
  else { BCMM_GripMath.Compose(parent,bone.Local,bone.Final); }
  bone.Planned=true;
 }
 protected void ClearModifiers()
 {
  vector identity[4];Math3D.MatrixIdentity4(identity);
  foreach(BCMM_GripLiveBone bone:m_Bones) { GetOwner().GetAnimation().SetBoneMatrix(GetOwner(),bone.Index,identity); }
  m_ModifiersApplied=false;
 }
 protected void ApplyModifiers()
 {
  Animation skeleton=GetOwner().GetAnimation();vector identity[4];Math3D.MatrixIdentity4(identity);
  foreach(BCMM_GripLiveBone bone:m_Bones)
  {
   if(!bone.HasGoal) { skeleton.SetBoneMatrix(GetOwner(),bone.Index,identity);continue; }
   Plan(bone);vector parent[4];BCMM_GripLiveBone ancestor=Bone(bone.Parent);
   if(ancestor) { Plan(ancestor);for(int i=0;i<4;i++) { parent[i]=ancestor.Final[i]; } }
   else { ReadGripParent(bone,parent);LeanFrame(parent); }
   vector inverseParent[4];vector inverseLocal[4];vector desiredLocal[4];vector modifier[4];
   if(!BCMM_GripMath.Invert(parent,inverseParent) || !BCMM_GripMath.Invert(bone.Local,inverseLocal)) { skeleton.SetBoneMatrix(GetOwner(),bone.Index,identity);continue; }
   BCMM_GripMath.Compose(inverseParent,bone.Final,desiredLocal);BCMM_GripMath.Compose(inverseLocal,desiredLocal,modifier);
   float distance=modifier[3].LengthSq();
   if(!(distance>=0 && distance<4)) { skeleton.SetBoneMatrix(GetOwner(),bone.Index,identity);continue; }
   skeleton.SetBoneMatrix(GetOwner(),bone.Index,modifier);
  }
  m_ModifiersApplied=true;
 }
 protected void Write(BCMM_GripLiveBone bone,vector target[4],float weight=-1)
 {
  if(!bone) { return; }
  if (weight < 0) weight = m_GripWeight;
  BCMM_GripMath.Blend(bone.Matrix,target,weight,bone.Goal);bone.HasGoal=true;
 }
 protected float SegmentClearance(vector start, vector end, vector point)
 {
  vector axis = end - start;
  float fraction = Math.Clamp(vector.Dot(point - start, axis) / Math.Max(axis.LengthSq(), 0.00001), 0, 1);
  return vector.Distance(start + axis * fraction, point);
 }

 protected float ArmClearance(vector shoulder, vector elbow, vector wrist, vector point)
 {
  return Math.Min(SegmentClearance(shoulder, elbow, point), SegmentClearance(elbow, wrist, point));
 }

 protected float TorsoOverlap(vector point, vector centre, vector lateral, vector up, vector forward)
 {
  vector delta = point-centre;
  float side = m_MedicalVestWidth - Math.AbsFloat(vector.Dot(delta,lateral));
  float height = vector.Dot(delta,up);
  float depth = vector.Dot(delta,forward);
  float vertical = Math.Min(height+0.36,0.085-height);
  float front = Math.Min(depth+0.14,m_MedicalVestDepth-depth);
  return Math.Max(0,Math.Min(side,Math.Min(vertical,front)));
 }

 protected float ArmTorsoOverlap(vector shoulder, vector elbow, vector wrist, vector centre, vector lateral, vector up, vector forward)
 {
  float overlap = 0;
  for (int sample = 0; sample <= 4; sample++)
  {
   float fraction = sample * 0.25;
   vector upperPoint = shoulder + (elbow-shoulder)*(0.41 + fraction*0.59);
   vector lowerPoint = elbow + (wrist-elbow)*fraction;
   overlap = Math.Max(overlap,TorsoOverlap(upperPoint,centre,lateral,up,forward));
   overlap = Math.Max(overlap,TorsoOverlap(lowerPoint,centre,lateral,up,forward));
  }
  return overlap;
 }

 protected void UpdateMedicalVest()
 {
  m_MedicalVestWidth = 0.18;
  m_MedicalVestDepth = 0.20;
  if (!m_EquipmentVisuals.HasChestLoadout()) return;
  m_MedicalVestWidth = 0.23;
  m_MedicalVestDepth = 0.30;
 }


 protected vector ChooseMedicalElbow(bool left, vector shoulder, vector wrist, vector direction, float along, float bend, bool commitPole)
 {
  vector lateral = m_MedicalLeft;
  if (!left) lateral = -lateral;
  vector pole = lateral - direction * vector.Dot(lateral, direction);
  if (pole.LengthSq() < 0.0001) pole = BCMM_GripMath.Cross(direction, "0 1 0");
  if (pole.LengthSq() < 0.0001) pole = BCMM_GripMath.Cross(direction, "0 0 1");
  pole = BCMM_GripMath.Unit(pole);
  vector perpendicular = BCMM_GripMath.Cross(direction, pole);
  vector middle = shoulder + direction * along;
  Animation skeleton = GetOwner().GetAnimation();
  vector rightKnee[4], leftKnee[4], chest[4], lowerSpine[4];
  if (!skeleton.GetBoneMatrix(skeleton.GetBoneIndex("RightKnee"), rightKnee)
   || !skeleton.GetBoneMatrix(skeleton.GetBoneIndex("LeftKnee"), leftKnee)
   || !skeleton.GetBoneMatrix(skeleton.GetBoneIndex("Spine4"), chest)
   || !skeleton.GetBoneMatrix(skeleton.GetBoneIndex("Spine2"), lowerSpine)) return middle + pole * bend;
  vector up = BCMM_GripMath.Unit(chest[3]-lowerSpine[3]);
  vector chestSide = m_MedicalLeft;
  vector forward = BCMM_GripMath.Unit(BCMM_GripMath.Cross(chestSide,up));
  if (vector.Dot(forward,"0 0 1") < 0) forward = -forward;
  if (m_NativeTorsoReady)
  {
   up = LeanVector(BCMM_GripMath.Unit(m_NativeChest[3]-m_NativeSpine[3]));
   chestSide = LeanVector(m_MedicalLeft);
   forward = BCMM_GripMath.Unit(BCMM_GripMath.Cross(chestSide,up));
   if (vector.Dot(forward,LeanVector("0 0 1")) < 0) forward = -forward;
   chest[3] = LeanPoint(m_NativeSpine[3] * 0.24 + m_NativeChest[3] * 0.76);
  }
  chestSide = BCMM_GripMath.Unit(BCMM_GripMath.Cross(up,forward));

  vector best = pole;
  float lowest = 100;
  // Compare arcs around the full reach axis. Prefer the outboard solution unless a joint needs to pass around the raised knee. The skin and armour
  // are visual meshes, so use the rig's knees and upper chest for clearance.
  for (int step = -7; step <= 7; step++)
  {
   float angle = step * 0.36;
   vector candidate = pole * Math.Cos(angle) + perpendicular * Math.Sin(angle);
   vector elbow = middle + candidate * bend;
   float rightGap = ArmClearance(shoulder, elbow, wrist, rightKnee[3]);
   float leftGap = ArmClearance(shoulder, elbow, wrist, leftKnee[3]);
   float torsoOverlap = ArmTorsoOverlap(shoulder,elbow,wrist,chest[3],chestSide,up,forward);
   float cost = Math.Max(0, 0.145-rightGap)*4.5 + Math.Max(0, 0.145-leftGap)*4.5
    + torsoOverlap * 10 + Math.AbsFloat(angle)*0.022;
   if (cost >= lowest) continue;
   best = candidate;
   lowest = cost;
  }
  vector previous = m_RightElbowPole;
  if (left) previous = m_LeftElbowPole;
  previous -= direction * vector.Dot(previous,direction);
  if (previous.LengthSq() > 0.01)
  {
   vector eased = BCMM_GripMath.Unit(BCMM_GripMath.Unit(previous)*0.65 + best*0.35);
   float easedOverlap = ArmTorsoOverlap(shoulder,middle+eased*bend,wrist,chest[3],chestSide,up,forward);
   float bestOverlap = ArmTorsoOverlap(shoulder,middle+best*bend,wrist,chest[3],chestSide,up,forward);
   if (easedOverlap <= bestOverlap + 0.01) best = eased;
  }
  if (commitPole)
  {
   if (left) m_LeftElbowPole = best;
   else m_RightElbowPole = best;
  }
  return middle + best * bend;
 }

 protected void LimitMedicalWrist(bool left, vector elbow, vector wrist, inout vector frame[4])
 {
  vector forearm = BCMM_GripMath.Unit(wrist-elbow);
  vector fingers = frame[1];
  if (!left) fingers = -fingers;
  float alignment = vector.Dot(fingers, forearm);
  if (alignment >= 0.72) return;
  vector sideways = fingers - forearm * alignment;
  if (sideways.LengthSq() < 0.0001)
   sideways = BCMM_GripMath.Cross(forearm, frame[0]);
  vector limited = forearm*0.72 + BCMM_GripMath.Unit(sideways)*0.694;
  for (int row = 0; row < 3; row++)
   frame[row] = BCMM_GripMath.Rotate(frame[row], fingers, limited);
 }


 protected void ClearMedicalGaze(Animation skeleton)
 {
  if (m_MedicalHeadIndex < 0) return;
  vector identity[4];
  Math3D.MatrixIdentity4(identity);
  skeleton.SetBoneMatrix(GetOwner(),m_MedicalHeadIndex,identity);
  m_MedicalHeadIndex = -1;
 }

 protected void ApplyMedicalGaze(Animation skeleton)
 {
  IEntity medic = GetOwner();
  PlayerController player = GetGame().GetPlayerController();
  ChimeraCharacter character = ChimeraCharacter.Cast(medic);
  if (player && player.GetControlledEntity() == medic && character && !character.GetCharacterController().IsInThirdPersonView()) return;

  vector head[4], leftEye[4], rightEye[4], lip[4], actor[4];
  int headIndex = skeleton.GetBoneIndex("Head");
  if (!skeleton.GetBoneMatrix(headIndex,head)) return;
  medic.GetWorldTransform(actor);
  vector eyes = head[3] + head[1]*0.047;
  vector forward = -head[2];
  // Distant characters can omit the facial bones. The head still has a
  // valid skeletal forward axis at those animation levels of detail.
  if (skeleton.GetBoneMatrix(skeleton.GetBoneIndex("EyeLeft"),leftEye)
   && skeleton.GetBoneMatrix(skeleton.GetBoneIndex("EyeRight"),rightEye)
   && skeleton.GetBoneMatrix(skeleton.GetBoneIndex("FacialLipUpperMiddle"),lip))
  {
   eyes = (leftEye[3]+rightEye[3])*0.5;
   forward = BCMM_GripMath.Unit(BCMM_GripMath.Cross(leftEye[3]-rightEye[3],eyes-lip[3]));
  }
  if (vector.Dot(forward,"0 0 1") < 0) forward = -forward;

  vector wanted = BCMM_GripMath.InversePoint(actor,m_AttentionPoint) - eyes;
  if (wanted.LengthSq() < 0.01) return;
  wanted = BCMM_GripMath.Unit(wanted);
  float angle = Math.Acos(Math.Clamp(vector.Dot(forward,wanted),-1,1));
  if (angle < 0.02) return;
  float weight = m_PoseWeight * Math.Min(1,0.73 / angle);
  vector limited = BCMM_GripMath.Unit(forward*(1-weight)+wanted*weight);
  vector goal[4], inverse[4], modifier[4];
  if (!BCMM_GripMath.Invert(head,inverse)) return;
  for (int index = 0; index < 3; index++) goal[index] = BCMM_GripMath.Rotate(head[index],forward,limited);
  goal[3] = head[3];
  BCMM_GripMath.Compose(inverse,goal,modifier);
  if (skeleton.SetBoneMatrix(medic,headIndex,modifier)) m_MedicalHeadIndex = headIndex;
 }


 protected void ApplyArm(bool left,vector palmTarget,vector template[4],vector palmOffset,notnull array<ref BCMM_GripPoseBone> fingers)
 {
  string prefix="Right";if(left) { prefix="Left"; }
  BCMM_GripLiveBone upper=Bone(prefix+"Arm");BCMM_GripLiveBone fore=Bone(prefix+"ForeArm");BCMM_GripLiveBone hand=Bone(prefix+"Hand");
  if(!upper || !fore || !hand) { return; }
  vector carrier[4];GetOwner().GetWorldTransform(carrier);
  vector handGoal[4];
  if (m_HadMedicalGrip)
  {
   vector surfaceNormal = m_RightSurface;
   if (left) surfaceNormal = m_LeftSurface;
   vector outward = BCMM_GripMath.InverseDirection(carrier, surfaceNormal);
   vector reach = BCMM_GripMath.Unit(BCMM_GripMath.InversePoint(carrier, palmTarget) - fore.Matrix[3]);
   vector tangent = reach - outward * vector.Dot(reach, outward);
   if (tangent.LengthSq() < 0.0225)
   {
    tangent = "0 0 1";
    tangent -= outward * vector.Dot(tangent, outward);
    if (tangent.LengthSq() < 0.0225)
    {
     tangent = BCMM_GripMath.InverseDirection(carrier, m_StretcherFrame[2]);
     tangent -= outward * vector.Dot(tangent, outward);
    }
   }
   float reachWeight = 0.58;
   if (m_ChestGripPhase == BCMM_ChestVisualPhase.FLAT_SEAL) reachWeight = 0.34;
   vector aim = BCMM_GripMath.Unit(reach * reachWeight + BCMM_GripMath.Unit(tangent) * (1 - reachWeight));
   if (m_ChestGripPhase == BCMM_ChestVisualPhase.FAST_IO_APPLICATOR)
   {
    vector shaft = BCMM_GripMath.InverseDirection(carrier,m_ChestProcedure.ApplicatorAxis());
    vector perpendicular = aim - shaft*vector.Dot(aim,shaft);
    if (perpendicular.LengthSq() > 0.04)
     aim = BCMM_GripMath.Unit(aim*0.32+BCMM_GripMath.Unit(perpendicular)*0.68);
   }
   vector palm = BCMM_GripMath.Unit(outward - aim * vector.Dot(aim, outward));
   float mirror = 1;
   if (!left) mirror = -1;
   handGoal[1] = aim * mirror;
   handGoal[2] = palm * mirror;
   handGoal[0] = BCMM_GripMath.Unit(BCMM_GripMath.Cross(handGoal[1], handGoal[2]));
  }
  else
  {
   float side=vector.Dot(palmTarget-m_StretcherFrame[3],m_StretcherFrame[0]);
   bool flip=(left && side<0) || (!left && side>0);
   for(int i=0;i<3;i++)
   {
    vector axis=BCMM_GripMath.Direction(m_StretcherFrame,template[i]);
    if(flip) { axis=m_StretcherFrame[1]*(2*vector.Dot(axis,m_StretcherFrame[1]))-axis; }
    handGoal[i]=BCMM_GripMath.InverseDirection(carrier,axis);
   }
  }

  if(!m_LoggedRawPose && !m_HadMedicalGrip)
  {
   PrintFormat("BCMM_GRIP_RAW origin=%1 upper=%2 fore=%3 hand=%4 target=%5",GetOwner().GetOrigin(),upper.Matrix[3],fore.Matrix[3],hand.Matrix[3],palmTarget);
   m_LoggedRawPose=true;
  }
  // Use the finger pads for flat film and a small cover, keeping the wrist clear of the surface.
  vector contact = palmOffset;
  float gripSign = 1;
  if (!left) gripSign = -1;
  if (m_BVMGrip) contact = Vector(0,gripSign*0.058,-gripSign*0.022);
  if (m_ChestGripPhase == BCMM_ChestVisualPhase.FLAT_SEAL) contact = Vector(0, gripSign * 0.078, -gripSign * 0.014);
  if (m_ChestGripPhase == BCMM_ChestVisualPhase.FAST_IO_APPLICATOR)
   contact = Vector(0,gripSign*0.077,-gripSign*0.025);
  if (m_ChestGripPhase >= BCMM_ChestVisualPhase.FAST1_COVERED)
   contact = Vector(0,gripSign*0.068,-gripSign*0.020);
  if (left) m_LeftContact = contact;
  else m_RightContact = contact;
  vector wanted=BCMM_GripMath.InversePoint(carrier,palmTarget)-BCMM_GripMath.Direction(handGoal,contact);
  vector oldShoulder=upper.Matrix[3];vector shoulder=oldShoulder;vector oldElbow=fore.Matrix[3];vector oldWrist=hand.Matrix[3];
  float a=vector.Distance(shoulder,oldElbow);float b=vector.Distance(oldElbow,oldWrist);
  if(a<0.05 || b<0.05) { return; }
  // Bounded clavicle protraction follows a loaded reach without stretching the arm bones.
  float maxProtraction = 0.06;
  if (m_HadMedicalGrip && m_LeanAmount > 0.54) maxProtraction = 0.08;
  vector shift=BCMM_GripMath.Unit(wanted-shoulder)*Math.Clamp(vector.Distance(wanted,shoulder)-(a+b)+0.015,0,maxProtraction);
  if (m_HadMedicalGrip)
  {
   vector outward = m_MedicalLeft;
   if (!left) outward = -outward;
   float sideShift = vector.Dot(shift,outward);
   if (sideShift < -0.016) shift -= outward * (sideShift + 0.016);
  }
  shoulder=shoulder+shift;
  vector direction=BCMM_GripMath.Unit(wanted-shoulder);
  float distance=Math.Clamp(vector.Distance(wanted,shoulder),Math.AbsFloat(a-b)+0.005,a+b-0.005);
  vector wrist=shoulder+direction*distance;
  float x=(a*a-b*b+distance*distance)/(2*distance);float y=Math.Sqrt(Math.Max(0,a*a-x*x));
  vector elbow;
  float poseWeight = m_PoseWeight;
  if (m_HadMedicalGrip)
  {
   // Re-solve with the rotated wrist so bending limits do not move the
   // point on the hand away from the prop.
   vector target = BCMM_GripMath.InversePoint(carrier,palmTarget);
   for (int pass = 0; pass < 3; pass++)
   {
    wanted = target - BCMM_GripMath.Direction(handGoal,contact);
    direction = BCMM_GripMath.Unit(wanted-shoulder);
    distance = Math.Clamp(vector.Distance(wanted,shoulder),Math.AbsFloat(a-b)+0.005,a+b-0.005);
    wrist = shoulder + direction*distance;
    x = (a*a-b*b+distance*distance)/(2*distance);
    y = Math.Sqrt(Math.Max(0,a*a-x*x));
    elbow = ChooseMedicalElbow(left,shoulder,wrist,direction,x,y,pass==2);
    if (pass < 2) LimitMedicalWrist(left,elbow,wrist,handGoal);
   }
   if (m_PoseWeight < 1)
   {
    // Interpolate link directions and rebuild the chain; blending each
    // joint's translation independently shortens the bones during entry/exit.
    vector upperDirection = BCMM_GripMath.Unit(BCMM_GripMath.Unit(oldElbow-oldShoulder)*(1-m_PoseWeight)
     + BCMM_GripMath.Unit(elbow-shoulder)*m_PoseWeight);
    vector foreDirection = BCMM_GripMath.Unit(BCMM_GripMath.Unit(oldWrist-oldElbow)*(1-m_PoseWeight)
     + BCMM_GripMath.Unit(wrist-elbow)*m_PoseWeight);
    shoulder = oldShoulder + shift * m_PoseWeight;
    elbow = shoulder + upperDirection*a;
    wrist = elbow + foreDirection*b;
    vector handBlend[4];
    BCMM_GripMath.Blend(hand.Matrix,handGoal,m_PoseWeight,handBlend);
    for (int row = 0; row < 3; row++) handGoal[row] = handBlend[row];
   }
   poseWeight = 1;
  }
  else
  {
   vector pole = oldElbow-oldShoulder;
   pole -= direction*vector.Dot(pole,direction);
   if (pole.LengthSq()<0.0001) pole = BCMM_GripMath.Cross(direction,"0 0 1");
   elbow = shoulder+direction*x+BCMM_GripMath.Unit(pole)*y;
  }
  BCMM_GripLiveBone clavicle = Bone(prefix+"Shoulder");
  if (clavicle)
  {
   vector clavicleGoal[4];
   for (int row = 0; row < 4; row++) clavicleGoal[row] = clavicle.Matrix[row];
   clavicleGoal[3] = clavicleGoal[3] + shoulder-oldShoulder;
   Write(clavicle,clavicleGoal,poseWeight);
  }

  foreach(BCMM_GripLiveBone bone:m_Bones)
  {
   bool upperBone=bone.Name.StartsWith(prefix+"Arm");bool foreBone=bone.Name.StartsWith(prefix+"ForeArm");
   if(!upperBone && !foreBone) { continue; }
   vector origin=oldShoulder;vector anchor=shoulder;vector before=oldElbow-oldShoulder;vector after=elbow-shoulder;
   if(foreBone) { origin=oldElbow;anchor=elbow;before=oldWrist-oldElbow;after=wrist-elbow; }
   vector goal[4];
   for(int row=0;row<3;row++) { goal[row]=BCMM_GripMath.Rotate(bone.Matrix[row],before,after); }
   goal[3]=anchor+BCMM_GripMath.Rotate(bone.Matrix[3]-origin,before,after);Write(bone,goal,poseWeight);
  }
  handGoal[3]=wrist;Write(hand,handGoal,poseWeight);
  foreach(BCMM_GripPoseBone pose:fingers)
  {
   BCMM_GripLiveBone finger=Bone(pose.Name);if(!finger) { continue; }
   vector fingerGoal[4];
   BCMM_GripMath.Compose(handGoal,pose.Matrix,fingerGoal);
   if (!m_HadMedicalGrip) { Write(finger,fingerGoal); continue; }
   float closure = 0.22;
   if (m_BVMGrip)
   {
    closure = 0.40;
    if (!left) closure = 0.37 + m_BVMSqueeze * 0.37;
   }
   if (m_ChestGripPhase == BCMM_ChestVisualPhase.FLAT_SEAL) closure = 0.13 + m_ChestPinch*0.37;
   if (m_ChestGripPhase == BCMM_ChestVisualPhase.FAST_IO_APPLICATOR) closure = 0.33 + m_ChestPinch*0.55;
   if (m_ChestGripPhase >= BCMM_ChestVisualPhase.FAST1_COVERED) closure = 0.23 + m_ChestPinch*0.48;
   vector localPose[4];
   for (int index = 0; index < 4; index++) localPose[index] = pose.Matrix[index];
   foreach (BCMM_GripPoseBone parentPose : fingers)
   {
    if (parentPose.Name != finger.Parent) continue;
    vector inverseParent[4];
    if (BCMM_GripMath.Invert(parentPose.Matrix, inverseParent))
     BCMM_GripMath.Compose(inverseParent, pose.Matrix, localPose);
    break;
   }
   BCMM_GripMath.Blend(finger.Local, localPose, closure * m_PoseWeight, finger.Goal);
   finger.Goal[3] = finger.Local[3];
   finger.HasGoal = true;
   finger.HasLocalGoal = true;
  }
 }
 bool AppliedVisualsSafe() { return !m_EquipmentVisuals || m_EquipmentVisuals.CosmeticsOnly(); }
 int AppliedVisualCount() { if(!m_EquipmentVisuals) { return 0; } return m_EquipmentVisuals.Count(); }
 bool AppliedVisualSlot(int slot) { return m_EquipmentVisuals && m_EquipmentVisuals.SlotActive(slot); }
 float NativeFootTravel() { return m_NativeFootTravel; }
 float GripWeight() { return m_GripWeight; }
 float LastPoseTime() { return m_LastPoseTime; }
 float GripError()
 {
  Animation animation=GetOwner().GetAnimation();if(!animation) { return 100; }
  vector carrier[4];GetOwner().GetWorldTransform(carrier);vector left[4];vector right[4];
  if(!animation.GetBoneMatrix(animation.GetBoneIndex("LeftHand"),left) || !animation.GetBoneMatrix(animation.GetBoneIndex("RightHand"),right)) { return 100; }
  vector l=BCMM_GripMath.Point(carrier,BCMM_GripMath.Point(left,m_LeftContact));
  vector r=BCMM_GripMath.Point(carrier,BCMM_GripMath.Point(right,m_RightContact));
  float error = MedicalReach(l,r,m_LeftTarget,m_RightTarget,m_LeftDriven,m_RightDriven);
  if(!(error>=0 && error<100)) { return 100; }
  return error;
 }
}

modded class ArmaReforgerScripted
{
 override void OnUpdate(BaseWorld world,float timeslice)
 {
  super.OnUpdate(world,timeslice);
  if(!world.IsEditMode()) { BCMM_CharacterPresentationComponent.UpdateAll(timeslice); }
 }
}
