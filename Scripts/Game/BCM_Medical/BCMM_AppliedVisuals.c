class BCMM_AppliedVisuals
{
 protected IEntity m_Owner;
 protected ref LoadoutArmoredVestSlotArea m_ArmourSlot = new LoadoutArmoredVestSlotArea();
 protected ref LoadoutVestArea m_ChestRigSlot = new LoadoutVestArea();
 protected IEntity m_FluidDisplay;
 protected IEntity m_FluidSource;
 protected vector m_FluidModelCentre;
 protected const int BVM_SLOT = 14;
 protected int m_BVMPlaybackToken;
 protected int m_BVMDrawToken;
 protected vector m_BVMDrawGrip;
 protected IEntity m_BVMLastMedic;
 protected float m_BVMReleaseStart;
 protected vector m_BVMReleaseLocal[4];
 protected ref array<IEntity> m_Objects={null,null,null,null,null,null,null,null,null,null,null,null,null,null,null};
 protected vector m_Right;protected vector m_Up;protected vector m_Front;
 void BCMM_AppliedVisuals(IEntity owner) { m_Owner=owner; }
 protected bool Flag(int flags,int bit) { return (flags & bit)!=0; }
 void Clear()
 {
  ClearFluidDisplay();
  m_BVMPlaybackToken = 0;
  m_BVMDrawToken = 0;
  m_BVMLastMedic = null;
  m_BVMReleaseStart = 0;
  for(int i=0;i<m_Objects.Count();i++) { if(m_Objects[i]) { SCR_EntityHelper.DeleteEntityAndChildren(m_Objects[i]);m_Objects[i]=null; } }
 }
 bool CosmeticsOnly()
 {
  foreach(IEntity object:m_Objects)
  {
   if(object && (object.FindComponent(RplComponent) || object.FindComponent(InventoryItemComponent) || object.GetPhysics())) { return false; }
  }
  return true;
 }
 int Count() { int result;foreach(IEntity object:m_Objects) { if(object) { result++; } } return result; }
 IEntity VentilationProp() { return m_Objects[BVM_SLOT]; }
 bool SlotActive(int slot) { return m_Objects.IsIndexValid(slot) && m_Objects[slot]!=null; }
 protected bool Bone(string name,out vector position)
 {
  Animation animation=m_Owner.GetAnimation();if(!animation) { return false; }
  int index=animation.GetBoneIndex(name);vector bone[4];vector owner[4];
  if(!animation.GetBoneMatrix(index,bone)) { return false; }
  m_Owner.GetWorldTransform(owner);position=BCMM_GripMath.Point(owner,bone[3]);return true;
 }
 protected bool HeadFrame(out vector frame[4])
 {
  vector centre;vector left;vector right;vector lip;
  if(!Bone("Head",centre)) return false;
  if(Bone("EyeLeft",left) && Bone("EyeRight",right) && Bone("FacialLipUpperMiddle",lip))
  {
   frame[0]=BCMM_GripMath.Unit(left-right);vector up=(left+right)*0.5-lip;
   frame[1]=BCMM_GripMath.Unit(up-frame[0]*vector.Dot(up,frame[0]));frame[2]=BCMM_GripMath.Unit(BCMM_GripMath.Cross(frame[0],frame[1]));frame[3]=centre;return true;
  }
  vector local[4];vector owner[4];
  if(!m_Owner.GetAnimation().GetBoneMatrix(m_Owner.GetAnimation().GetBoneIndex("Head"),local)) return false;
  m_Owner.GetWorldTransform(owner);BCMM_GripMath.Compose(owner,local,frame);frame[0]=-frame[0];frame[2]=-frame[2];return true;
 }
 protected void Display(int slot,bool visible,ResourceName prefab,vector centre,vector right,vector up,vector forward,float scale=1)
 {
  if(!visible)
  {
   if(m_Objects[slot]) { SCR_EntityHelper.DeleteEntityAndChildren(m_Objects[slot]);m_Objects[slot]=null; }
   return;
  }
  vector frame[4];frame[0]=right*scale;frame[1]=up*scale;frame[2]=forward*scale;frame[3]=centre;
  if(!m_Objects[slot])
  {
   Resource resource=Resource.Load(prefab);if(!resource || !resource.IsValid()) { return; }
   EntitySpawnParams spawn=new EntitySpawnParams();spawn.TransformMode=ETransformMode.WORLD;
   for(int row=0;row<4;row++) { spawn.Transform[row]=frame[row]; }
   m_Objects[slot]=GetGame().SpawnEntityPrefab(resource,m_Owner.GetWorld(),spawn);
  }
  if(m_Objects[slot]) { m_Objects[slot].SetWorldTransform(frame);m_Objects[slot].Update(); }
 }
 protected void Patch(int slot,bool visible,ResourceName prefab,vector point)
 {
  // The chest meshes use local Z for the top edge and local Y for the outward normal.
  Display(slot,visible,prefab,point,-m_Right,m_Front,m_Up);
 }
 protected void ChestSealPatch(int slot, bool visible, vector point, float slope)
 {
  vector normal = BCMM_GripMath.Unit(m_Front + m_Right * slope);
  vector across = BCMM_GripMath.Unit(BCMM_GripMath.Cross(m_Up, normal));
  Display(slot, visible, "{D3011D057D01FB32}Prefabs/MedicalVisuals/BCMM_ChestSeal.et", point, -across, normal, m_Up);
 }

 protected void Limb(int slot,bool visible,ResourceName prefab,string proximal,string distal,float fraction,float radius,float scale=1)
 {
  vector a,b;
  if(!Bone(proximal,a) || !Bone(distal,b)) { visible=false; }
  vector axis=BCMM_GripMath.Unit(b-a);
  vector across=m_Right-axis*vector.Dot(m_Right,axis);
  if(across.LengthSq()<0.001) { across=m_Front-axis*vector.Dot(m_Front,axis); }
  across=BCMM_GripMath.Unit(across);vector forward=BCMM_GripMath.Unit(BCMM_GripMath.Cross(across,axis));
  if (slot == 6 || slot == 7)
  {
   // Both compiled meshes run along local Z, with local Y facing out of the skin.
   vector normal = m_Front - axis * vector.Dot(m_Front, axis);
   if (normal.LengthSq() < 0.001) normal = across;
   normal = BCMM_GripMath.Unit(normal);
   Display(slot,visible,prefab,a+(b-a)*fraction+normal*radius,BCMM_GripMath.Unit(BCMM_GripMath.Cross(normal,axis)),normal,axis,scale);
   return;
  }
  vector centre=a+(b-a)*fraction+m_Front*radius;
  Display(slot,visible,prefab,centre,across,axis,forward,scale);
 }
 protected void ClearFluidDisplay()
 {
  if(m_FluidDisplay)SCR_EntityHelper.DeleteEntityAndChildren(m_FluidDisplay);
  m_FluidDisplay=null;
  m_FluidSource=null;
  m_FluidModelCentre=vector.Zero;
 }

 protected void UpdateFluidDisplay(bool enabled,vector shoulder)
 {
  IEntity source;
  if(enabled)source=BCMM_FluidAttachment.Bag(m_Owner);
  vector elbow;
  if(!source || !Bone("RightForeArm",elbow))
  {
   ClearFluidDisplay();
   return;
  }
  if(source!=m_FluidSource)ClearFluidDisplay();
  // Match the stock saline placement on the outside of the upper right arm.
  vector axis=BCMM_GripMath.Unit(shoulder-elbow);
  vector outward=m_Right+m_Front*0.3;
  outward=BCMM_GripMath.Unit(outward-axis*vector.Dot(outward,axis));
  vector frame[4];
  frame[0]=outward;
  frame[1]=axis;
  frame[2]=BCMM_GripMath.Unit(BCMM_GripMath.Cross(outward,axis));
  frame[3]=shoulder+(elbow-shoulder)*0.42+outward*0.10;
  BCMM_EquipmentItemComponent equipment=BCMM_EquipmentItemComponent.Cast(source.FindComponent(BCMM_EquipmentItemComponent));
  bool saline=equipment && equipment.FluidKind()==BCMM_FluidKind.SALINE;
  if(saline)
  {
   // The stock saline mesh runs along local Z. Hang it down the sleeve.
   frame[0]=-frame[2];
   frame[1]=outward;
   frame[2]=-axis;
   frame[3]=frame[3]+outward*0.035;
  }
  if(!m_FluidDisplay)
  {
   if(saline)
   {
    // Give the stock mesh a separate render component. The inventory
    // source retains the visibility managed by native saline storage.
    Resource visual=Resource.Load("{80CE6D6A13FE227B}Prefabs/MedicalVisuals/BCMM_AppliedSaline.et");
    if(!visual || !visual.IsValid())return;
    EntitySpawnParams spawn=new EntitySpawnParams();
    spawn.TransformMode=ETransformMode.WORLD;
    for(int row=0;row<4;row++)spawn.Transform[row]=frame[row];
    m_FluidDisplay=GetGame().SpawnEntityPrefab(visual,m_Owner.GetWorld(),spawn);
   }
   else if(source.GetVObject())
   {
    m_FluidDisplay=GetGame().SpawnEntity(GenericEntity,m_Owner.GetWorld());
    if(m_FluidDisplay)m_FluidDisplay.SetObject(source.GetVObject(),"");
   }
   if(!m_FluidDisplay)return;
   m_FluidSource=source;
   if(saline)
   {
    vector minimum,maximum;
    m_FluidDisplay.GetBounds(minimum,maximum);
    m_FluidModelCentre=(minimum+maximum)*0.5;
   }
  }
  // The stock mesh is offset from its attachment pivot.
  if(saline)frame[3]=frame[3]-(frame[0]*m_FluidModelCentre[0]+frame[1]*m_FluidModelCentre[1]+frame[2]*m_FluidModelCentre[2]);
  m_FluidDisplay.SetWorldTransform(frame);
  m_FluidDisplay.Update();
 }

 protected bool BVMHandFrame(IEntity medic, out vector frame[4])
 {
  if (!medic) return false;
  Animation rig = medic.GetAnimation();
  vector hand[4], carrier[4];
  if (!rig || !rig.GetBoneMatrix(rig.GetBoneIndex("RightHand"),hand)) return false;
  medic.GetWorldTransform(carrier);
  BCMM_GripMath.Compose(carrier,hand,frame);
  return true;
 }

 protected bool CarryBVMOffFace()
 {
  IEntity bag = m_Objects[BVM_SLOT];
  vector hand[4], current[4];
  if (!bag || !BVMHandFrame(m_BVMLastMedic,hand)) return false;
  float now = m_Owner.GetWorld().GetWorldTime();
  if (m_BVMReleaseStart <= 0)
  {
   vector inverseHand[4], mounted[4];
   if (!BCMM_GripMath.Invert(hand,inverseHand)) return false;
   bag.GetWorldTransform(mounted);
   BCMM_GripMath.Compose(inverseHand,mounted,m_BVMReleaseLocal);
   m_BVMReleaseStart = now;
  }
  float progress = (now - m_BVMReleaseStart) / 600;
  if (progress >= 1) return false;
  BCMM_GripMath.Compose(hand,m_BVMReleaseLocal,current);
  // Once the hand is back by the kit, tuck the deployed shape into the silhouette.
  float stow = Math.Clamp((progress-0.73)/0.27,0,1);
  if (stow > 0)
  {
   vector medic[4];
   m_BVMLastMedic.GetWorldTransform(medic);
   vector towardKit = medic[3]-hand[3];
   towardKit -= medic[1]*vector.Dot(towardKit,medic[1]);
   vector tuck = hand[3]+BCMM_GripMath.Unit(towardKit)*0.16+medic[1]*0.065;
   stow = stow*stow*(3-2*stow);
   current[3] = current[3]*(1-stow)+tuck*stow;
  }
  bag.SetWorldTransform(current);
  bag.Update();
  return true;
 }


 static float BVMApproachSeconds(float duration) { return Math.Min(0.81,duration*0.24); }

 protected void UpdateBVM(bool visible, int token, float duration, float elapsed, vector head[4], IEntity medic)
 {
  if (!visible && token == 0 && CarryBVMOffFace()) return;
  if (visible)
  {
   m_BVMLastMedic = medic;
   m_BVMReleaseStart = 0;
  }
  vector contact;
  if (visible && !Bone("FacialLipUpperMiddle", contact)) contact = head[3] - head[1] * 0.07 + head[2] * 0.09;
  // Rotate from the prop rig to its fitted face orientation, keeping the exported contact point fixed.
  vector rimUp = BCMM_GripMath.Unit(head[1] + head[2] * 0.12);
  vector rimOut = BCMM_GripMath.Unit(head[2] - head[1] * 0.12);
  // Centre the narrow mask apex over the nasal bridge rather than below the nose.
  contact += head[1] * 0.087 + head[2] * 0.015;
  vector origin = contact + rimUp * 0.121 + rimOut * 0.094;
  vector side = -head[0];
  float setGrip = BVMApproachSeconds(duration);
  if (visible && elapsed < setGrip && medic)
  {
   vector actor[4], hand[4];
   medic.GetWorldTransform(actor);
   if (m_BVMDrawToken != token && BVMHandFrame(medic,hand))
   {
    vector grip = BCMM_GripMath.Point(hand,"0 -0.058 0.022");
    m_BVMDrawGrip = BCMM_GripMath.InversePoint(actor,grip);
    m_BVMDrawToken = token;
   }
   if (m_BVMDrawToken == token)
   {
    // This is the decompressed cage contact used by the squeezing hand.
    vector grip = BCMM_GripMath.Point(actor,m_BVMDrawGrip);
    float gripSide = 1;
    if (vector.Dot(grip-origin,side) < 0) gripSide = -1;
    vector draw = grip - side*(gripSide*0.054) - rimOut*0.054 - rimUp*0.035;
    float mount = Math.Clamp(elapsed / Math.Max(setGrip,0.01),0,1);
    mount = mount*mount*(3-2*mount);
    origin = draw*(1-mount) + origin*mount + rimOut*(0.16*mount*(1-mount));
   }
  }
  Display(BVM_SLOT, visible, "{77627F5E75884EF7}Prefabs/MedicalVisuals/BCMM_DeployedPocketBVM.et", origin, side, rimOut, rimUp);
  if (!m_Objects[BVM_SLOT])
  {
   m_BVMPlaybackToken = 0;
   m_BVMDrawToken = 0;
   m_BVMLastMedic = null;
   m_BVMReleaseStart = 0;
   return;
  }
  if (m_BVMPlaybackToken == token) return;
  // Let the hands settle on the mask and bag before compression starts.
  if (elapsed < setGrip) return;
  m_BVMPlaybackToken = token;
  float squeezeSeconds = Math.Max(0.1,duration - setGrip - Math.Min(0.22,duration * 0.10));
  float phase = (elapsed - setGrip) / squeezeSeconds;
  if (phase >= 1) return;
  AnimationPlayerComponent player = AnimationPlayerComponent.Cast(m_Objects[BVM_SLOT].FindComponent(AnimationPlayerComponent));
  if (player && player.Prepare("{B7E57F123DB14EFD}Assets/Medical/PocketBVM/PocketBVM_Squeeze.anm", phase, 1 / squeezeSeconds, false)) player.Play();
 }

 bool HasChestLoadout()
 {
  SCR_InventoryStorageManagerComponent inventory = SCR_InventoryStorageManagerComponent.Cast(m_Owner.FindComponent(SCR_InventoryStorageManagerComponent));
  if (!inventory) return false;
  SCR_CharacterInventoryStorageComponent storage = inventory.GetCharacterStorage();
  return storage && (storage.GetItemFromLoadoutSlot(m_ArmourSlot) || storage.GetItemFromLoadoutSlot(m_ChestRigSlot));
 }

 protected bool ReadChestAxes(out vector left, out vector right)
 {
  vector spine, hips;
  if (!Bone("LeftArm",left) || !Bone("RightArm",right) || !Bone("Spine4",spine) || !Bone("Hips",hips)) return false;
  m_Right = BCMM_GripMath.Unit(right-left);
  m_Up = BCMM_GripMath.Unit(spine-hips);
  m_Front = BCMM_GripMath.Unit(BCMM_GripMath.Cross(m_Right,m_Up));
  m_Up = BCMM_GripMath.Unit(BCMM_GripMath.Cross(m_Front,m_Right));
  return true;
 }

 protected void FitChestDevices(vector chestTop, bool adjustForClothing, out vector ioCentre, out vector sealCentre, out float sealSide, out float sealSlope)
 {

  InventoryItemComponent armour;
  bool chestRig;
  if (adjustForClothing)
  {
   SCR_InventoryStorageManagerComponent storage = SCR_InventoryStorageManagerComponent.Cast(m_Owner.FindComponent(SCR_InventoryStorageManagerComponent));
   SCR_CharacterInventoryStorageComponent clothing;
   if (storage) clothing = storage.GetCharacterStorage();
   if (clothing)
   {
    armour = clothing.GetItemFromLoadoutSlot(m_ArmourSlot);
    chestRig = clothing.GetItemFromLoadoutSlot(m_ChestRigSlot) != null;
   }
  }

  float ioDepth = 0.145;
  float ioDown = 0.035;
  float sealDepth = 0.155;
  float sealDown = 0.185;
  sealSide = 0.13;
  sealSlope = 0.22;
  if (armour)
  {
   ioDepth += 0.048;
   ioDown += 0.012;
   sealDepth += 0.051;
   sealSide = 0.115;
   sealSlope = 0.10;
   // The GRS AVS front panel extends beyond its plate carrier at the seal anchors.
   EntityPrefabData armourPrefab = armour.GetOwner().GetPrefabData();
   string armourPath;
   if (armourPrefab) armourPath = armourPrefab.GetPrefabName();
   if (armourPath.Contains("/Vests/AVS_Custom/"))
   {
    sealDepth += 0.025;
    sealDown -= 0.025;
   }
  }
  if (chestRig)
  {
   // Move the seals to the upper chest above the rig pouches. Use modest clearance
   // there and leave the separate IO mount against the armour or jacket.
   sealDepth = Math.Max(sealDepth, 0.182);
   sealDown -= 0.105;
  }
  sealCentre = chestTop - m_Up * sealDown + m_Front * sealDepth;
  // A settled casualty's chest can sink into the native jacket and load-bearing gear.
  if (m_Front[1] > 0.65) ioDepth += 0.035;
  ioCentre = chestTop - m_Up * ioDown + m_Front * ioDepth;
 }

 bool ChestProcedureFrame(int action, out vector frame[4])
 {
  vector left, right;
  if (!ReadChestAxes(left,right)) return false;
  vector ioCentre, sealCentre;
  float sealSide, sealSlope;
  FitChestDevices((left+right)*0.5, true, ioCentre, sealCentre, sealSide, sealSlope);
  if (action == BCMM_EquipmentProcedure.INSERT_IO)
  {
   frame[0] = -m_Right; frame[1] = m_Front; frame[2] = m_Up; frame[3] = ioCentre;
   return true;
  }
  float side = 1;
  if (action == BCMM_EquipmentProcedure.SEAL_LEFT) side = -1;
  frame[1] = BCMM_GripMath.Unit(m_Front + m_Right * (side * sealSlope));
  frame[0] = -BCMM_GripMath.Unit(BCMM_GripMath.Cross(m_Up, frame[1]));
  frame[2] = m_Up;
  frame[3] = sealCentre + m_Right * (side * sealSide);
  return true;
 }


 void Update()
 {
  PlayerController player=GetGame().GetPlayerController();IEntity viewer;
  if(player) { viewer=player.GetControlledEntity(); }
  if(!m_Owner || !viewer || BCMM_TreatmentAccess.Setting("equipmentVisualsEnabled")<0.5 || vector.Distance(viewer.GetOrigin(),m_Owner.GetOrigin())>BCMM_TreatmentAccess.Setting("equipmentVisualRangeMetres")) { Clear();return; }
  SCR_CharacterDamageManagerComponent medical=SCR_CharacterDamageManagerComponent.Cast(m_Owner.FindComponent(SCR_CharacterDamageManagerComponent));
  if(medical && medical.BCMM_AppliedEquipment()==0 && medical.BCMM_VentilationVisualToken()==0 && !m_Objects[BVM_SLOT] && !medical.BCMM_PulseMonitorActive() && !BCMM_FluidAttachment.Bag(m_Owner))
  {
   bool tourniquet;
   for(int region=BCMM_BodyRegion.LEFT_ARM;region<=BCMM_BodyRegion.RIGHT_LEG;region++) { if(medical.BCMM_RegionVisual(region) & 16) { tourniquet=true; } }
   if(!tourniquet) { Clear();return; }
  }
  vector left,right;
  if (!medical || !ReadChestAxes(left,right)) { Clear();return; }
  int flags=medical.BCMM_AppliedEquipment();
  bool chest=BCMM_TreatmentAccess.Setting("equipmentVisualChestDevicesEnabled")>0.5;
  bool splints=BCMM_TreatmentAccess.Setting("equipmentVisualSplintsEnabled")>0.5;
  bool access=BCMM_TreatmentAccess.Setting("equipmentVisualIVEnabled")>0.5;
  bool tq=BCMM_TreatmentAccess.Setting("equipmentVisualTourniquetsEnabled")>0.5;
  vector chestTop=(left+right)*0.5;
  bool io = medical.BCMM_IVRegion() == BCMM_BodyRegion.CHEST;
  bool showIO = access && Flag(flags, 32) && io;
  bool leftSeal = chest && Flag(flags, 2);
  bool rightSeal = chest && Flag(flags, 4);
  vector ioCentre, sealCentre;
  float sealSide, sealSlope;
  FitChestDevices(chestTop, showIO || leftSeal || rightSeal, ioCentre, sealCentre, sealSide, sealSlope);
  Display(0,chest && Flag(flags,1),"{0A4EA118D9DCCAEE}Prefabs/MedicalVisuals/BCMM_AppliedAEDUpper.et",chestTop+m_Right*0.085-m_Up*0.065+m_Front*0.19,m_Right,m_Up,m_Front);
  Display(1,chest && Flag(flags,1),"{24585E309EFFA7BD}Prefabs/MedicalVisuals/BCMM_AppliedAEDLower.et",chestTop-m_Right*0.12-m_Up*0.12+m_Front*0.19,m_Right,m_Up,m_Front);
  ChestSealPatch(2, leftSeal, sealCentre - m_Right * sealSide, -sealSlope);
  ChestSealPatch(3, rightSeal, sealCentre + m_Right * sealSide, sealSlope);
  Limb(4,splints && Flag(flags,8),"{8FE8158B5EF4440E}Prefabs/MedicalVisuals/BCMM_AppliedSplint.et","LeftKnee","LeftFoot",0.48,0.035);
  Limb(5,splints && Flag(flags,16),"{8FE8158B5EF4440E}Prefabs/MedicalVisuals/BCMM_AppliedSplint.et","RightKnee","RightFoot",0.48,0.035);
  string ivA="LeftForeArm";string ivB="LeftHand";int region=medical.BCMM_IVRegion();
  if(region==BCMM_BodyRegion.RIGHT_ARM) { ivA="RightForeArm";ivB="RightHand"; }
  if(region==BCMM_BodyRegion.LEFT_LEG) { ivA="LeftKnee";ivB="LeftFoot"; }
  if(region==BCMM_BodyRegion.RIGHT_LEG) { ivA="RightKnee";ivB="RightFoot"; }
  UpdateFluidDisplay(access,right);
  Limb(6,access && Flag(flags,32) && !io,"{7CDCFFC722075668}Prefabs/MedicalVisuals/BCMM_AppliedIVCannula.et",ivA,ivB,0.55,0.035);
  Patch(13, showIO, BCMM_ChestProcedurePresentation.UNCOVERED, ioCentre);
  string hand="LeftHand";
  if (medical.BCMM_PulseRegion()==BCMM_BodyRegion.RIGHT_ARM) hand="RightHand";
  Limb(7,medical.BCMM_PulseMonitorActive(),"{28ED24A2516CDDBF}Prefabs/MedicalVisuals/BCMM_PulseOximeter.et",hand+"Index2",hand+"Index3",0.86,0.002,0.55);
  vector headWorld[4];vector adjustment[4];vector maskFrame[4];bool head=HeadFrame(headWorld);
  Math3D.AnglesToMatrix(Vector(BCMM_TreatmentAccess.Setting("maskYawDegrees"),BCMM_TreatmentAccess.Setting("maskPitchDegrees"),BCMM_TreatmentAccess.Setting("maskRollDegrees")),adjustment);
  adjustment[3]=Vector(BCMM_TreatmentAccess.Setting("maskOffsetRight"),BCMM_TreatmentAccess.Setting("maskOffsetUp"),BCMM_TreatmentAccess.Setting("maskOffsetForward"));
  if(head) { BCMM_GripMath.Compose(headWorld,adjustment,maskFrame); }
  // Face cosmetics must not fill the wearer's first-person camera. Keep
  // them visible to other players, third-person and external cameras.
  bool wearerFirstPerson;
  SCR_PlayerController localPlayer=SCR_PlayerController.Cast(player);
  ChimeraCharacter wearer=ChimeraCharacter.Cast(m_Owner);
  if(viewer==m_Owner && localPlayer && wearer && GetGame().GetCameraManager().CurrentCamera()==localPlayer.GetPlayerCamera())
   wearerFirstPerson=!wearer.GetCharacterController().IsInThirdPersonView();
  int ventilation = medical.BCMM_VentilationVisualToken();
  bool showBVM = !wearerFirstPerson && head && ventilation != 0;
  float ventilationElapsed = 0;
  if (showBVM) ventilationElapsed = medical.BCMM_VentilationVisualElapsed();
  UpdateBVM(showBVM, ventilation, medical.BCMM_VentilationVisualSeconds(), ventilationElapsed, headWorld, medical.BCMM_VentilationMedic());
  Display(12,!m_Objects[BVM_SLOT] && !wearerFirstPerson && head && Flag(flags,64) && BCMM_TreatmentAccess.Setting("equipmentVisualOxygenEnabled")>0.5,"{D0F8A8C2097AA104}Prefabs/MedicalVisuals/BCMM_OxygenMask.et",maskFrame[3],maskFrame[0],maskFrame[1],maskFrame[2],BCMM_TreatmentAccess.Setting("maskScale"));
  Limb(8,tq && Flag(medical.BCMM_RegionVisual(BCMM_BodyRegion.LEFT_ARM),16),"{74C03114DA5E1BFB}Prefabs/MedicalVisuals/BCMM_AppliedTourniquet.et","LeftArm","LeftForeArm",0.35,0);
  Limb(9,tq && Flag(medical.BCMM_RegionVisual(BCMM_BodyRegion.RIGHT_ARM),16),"{74C03114DA5E1BFB}Prefabs/MedicalVisuals/BCMM_AppliedTourniquet.et","RightArm","RightForeArm",0.35,0);
  Limb(10,tq && Flag(medical.BCMM_RegionVisual(BCMM_BodyRegion.LEFT_LEG),16),"{74C03114DA5E1BFB}Prefabs/MedicalVisuals/BCMM_AppliedTourniquet.et","LeftLeg","LeftKnee",0.25,0,1.6);
  Limb(11,tq && Flag(medical.BCMM_RegionVisual(BCMM_BodyRegion.RIGHT_LEG),16),"{74C03114DA5E1BFB}Prefabs/MedicalVisuals/BCMM_AppliedTourniquet.et","RightLeg","RightKnee",0.25,0,1.6);
 }
}
