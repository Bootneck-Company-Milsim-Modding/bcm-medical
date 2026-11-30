// Training-only, authority-generated instructions for the selected casualty.
// Uses actual injuries and the same recovery gates as the gameplay physiology.
class BCMM_TrainingGuide
{
 static bool Known(SCR_PlayerController examiner,IEntity patient,int region,int check)
 {
  return examiner && examiner.BCMM_TrainingCheckKnown(patient,region,check);
 }
 static string Build(SCR_CharacterDamageManagerComponent medical,SCR_PlayerController examiner)
 {
  if(!medical || medical.IsDestroyed())return "BCM CASUALTY TRAINER\n\nThis casualty is DEAD. Treatment cannot reverse native death. Create another casualty; do not spend supplies on CPR or surgery.";
  BCMM_Patient p=medical.BCMM_GetPatient();
  int lesson = medical.BCMM_TrainingLesson();
  if(p.Terminal)return "BCM CASUALTY TRAINER\nThis casualty has reached the terminal state. Further treatment cannot restore circulation.";
  IEntity patient=medical.GetOwner();
  IEntity actor;if(examiner)actor=examiner.GetControlledEntity();
  BCMM_Settings settings=new BCMM_Settings();
  SCR_BaseGameMode mode=SCR_BaseGameMode.Cast(GetGame().GetGameMode());
  if(mode)mode.BCMM_CopySettings(settings);
  bool arrest=!p.HasSpontaneousCirculation;
  bool unconscious=ChimeraCharacter.Cast(patient).GetCharacterController().IsUnconscious();
  bool facility=BCMM_MedicalFacilityComponent.Supports(actor,patient);
  float blood=medical.GetBloodHitZone().GetHealthScaled();
  array<string> urgent={};array<string> repair={};
  string problems;
  if(BCMM_MedicalFacilityComponent.Supports(patient,patient))problems+="CCP active: reduced bleeding and slower survival clocks. Keep both caregiver and casualty within the stretcher radius for faster treatment. Medics can change the blue/red marker at the stretcher.\n";
  array<int> order={3,4,5,6,0,1,2};
  int bleedingCount;int bulletCount;int internalCount;
  foreach(int region:order)
  {
   string name=BCMM_ClinicalChecks.RegionName(region);
   int bleeding;int projectiles;int unclosed;
   for(int i=0;i<p.WoundCount();i++)
   {
    BCMM_Wound wound=p.WoundAt(i);
    if(wound.BodyZone!=region || wound.Sutured)continue;
    unclosed++;
    if(wound.FlowMlPerSecond()>0)bleeding++;
    if(wound.RetainedProjectile)projectiles++;
   }
   bleedingCount+=bleeding;bulletCount+=projectiles;
   if(unclosed>0)
   {
    problems+=name+": "+unclosed.ToString()+" open wound(s), "+bleeding.ToString()+" bleeding, "+projectiles.ToString()+" retained projectile(s).\n";
    if(bleeding>0)
    {
     string examine="";
     if(!Known(examiner,patient,region,BCMM_ClinicalCheck.BLEEDING))examine="Check bleeding, then ";
     urgent.Insert(name+" > CIRCULATION > "+examine+"Bandage. Treat "+bleeding.ToString()+" bleeding wound(s); repeat until this region has no active bleeding. Required: field dressing for each wound.");
    }
    if(!Known(examiner,patient,region,BCMM_ClinicalCheck.INJURY))
     repair.Insert(name+" > ADVANCED > Examine injury. This region has "+projectiles.ToString()+" retained projectile(s) and "+unclosed.ToString()+" wound(s) still to close.");
    if(projectiles>0)
    {
     if(region<=BCMM_BodyRegion.ABDOMEN && settings.Get("criticalSurgeryFacilityOnly")>0.5 && !facility)
      repair.Insert("Move this casualty and the operating medic within range of a deployed medical stretcher/facility before "+name+" projectile surgery. Keep circulation and breathing supported.");
     repair.Insert(name+" > ADVANCED > Explore / remove projectile. Use a surgery kit; repeat "+projectiles.ToString()+" time(s). A retained projectile blocks suturing. After each extraction, recheck CIRCULATION > Check bleeding and Bandage any restarted bleeding before suturing.");
    }
    repair.Insert(name+" > ADVANCED > Suture wound with a suture kit AFTER bleeding is controlled and projectiles removed. Close "+unclosed.ToString()+" wound(s); repeat until none remain. Kits are reusable.");
   }
   if(medical.GetGroupTourniquetted(BCMM_ClinicalChecks.NativeGroup(region)))
    repair.Insert(name+" > remove the tourniquet AFTER closing its wounds, then Check bleeding again. Do not remove it while bleeding is uncontrolled.");
  }
  if(arrest)
  {

   string cpr="CHEST > CIRCULATION > Start CPR. ";
   if(p.HasCompressions())cpr="CPR is running: keep that medic compressing. ";
   urgent.InsertAt(cpr+"Use a second medic for the numbered treatments. A medic cannot perform another procedure while maintaining their own CPR.",0);
   if(!BCMM_RecoveryPosition.OnBack(patient))urgent.InsertAt("Use the casualty body action to place them ON THEIR BACK. CPR is unavailable in another position.",0);
  }
  if(p.Airway!=BCMM_AirwayCondition.PATENT)
  {
   string airway="HEAD > RESPIRATORY > Check airway, then ";
   if(p.Airway==BCMM_AirwayCondition.FOREIGN_MATERIAL_OCCLUSION)airway+="Airway suction (suction device): foreign material is blocking breaths.";
   else airway+="Airway adjunct (airway item): soft tissue is blocking breaths.";
   urgent.InsertAt(airway,0);
  }
  if(p.LeftChest.OpenWound && !p.LeftChest.Sealed)urgent.Insert("CHEST > RESPIRATORY > Left chest seal. This casualty has an unsealed LEFT chest wound. Required: chest seal.");
  if(p.RightChest.OpenWound && !p.RightChest.Sealed)urgent.Insert("CHEST > RESPIRATORY > Right chest seal. This casualty has an unsealed RIGHT chest wound. Required: chest seal.");
  if(p.LeftChest.Tension)urgent.Insert("CHEST > RESPIRATORY > Left decompression. LEFT tension is restricting lungs and circulation. Required: NCD.");
  if(p.RightChest.Tension)urgent.Insert("CHEST > RESPIRATORY > Right decompression. RIGHT tension is restricting lungs and circulation. Required: NCD.");
  if(p.LeftChest.PleuralBloodMl>0 && !p.Equipment.LeftDrain)urgent.Insert("CHEST > RESPIRATORY > Left chest drain: blood is collecting around the LEFT lung. Required: chest drain. Also repair its bleeding source below.");
  if(p.RightChest.PleuralBloodMl>0 && !p.Equipment.RightDrain)urgent.Insert("CHEST > RESPIRATORY > Right chest drain: blood is collecting around the RIGHT lung. Required: chest drain. Also repair its bleeding source below.");
  if((arrest || p.OxygenSaturation<0.94) && !p.Equipment.OxygenActive)urgent.Insert("HEAD > RESPIRATORY > Connect oxygen supply. Required: oxygen item. During arrest this supports assisted breaths; it does not replace the BVM.");
  if(arrest || p.RespiratoryRate<6 || (p.Medication.BreathingScale<0.95 && p.OxygenSaturation<0.95))
   urgent.Insert("CHEST > RESPIRATORY > Assisted ventilation. Required: BVM. Once the airway is clear, repeat this action as each cycle finishes; each completed cycle supplies only "+settings.Get("ventilationSupportSeconds").ToString()+" seconds of breathing support. Continue between other treatments. Oxygen alone will not raise saturation during arrest.");
  string fluidDenial=BCMM_ClinicalSafety.FluidDenial(p,blood,settings,BCMM_FluidKind.WHOLE_BLOOD);
  if(blood<0.9)
  {
   string accessRegion="LEFT ARM";
   if(p.Equipment.VascularAccess)accessRegion=BCMM_ClinicalChecks.RegionName(p.Equipment.VascularAccessRegion);
   if(!p.Equipment.VascularAccess)urgent.Insert("Select LEFT ARM > FLUIDS > Vascular access. Required: cannula. Establish access before connecting blood. If you have a Fast IO, you can insert it at CHEST > FLUIDS.");
   if(medical.BCMM_FluidLineActive())
   {
    string remaining = Math.Round(medical.BCMM_FluidLineRemainingMl()).ToString()+" mL remaining.";
    string lineInfo = "A fluid line is RUNNING: "+remaining+" Watch blood reserve rise; replace the bag when exhausted.";
    if (!BCMM_EquipmentState.CanDeliverVascularFluid(p, p.Equipment.VascularAccessRegion))
     lineInfo = "Peripheral IV is PAUSED: "+remaining+" Resume CPR to restart delivery. Chest Fast IO can deliver even while compressions are paused.";
    BCMM_FluidLineSession running=BCMM_FluidLineSession.ForPatient(patient);
    if(running && running.Supplier())lineInfo+=" This bag remains in the supplying medic's kit because the casualty has no space. That medic must stay within treatment range.";
    urgent.Insert(lineInfo);
   }
   else if(!p.Equipment.VascularAccess || fluidDenial.IsEmpty())
   {
    if(settings.Get("continuousFluidLinesEnabled")>0.5)
    {
     if(BCMM_FluidAttachment.Bag(patient))urgent.Insert(accessRegion+" > FLUIDS > Disconnect fluid line to remove the stopped or depleted bag before connecting a replacement.");
     urgent.Insert(accessRegion+" > FLUIDS > Connect whole blood drip. Required: blood bag. Complete the short connection. During arrest, a peripheral IV needs ongoing CPR to deliver fluid. Chest Fast IO can deliver while CPR is paused. The attached bag can run during other treatments. Reassess reserve and disconnect/remove depleted bags before replacing them; saline does not replace lost red cells.");
    }
    else urgent.Insert(accessRegion+" > FLUIDS > Whole blood infusion. This server has independent drips disabled: remain with the patient for the attended infusion, then reassess reserve.");
   }
   else urgent.Insert("Do not start another blood infusion yet: "+fluidDenial);
  }
  foreach(int internalRegion:order)
  {
   int sources;
   for(int j=0;j<p.InternalBleedCount();j++)
   {
    BCMM_InternalBleeding source=p.InternalBleedAt(j);
    if(!source.Repaired && source.Region==internalRegion)sources++;
   }
   if(sources==0)continue;
   internalCount+=sources;
   string area=BCMM_ClinicalChecks.RegionName(internalRegion);
   problems+=area+": "+sources.ToString()+" internal bleeding source(s).\n";
   if(internalRegion<=BCMM_BodyRegion.ABDOMEN && settings.Get("criticalSurgeryFacilityOnly")>0.5 && !facility)
    urgent.Insert("This casualty needs "+area+" internal surgery: move patient and operating medic within range of a deployed medical stretcher/facility. Maintain breathing and circulation support during the move.");
   string internalStep=area+" > ADVANCED > Examine injury, then Repair internal bleeding using a surgery kit. Repeat "+sources.ToString()+" time(s). Bandages and chest drains do not close these internal sources.";
   if(arrest)repair.Insert("With two medics, restore a pulse with CPR, repeated BVM and blood before this long repair: "+internalStep);
   else urgent.Insert(internalStep);
  }
  if(arrest)
  {
   if(!p.Equipment.PadsAttached)urgent.Insert("CHEST > CIRCULATION > AED pad application. Required: AED pads.");
   bool analysisFresh=p.Equipment.AnalysisDevice>0 && p.Equipment.AnalysisAge<=settings.Get("aedAnalysisValiditySeconds");
   if(!analysisFresh)urgent.Insert("CHEST > CIRCULATION > AED analysis. Required: reusable AED. Read the advice for THIS rhythm.");
   if(p.IsShockAdvised())urgent.Insert("This rhythm is shockable: after a fresh AED analysis, STOP CPR, stand clear, then select AED discharge. Resume CPR immediately afterwards; a shock does not replace blood and breathing support.");
   else urgent.Insert("This rhythm is NON-SHOCKABLE: do not keep trying to shock. Correct the causes above, then maintain CPR AND repeated BVM ventilation together.");
   if(p.Medication.StimulantEffect<=0 && BCMM_ClinicalSafety.MedicationDenial(p,BCMM_MedicationKind.EPINEPHRINE,settings).IsEmpty())
    urgent.Insert("LEFT ARM > MEDICATION > Epinephrine. Required: injection. It supports resuscitation; it cannot replace oxygen delivery or corrected blood loss.");
   urgent.Insert("After correcting the causes, keep one medic on CPR and the other repeating Assisted ventilation until the pulse returns. Maintain corrected conditions for "+settings.Get("roscStabilitySeconds").ToString()+" continuous seconds. Check the live recovery blockers above rather than waiting without effective breaths.");
   if(internalCount>0)urgent.Insert("This casualty also has "+internalCount.ToString()+" internal bleeding source(s). If blood continues falling despite a running blood drip, get another medic to repair the sources listed below while CPR and BVM continue. Do not leave the breathing medic occupied by a long surgery during arrest.");
  }
  if(p.Medication.HasActiveOpioid() && p.RespiratoryRate<settings.Get("normalRespiratoryRate")*0.5)
   urgent.Insert("LEFT ARM > MEDICATION > Naloxone: this casualty has active opioid effects depressing breathing. Recheck breathing after administration.");
  if(p.Medication.IsSedated())repair.Insert("This casualty is also SEDATED. Once circulation and breathing are stable, give LEFT ARM > MEDICATION > Epinephrine to end sedation, or wait for it to wear off. Do not confuse sedation with a failed resuscitation.");
  for(int arm=BCMM_BodyRegion.LEFT_ARM;arm<=BCMM_BodyRegion.RIGHT_ARM;arm++)
   if(medical.BCMM_NativeArmFractured(arm==BCMM_BodyRegion.LEFT_ARM))repair.Insert(BCMM_ClinicalChecks.RegionName(arm)+" > ADVANCED > Examine injury, then Definitive fracture surgery using a surgery kit at a medical facility/stretcher.");
  if(p.LeftLeg.Broken)
  {
   if(!p.LeftLeg.Splinted)repair.Insert("LEFT LEG > ADVANCED > Apply splint. Required: splint.");
   repair.Insert("LEFT LEG > ADVANCED > Definitive fracture surgery using a surgery kit at a medical facility/stretcher.");
  }
  if(p.RightLeg.Broken)
  {
   if(!p.RightLeg.Splinted)repair.Insert("RIGHT LEG > ADVANCED > Apply splint. Required: splint.");
   repair.Insert("RIGHT LEG > ADVANCED > Definitive fracture surgery using a surgery kit at a medical facility/stretcher.");
  }
  string text="BCM CASUALTY TRAINER\nFor this selected casualty only; updates after treatment.\n";
  if (lesson > 0)
  {
   text = string.Format("GUIDED TRAINING %1/%2\n%3\n\n%4\n", lesson, BCMM_GuidedTrainingBoard.LESSON_COUNT,
    BCMM_GuidedTrainingBoard.LessonName(lesson), BCMM_GuidedTrainingBoard.LessonObjective(lesson));
   text += "\nThe treatment steps below update as you work. Keep the casualty alive until they are awake, standing and stable.\n";
  }
  text+=string.Format("\nNOW: pulse %1/min | oxygen %2%% | blood %3%% | systolic %4\n",Math.Round(p.HeartRate),Math.Round(p.OxygenSaturation*100),Math.Round(blood*100),Math.Round(p.SystolicPressure));
  if(!problems.IsEmpty())text+="\nINJURIES\n"+problems;
  if(arrest)
  {
   text+="\nWHY THE PULSE HAS NOT RETURNED\n"+p.RecoveryBlockers;
   if(p.RecoveryBlockers.IsEmpty())text+="Causes corrected: maintain CPR and BVM while recovery completes.";
   text+=string.Format("\nRecovery progress: %1 / %2 seconds. Breathing support left: %3 seconds.\n",Math.Round(p.RecoveryProgressSeconds()),settings.Get("roscStabilitySeconds"),Math.Round(p.AssistedVentilationSeconds()));
  }
  else if(unconscious)text+="\nPulse has returned. Still unconscious: check low oxygen, low blood/pressure, airway obstruction and sedation below.\n";
  else if (lesson > 0) text+="\nThe casualty is awake. Finish the lesson objective and confirm the casualty stays stable.\n";
  else text+="\nThis casualty is AWAKE. Finish the remaining repairs below.\n";
  int step;
  if(!urgent.IsEmpty())
  {
   if (arrest || lesson == 0) text+="\nDO NOW - keep CPR assigned to a separate medic if required\n";
   else text+="\nDO NOW\n";
  }
  foreach(string immediate:urgent){step++;text+="\n"+step.ToString()+". "+immediate+"\n";}
  if (lesson > 0 && lesson < 6) repair.Clear();
  if(!repair.IsEmpty())text+="\n"+ "REPAIR REMAINING INJURIES - after immediate breathing/circulation support\n";
  foreach(string remaining:repair){step++;text+="\n"+step.ToString()+". "+remaining+"\n";}
  if(unconscious && !arrest && p.RespiratoryRate>0 && !BCMM_StretcherComponent.OnAnotherStretcher(patient) && !p.InRecoveryPosition)
  {step++;text+="\n"+step.ToString()+". Once breathing is supported and no CPR is needed, use the body action for RECOVERY POSITION.\n";}
  if (lesson == 0 || lesson > 3)
  {step++;text+="\n"+step.ToString()+". Reassess CHEST > CIRCULATION > Check pulse / heart rate and CHEST > RESPIRATORY > Check breathing / respiratory rate. Check bleeding on remaining unexamined limbs, HEAD, CHEST and ABDOMEN. New findings update this plan.\n";}
  if((lesson == 0 || lesson > 5) && (unconscious || arrest || bleedingCount>0 || internalCount>0 || blood<0.9))
  {step++;text+="\n"+step.ToString()+". Use LEFT ARM > CIRCULATION > Start pulse oximetry (pulse oximeter), and CHEST > CIRCULATION > Instrumented vital check (monitor) to reassess oxygen, pulse and pressure. Keep support attached until stable.\n";}
  return text;
 }
}
modded class SCR_PlayerController
{
 bool BCMM_TrainingCheckKnown(IEntity patient,int region,int check)
 {
  SCR_CharacterDamageManagerComponent medical=SCR_CharacterDamageManagerComponent.Cast(patient.FindComponent(SCR_CharacterDamageManagerComponent));
  if(!medical) return false;
  BCMM_Patient life=medical.BCMM_GetPatient();
  foreach(BCMM_ClinicalKnowledge known:m_BCMMKnowledge)
  {
   if(known.Region!=region || known.Check!=check) continue;
   // Vital checks have a guide-only lifetime even when the exact values stay
   // unchanged. Do not let Matches bypass expiry or adequacy changes.
   bool vital=check==BCMM_ClinicalCheck.PULSE || check==BCMM_ClinicalCheck.BREATHING;
   if(vital)
   {
    if(known.Actor==GetControlledEntity() && known.Patient==patient && known.Life==life && !life.Terminal
     && known.GuideCirculation==life.HasSpontaneousCirculation
     && known.GuideBreathingAdequate==(life.RespiratoryRate>=6)
     && GetGame().GetWorld().GetWorldTime()-known.CompletedAt<30000) return true;
    continue;
   }
   if(known.Matches(GetControlledEntity(),patient,life)) return true;
  }
  return false;
 }
 protected float m_BCMMNextGuideRequest;
 void BCMM_RequestTrainingGuide(RplId target,int view)
 {
  Rpc(BCMM_AskTrainingGuide,target,view);
 }
 [RplRpc(RplChannel.Reliable,RplRcver.Server)]
 protected void BCMM_AskTrainingGuide(RplId target,int view)
 {
  float now=GetGame().GetWorld().GetWorldTime();
  if(now<m_BCMMNextGuideRequest) return;
  m_BCMMNextGuideRequest=now+500;
  IEntity patient=BCMM_BodyBagComponent.Resolve(target);
  IEntity actor=GetControlledEntity();
  string guide;
  if (actor && patient)
  {
   SCR_CharacterDamageManagerComponent medical = SCR_CharacterDamageManagerComponent.Cast(patient.FindComponent(SCR_CharacterDamageManagerComponent));
   bool guidedLesson = medical && medical.BCMM_TrainingLesson() > 0 && vector.Distance(actor.GetOrigin(), patient.GetOrigin()) <= 50;
   if (guidedLesson || BCMM_Training_SpawnerComponent.InTrainingArea(actor,patient))
    guide = BCMM_TrainingGuide.Build(medical, this);
  }
  string diagnostic;
  if(System.GetCLIParam("bcmmTrainingDebug",diagnostic))
   PrintFormat("BCMM_GUIDE server boards=%1 actor=%2 patient=%3 available=%4",BCMM_Training_SpawnerComponent.Boards.Count(),actor,patient,!guide.IsEmpty());
  if(GetGame().GetPlayerController()==this) BCMM_ReceiveTrainingGuide(target,view,guide);
  else Rpc(BCMM_ReceiveTrainingGuide,target,view,guide);
 }
 [RplRpc(RplChannel.Reliable,RplRcver.Owner)]
 protected void BCMM_ReceiveTrainingGuide(RplId target,int view,string guide)
 {
  BCMM_MedicalMenu.ReceiveTrainingGuide(target,view,guide);
 }
}
