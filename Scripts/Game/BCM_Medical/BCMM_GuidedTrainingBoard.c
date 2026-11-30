class BCMM_GuidedTrainingBoardClass : BCMM_ExamBoardComponentClass {}

class BCMM_GuidedTrainingBoard : BCMM_ExamBoardComponent
{
 static const int LESSON_COUNT = 10;

 override protected string SessionName() { return "BCM Guided Medical Training"; }
 override protected bool RequiresIdentity() { return false; }
 override protected int CaseTimeLimit() { return 0; }

 override protected void MarkPatient(SCR_CharacterDamageManagerComponent medical)
 {
  medical.BCMM_SetTrainingLesson(m_Case + 1);
 }

 override protected void AnnounceCase()
 {
  Notice(string.Format("Lesson %1/%2. %3. Look at the casualty and use your Toggle medical interface binding for step-by-step guidance.", m_Case + 1, LESSON_COUNT, LessonName(m_Case + 1)));
 }

 override protected bool IsRecovered(SCR_ChimeraCharacter patient, CharacterControllerComponent control, SCR_CharacterDamageManagerComponent medical)
 {
  if (!super.IsRecovered(patient, control, medical)) return false;
  BCMM_Patient state = medical.BCMM_GetPatient();
  if (m_Case == 2 && state.LeftLeg.Broken && !state.LeftLeg.Splinted) return false;
  if ((m_Case == 5 || m_Case == 6 || m_Case == 9) && !state.LeftChest.Sealed) return false;
  if ((m_Case == 7 || m_Case == 9) && medical.GetBloodHitZone().GetHealthScaled() < 0.7) return false;
  if (m_Case == 9 && state.RightLeg.Broken && !state.RightLeg.Splinted) return false;
  return true;
 }

 override protected void ResolveCase(bool saved, string message)
 {
  if (!saved)
  {
   End(message + string.Format(" You saved %1 of %2. Start training again to try from lesson one.", m_Case, LESSON_COUNT));
   return;
  }
  m_Case++;
  if (m_Case == LESSON_COUNT)
  {
   End("Congratulations! You passed guided medical training and saved all ten casualties. You are ready to take the medical examination.");
   return;
  }
  ClearCase();
  Notice(string.Format("Casualty saved. %1/%2 complete. Next lesson in eight seconds.", m_Case, LESSON_COUNT));
  GetGame().GetCallqueue().CallLater(BeginCase, 8000);
 }

 override protected BCMM_Training_CasualtySpec BuildCase(int index)
 {
  BCMM_Training_CasualtySpec spec = new BCMM_Training_CasualtySpec();
  switch (index + 1)
  {
   case 1:
    spec.AddWound(BCMM_Training_EBodyPart.LEFT_ARM, BCMM_Training_ESeverity.MINOR, true);
    break;
   case 2:
    spec.AddWound(BCMM_Training_EBodyPart.RIGHT_ARM, BCMM_Training_ESeverity.MODERATE, true);
    spec.AddWound(BCMM_Training_EBodyPart.LEFT_LEG, BCMM_Training_ESeverity.MODERATE, true);
    break;
   case 3:
    spec.AddWound(BCMM_Training_EBodyPart.LEFT_LEG, BCMM_Training_ESeverity.SEVERE, true);
    spec.m_eBloodLoss = BCMM_Training_EBloodLoss.CLASS_1;
    break;
   case 4:
    spec.m_eConsciousness = BCMM_Training_EConsciousness.UNCONSCIOUS;
    spec.m_bAirwayObstructed = true;
    break;
   case 5:
    spec.AddWound(BCMM_Training_EBodyPart.RIGHT_ARM, BCMM_Training_ESeverity.MINOR, true);
    spec.m_eConsciousness = BCMM_Training_EConsciousness.UNCONSCIOUS;
    spec.m_bAirwayOccluded = true;
    break;
   case 6:
    spec.AddWound(BCMM_Training_EBodyPart.CHEST, BCMM_Training_ESeverity.MINOR, true);
    spec.m_ePneumothorax = BCMM_Training_EPneumothorax.MILD;
    break;
   case 7:
    spec.AddWound(BCMM_Training_EBodyPart.CHEST, BCMM_Training_ESeverity.MODERATE, true);
    spec.m_ePneumothorax = BCMM_Training_EPneumothorax.TENSION;
    spec.m_eConsciousness = BCMM_Training_EConsciousness.UNCONSCIOUS;
    break;
   case 8:
    spec.AddWound(BCMM_Training_EBodyPart.LEFT_LEG, BCMM_Training_ESeverity.MODERATE, true);
    spec.m_eBloodLoss = BCMM_Training_EBloodLoss.CLASS_3;
    spec.m_eConsciousness = BCMM_Training_EConsciousness.UNCONSCIOUS;
    break;
   case 9:
    spec.m_eConsciousness = BCMM_Training_EConsciousness.CARDIAC_ARREST;
    break;
   case 10:
    return super.BuildCase(4);
  }
  return spec;
 }

 static string LessonName(int lesson)
 {
  switch (lesson)
  {
   case 1: return "Single bleeding wound";
   case 2: return "Bleeding in two regions";
   case 3: return "Bleeding and a broken leg";
   case 4: return "Unconscious casualty with tongue obstruction";
   case 5: return "Blocked airway and bleeding";
   case 6: return "Open chest wound";
   case 7: return "Tension pneumothorax";
   case 8: return "Severe blood loss";
   case 9: return "Shockable cardiac arrest";
   case 10: return "Combined trauma and cardiac arrest";
  }
  return string.Empty;
 }

 static string LessonObjective(int lesson)
 {
  switch (lesson)
  {
   case 1: return "Select the left arm on the diagram. Under Circulation, check bleeding, apply a field dressing, then check that the bleeding stopped.";
   case 2: return "Check and dress the right arm and left leg separately. Recheck both regions. Treating one wound leaves the other bleeding.";
   case 3: return "Control left-leg bleeding first. In Advanced, examine the left leg and apply a splint. The casualty must be stable with the fracture supported.";
   case 4: return "Select Head, open Respiratory and check the airway. Use an airway adjunct for tongue obstruction, then reassess breathing and wait for the casualty to wake.";
   case 5: return "Use Head > Respiratory > Airway suction to clear the blockage, then reassess breathing. Control the arm wound under Circulation.";
   case 6: return "Control the external bleeding. In Chest > Respiratory, apply a left chest seal and reassess breathing.";
   case 7: return "Use Chest > Respiratory to relieve the left-sided tension and seal the wound. Control external bleeding and recheck breathing and circulation.";
   case 8: return "Stop bleeding and clear any airway problem. In Fluids, insert a cannula and connect whole blood at the access site. Watch the reserve climb to at least 70 percent.";
   case 9: return "Work with a helper. Confirm absent pulse and breathing, establish CPR and repeated BVM ventilation, then use pads and AED analysis. Pause compressions for an advised shock, resume CPR and support breathing until the pulse returns.";
   case 10: return "Assign CPR and ventilation. Clear the airway, control external bleeding, relieve and seal the left chest, and restore blood reserve to at least 70 percent. Analyse and shock when advised. Support the right-leg fracture before the casualty can finish.";
  }
  return string.Empty;
 }
}

modded class SCR_CharacterDamageManagerComponent
{
 [RplProp()] protected int m_BCMMTrainingLesson;
 int BCMM_TrainingLesson() { return m_BCMMTrainingLesson; }
 void BCMM_SetTrainingLesson(int lesson)
 {
  if (!Replication.IsServer()) return;
  m_BCMMTrainingLesson = lesson;
  Replication.BumpMe();
 }
}
