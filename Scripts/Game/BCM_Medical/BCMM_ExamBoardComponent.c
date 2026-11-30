class BCMM_ExamBoardComponentClass : BCMM_Training_SpawnerComponentClass {}

class BCMM_ExamBoardComponent : BCMM_Training_SpawnerComponent
{
 static const int CASE_COUNT = 5;
 static const int PASS_COUNT = 4;
 static const int CASE_TIME_MS = 300000;
 static const int USE_RANGE = 3;

 [RplProp()] protected bool m_ExamActive;
 [RplProp()] protected int m_CandidatePlayerId;
 protected SCR_PlayerController m_Candidate;
 protected string m_Identity;
 protected int m_Case;
 protected int m_Saved;
 protected SCR_ChimeraCharacter m_Patient;
 protected float m_Deadline;
 protected float m_StableSince;
 protected bool m_Prepared;

 override protected void EOnInit(IEntity owner) {}
 override void RequestBuilderOperation(BCMM_Training_EBuilderOperation operation) {}

 override protected void OnDelete(IEntity owner)
 {
  if (Replication.IsServer() && m_ExamActive) End(SessionName() + " ended because the board was removed.");
  super.OnDelete(owner);
 }

 static bool IsExamPatient(IEntity patient)
 {
  if (!patient) return false;
  SCR_CharacterDamageManagerComponent medical = SCR_CharacterDamageManagerComponent.Cast(patient.FindComponent(SCR_CharacterDamageManagerComponent));
  return medical && medical.BCMM_IsExaminationCasualty();
 }

 bool IsExamActive() { return m_ExamActive; }
 bool IsCandidate(int playerId) { return m_ExamActive && playerId > 0 && m_CandidatePlayerId == playerId; }
 protected string SessionName() { return "Medical examination"; }
 protected bool RequiresIdentity() { return true; }
 protected int CaseTimeLimit() { return CASE_TIME_MS; }
 protected void MarkPatient(SCR_CharacterDamageManagerComponent medical) { medical.BCMM_MarkExaminationCasualty(); }

 bool CanUse(IEntity user)
 {
  SCR_ChimeraCharacter character = SCR_ChimeraCharacter.Cast(user);
  if (!character || character.IsInVehicle() || vector.Distance(GetOwner().GetOrigin(), user.GetOrigin()) > USE_RANGE) return false;
  CharacterControllerComponent control = character.GetCharacterController();
  return control && control.GetLifeState() == ECharacterLifeState.ALIVE && !control.IsUnconscious();
 }

 void Request(SCR_PlayerController player, bool cancel)
 {
  if (!Replication.IsServer() || !player || !CanUse(player.GetControlledEntity())) return;
  if (cancel)
  {
   if (m_Candidate == player) End(SessionName() + " ended.");
   return;
  }
  if (m_ExamActive || player.BCMM_ActiveExam()) return;
  string identity = BCMM_MedicQualifications.GetReforgerIdentity(player.GetPlayerId());
  if (RequiresIdentity() && identity.IsEmpty())
  {
   player.BCMM_ExamNotice("Your Reforger identity is unavailable. Join an authenticated server to take the exam.");
   return;
  }
  m_Candidate = player;
  m_CandidatePlayerId = player.GetPlayerId();
  m_Identity = identity;
  m_ExamActive = true;
  m_Candidate.BCMM_SetActiveExam(this);
  m_Case = 0;
  m_Saved = 0;
  Replication.BumpMe();
  BeginCase();
 }

 protected void BeginCase()
 {
  if (!CandidatePresent())
  {
   End(SessionName() + " ended because the player left the server.");
   return;
  }
  m_Patient = SpawnCasualty("0 0 3");
  SCR_CharacterDamageManagerComponent medical;
  if (m_Patient) medical = SCR_CharacterDamageManagerComponent.Cast(m_Patient.GetDamageManager());
  if (!medical)
  {
   End(SessionName() + " ended because a casualty could not be created.");
   return;
  }
  MarkPatient(medical);
  m_Prepared = false;
  m_StableSince = -1;
  GetGame().GetCallqueue().CallLater(PrepareCase, PROFILE_APPLY_DELAY_MS);
 }

 protected void PrepareCase()
 {
  if (!CandidatePresent())
  {
   End(SessionName() + " ended because the player left the server.");
   return;
  }
  if (!m_Patient)
  {
   End(SessionName() + " ended because the casualty disappeared during setup.");
   return;
  }
  PrepareCasualty(m_Patient, BuildCase(m_Case));
  m_Prepared = true;
  m_Deadline = GetOwner().GetWorld().GetWorldTime() + CaseTimeLimit();
  AnnounceCase();
  GetGame().GetCallqueue().CallLater(CheckCase, 500, true);
 }

 protected void AnnounceCase()
 {
  Notice(string.Format("Casualty %1 of %2. %3 saved so far. You have five minutes for this casualty.", m_Case + 1, CASE_COUNT, m_Saved));
 }

 protected bool CandidatePresent()
 {
  return m_Candidate && GetGame().GetPlayerManager().GetPlayerController(m_Candidate.GetPlayerId()) == m_Candidate
   && (!RequiresIdentity() || BCMM_MedicQualifications.GetReforgerIdentity(m_Candidate.GetPlayerId()) == m_Identity);
 }

 protected void CheckCase()
 {
  if (!CandidatePresent())
  {
   End(SessionName() + " ended because the player left the server.");
   return;
  }
  if (!m_Prepared) return;
  if (!m_Patient)
  {
   ResolveCase(false, "Casualty lost.");
   return;
  }
  CharacterControllerComponent control = m_Patient.GetCharacterController();
  SCR_CharacterDamageManagerComponent medical = SCR_CharacterDamageManagerComponent.Cast(m_Patient.GetDamageManager());
  if (!control || !medical || medical.IsDestroyed() || control.GetLifeState() == ECharacterLifeState.DEAD)
  {
   ResolveCase(false, "Casualty died.");
   return;
  }
  float now = GetOwner().GetWorld().GetWorldTime();
  if (CaseTimeLimit() > 0 && now >= m_Deadline)
  {
   ResolveCase(false, "Time ran out.");
   return;
  }
  if (!IsRecovered(m_Patient, control, medical))
  {
   m_StableSince = -1;
   return;
  }
  if (m_StableSince < 0) m_StableSince = now;
  if (now - m_StableSince >= 3000) ResolveCase(true, "Casualty saved.");
 }

 protected bool IsRecovered(SCR_ChimeraCharacter patient, CharacterControllerComponent control, SCR_CharacterDamageManagerComponent medical)
 {
  if (control.GetLifeState() != ECharacterLifeState.ALIVE || control.IsUnconscious()
   || control.GetStance() != ECharacterStance.STAND || control.IsChangingStance()
   || patient.IsInVehicle() || patient.GetParent()) return false;
  BCMM_Patient state = medical.BCMM_GetPatient();
  return state.HasSpontaneousCirculation && !state.Terminal && state.Airway == BCMM_AirwayCondition.PATENT
   && !state.LeftChest.Tension && !state.RightChest.Tension && BleedingControlled(medical, state);
 }

 protected bool BleedingControlled(SCR_CharacterDamageManagerComponent medical, BCMM_Patient state)
 {
  for (int i = 0; i < state.WoundCount(); i++)
  {
   BCMM_Wound wound = state.WoundAt(i);
   if (wound && wound.FlowMlPerSecond() > 0.001 && !medical.GetGroupTourniquetted(BCMM_ClinicalChecks.NativeGroup(wound.BodyZone))) return false;
  }
  return true;
 }

 protected void ResolveCase(bool saved, string message)
 {
  if (saved) m_Saved++;
  m_Case++;
  ClearCase();
  if (m_Case < CASE_COUNT)
  {
   m_Candidate.BCMM_ExamNotice(message + " Next casualty in eight seconds.");
   GetGame().GetCallqueue().CallLater(BeginCase, 8000);
   return;
  }
  string score = string.Format("%1 of %2 saved (%3 percent).", m_Saved, CASE_COUNT, m_Saved * 100 / CASE_COUNT);
  if (m_Saved < PASS_COUNT)
  {
   End("Medical examination failed. " + score);
   return;
  }
  if (!BCMM_MedicQualifications.RecordPass(m_Candidate.GetPlayerId(), m_Identity, m_Saved, CASE_COUNT))
  {
   End("Passing score. " + score + " The server could not save your qualification. Contact an administrator.");
   return;
  }
  m_Candidate.BCMM_RefreshMedicQualification(m_Candidate.GetControlledEntity());
  End("Congratulations! You passed the medical examination and earned the BCM medic role. " + score);
 }

 protected void ClearCase()
 {
  GetGame().GetCallqueue().Remove(PrepareCase);
  GetGame().GetCallqueue().Remove(CheckCase);
  if (m_Patient) SCR_EntityHelper.DeleteEntityAndChildren(m_Patient);
  m_Patient = null;
  m_Prepared = false;
 }

 protected void End(string message)
 {
  GetGame().GetCallqueue().Remove(BeginCase);
  ClearCase();
  if (m_Candidate)
  {
   m_Candidate.BCMM_SetActiveExam(null);
   Notice(message);
  }
  m_Candidate = null;
  m_CandidatePlayerId = 0;
  m_Identity = string.Empty;
  m_ExamActive = false;
  Replication.BumpMe();
 }

 protected void Notice(string message)
 {
  m_Candidate.BCMM_BoardNotice(message, SessionName());
 }

 protected BCMM_Training_CasualtySpec BuildCase(int index)
 {
  BCMM_Training_CasualtySpec spec = new BCMM_Training_CasualtySpec();
  switch (index)
  {
   case 0:
    spec.AddWound(BCMM_Training_EBodyPart.LEFT_ARM, BCMM_Training_ESeverity.MINOR, true);
    break;
   case 1:
    spec.AddWound(BCMM_Training_EBodyPart.RIGHT_ARM, BCMM_Training_ESeverity.MODERATE, true);
    spec.AddWound(BCMM_Training_EBodyPart.LEFT_LEG, BCMM_Training_ESeverity.SEVERE, true);
    spec.m_eBloodLoss = BCMM_Training_EBloodLoss.CLASS_1;
    break;
   case 2:
    spec.AddWound(BCMM_Training_EBodyPart.RIGHT_LEG, BCMM_Training_ESeverity.SEVERE, true);
    spec.AddWound(BCMM_Training_EBodyPart.LEFT_ARM, BCMM_Training_ESeverity.MODERATE, true);
    spec.m_eBloodLoss = BCMM_Training_EBloodLoss.CLASS_2;
    spec.m_eConsciousness = BCMM_Training_EConsciousness.UNCONSCIOUS;
    spec.m_bAirwayObstructed = true;
    break;
   case 3:
    spec.AddWound(BCMM_Training_EBodyPart.CHEST, BCMM_Training_ESeverity.MODERATE, true);
    spec.AddWound(BCMM_Training_EBodyPart.LEFT_LEG, BCMM_Training_ESeverity.SEVERE, true);
    spec.m_eBloodLoss = BCMM_Training_EBloodLoss.CLASS_2;
    spec.m_eConsciousness = BCMM_Training_EConsciousness.UNCONSCIOUS;
    spec.m_ePneumothorax = BCMM_Training_EPneumothorax.TENSION;
    break;
   case 4:
    spec.AddWound(BCMM_Training_EBodyPart.RIGHT_ARM, BCMM_Training_ESeverity.SEVERE, true);
    spec.AddWound(BCMM_Training_EBodyPart.CHEST, BCMM_Training_ESeverity.MODERATE, true);
    spec.AddWound(BCMM_Training_EBodyPart.RIGHT_LEG, BCMM_Training_ESeverity.CRITICAL, true);
    spec.m_eBloodLoss = BCMM_Training_EBloodLoss.CLASS_3;
    spec.m_eConsciousness = BCMM_Training_EConsciousness.CARDIAC_ARREST;
    spec.m_ePneumothorax = BCMM_Training_EPneumothorax.TENSION;
    spec.m_bAirwayOccluded = true;
    break;
  }
  return spec;
 }
}

modded class SCR_CharacterDamageManagerComponent
{
 [RplProp()] protected bool m_BCMMExaminationCasualty;
 bool BCMM_IsExaminationCasualty() { return m_BCMMExaminationCasualty; }
 void BCMM_MarkExaminationCasualty()
 {
  if (!Replication.IsServer()) return;
  m_BCMMExaminationCasualty = true;
  Replication.BumpMe();
 }
}

modded class SCR_PlayerController
{
 protected BCMM_ExamBoardComponent m_BCMMActiveExam;
 BCMM_ExamBoardComponent BCMM_ActiveExam() { return m_BCMMActiveExam; }
 void BCMM_SetActiveExam(BCMM_ExamBoardComponent board) { m_BCMMActiveExam = board; }

 void BCMM_RequestExam(IEntity board, bool cancel)
 {
  if (GetGame().GetPlayerController() != this || !board) return;
  if (Replication.IsServer())
  {
   BCMM_ExamBoardComponent component = BCMM_ExamBoardComponent.Cast(board.FindComponent(BCMM_ExamBoardComponent));
   if (component) component.Request(this, cancel);
   return;
  }
  RplId boardId = BCMM_BodyBagComponent.Id(board);
  if (boardId != RplId.Invalid()) Rpc(BCMM_AskExam, boardId, cancel);
 }

 [RplRpc(RplChannel.Reliable, RplRcver.Server)]
 protected void BCMM_AskExam(RplId boardId, bool cancel)
 {
  IEntity board = BCMM_BodyBagComponent.Resolve(boardId);
  if (!board) return;
  BCMM_ExamBoardComponent component = BCMM_ExamBoardComponent.Cast(board.FindComponent(BCMM_ExamBoardComponent));
  if (component) component.Request(this, cancel);
 }

 void BCMM_ExamNotice(string message)
 {
  BCMM_BoardNotice(message, "BCM Medical Examination");
 }

 void BCMM_BoardNotice(string message, string title)
 {
  if (!Replication.IsServer()) return;
  if (GetGame().GetPlayerController() == this) BCMM_ReceiveExamNotice(message, title);
  else Rpc(BCMM_ReceiveExamNotice, message, title);
 }

 [RplRpc(RplChannel.Reliable, RplRcver.Owner)]
 protected void BCMM_ReceiveExamNotice(string message, string title)
 {
  SCR_HintManagerComponent.ShowCustomHint(message, title, 8);
 }
}

class BCMM_StartExamAction : ScriptedUserAction
{
 protected bool IsCancel() { return false; }
 override bool HasLocalEffectOnlyScript() { return true; }
 override bool CanBeShownScript(IEntity user)
 {
  BCMM_ExamBoardComponent board = BCMM_ExamBoardComponent.Cast(GetOwner().FindComponent(BCMM_ExamBoardComponent));
  if (!board) return false;
  if (!IsCancel()) return !board.IsExamActive();
  PlayerController player = GetGame().GetPlayerController();
  return player && player.GetControlledEntity() == user && board.IsCandidate(player.GetPlayerId());
 }
 override bool CanBePerformedScript(IEntity user)
 {
  BCMM_ExamBoardComponent board = BCMM_ExamBoardComponent.Cast(GetOwner().FindComponent(BCMM_ExamBoardComponent));
  return board && board.CanUse(user);
 }
 override void PerformAction(IEntity pOwnerEntity, IEntity pUserEntity)
 {
  SCR_PlayerController player = SCR_PlayerController.Cast(GetGame().GetPlayerController());
  if (player && player.GetControlledEntity() == pUserEntity) player.BCMM_RequestExam(pOwnerEntity, IsCancel());
 }
}

class BCMM_CancelExamAction : BCMM_StartExamAction
{
 override protected bool IsCancel() { return true; }
}
