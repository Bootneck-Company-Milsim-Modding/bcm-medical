class BCMM_MedicExamPass
{
 string PlayerName;
 string ReforgerId;
 string PassedAtUTC;
 int ExamVersion;
 int Casualties;
 int Saved;
 int ScorePercent;
}

class BCMM_MedicQualifications
{
 protected static const string FILE = "$profile:BCMMedicalExaminationsPassed.json";
 protected static ref array<ref BCMM_MedicExamPass> s_Passes;

 static string GetReforgerIdentity(int playerId)
 {
  if (!Replication.IsServer() || playerId <= 0) return string.Empty;
  UUID identity = SCR_PlayerIdentityUtils.GetPlayerIdentityId(playerId);
  if (identity.IsNull()) return string.Empty;
  string key = identity;
  key.ToLower();
  return key;
 }

 protected static bool Load()
 {
  if (s_Passes) return true;
  array<ref BCMM_MedicExamPass> entries = {};
  if (FileIO.FileExists(FILE))
  {
   JsonLoadContext data = new JsonLoadContext();
   int version;
   if (!data.LoadFromFile(FILE) || !data.ReadValue("version", version) || version != 1 || !data.ReadValue("passes", entries) || !entries)
   {
    Print("BCM Medical: invalid examination pass file " + FILE, LogLevel.ERROR);
    return false;
   }
  }
  s_Passes = entries;
  return true;
 }

 static bool IsQualified(string identity)
 {
  if (!Replication.IsServer() || identity.IsEmpty() || !Load()) return false;
  foreach (BCMM_MedicExamPass entry : s_Passes)
  {
   if (!entry || entry.Casualties < 1 || entry.Saved > entry.Casualties || entry.Saved * 100 < entry.Casualties * 80) continue;
   string recordedIdentity = entry.ReforgerId;
   recordedIdentity.ToLower();
   if (recordedIdentity == identity) return true;
  }
  return false;
 }

 static bool RecordPass(int playerId, string identity, int saved, int total)
 {
  // The examination rechecks the candidate's identity before scoring each case.
  if (!Replication.IsServer() || playerId <= 0 || identity.IsEmpty() || total < 1 || saved > total || saved * 100 < total * 80 || !Load()) return false;
  BCMM_MedicExamPass entry = new BCMM_MedicExamPass();
  entry.PlayerName = GetGame().GetPlayerManager().GetPlayerName(playerId);
  entry.ReforgerId = identity;
  entry.PassedAtUTC = SCR_DateTimeHelper.GetDateTimeUTC();
  entry.ExamVersion = 1;
  entry.Casualties = total;
  entry.Saved = saved;
  entry.ScorePercent = saved * 100 / total;
  return SavePass(entry);
 }

 protected static bool SavePass(BCMM_MedicExamPass entry)
 {
  s_Passes.Insert(entry);

  JsonSaveContext data = new JsonSaveContext();
  data.WriteValue("version", 1);
  data.WriteValue("passes", s_Passes);
  if (data.SaveToFile(FILE)) return true;
  s_Passes.Remove(s_Passes.Count() - 1);
  Print("BCM Medical: could not save examination pass file " + FILE, LogLevel.ERROR);
  return false;
 }
}

modded class SCR_BaseGameMode
{
 override void OnPlayerAuditSuccess(int iPlayerID)
 {
  super.OnPlayerAuditSuccess(iPlayerID);
  SCR_PlayerController player = SCR_PlayerController.Cast(GetGame().GetPlayerManager().GetPlayerController(iPlayerID));
  if (player) player.BCMM_RefreshMedicQualification(player.GetControlledEntity());
 }
}

modded class SCR_PlayerController
{
 override void OnControlledEntityChanged(IEntity from, IEntity to)
 {
  super.OnControlledEntityChanged(from, to);
  if (from != to && Replication.IsServer())
  {
   BCMM_SetBodyQualification(from, false);
   BCMM_RefreshMedicQualification(to);
  }
 }

 void BCMM_RefreshMedicQualification(IEntity body)
 {
  if (!Replication.IsServer() || !body) return;
  BCMM_SetBodyQualification(body, BCMM_MedicQualifications.IsQualified(BCMM_MedicQualifications.GetReforgerIdentity(GetPlayerId())));
 }

 protected void BCMM_SetBodyQualification(IEntity body, bool qualified)
 {
  if (!body) return;
  SCR_CharacterDamageManagerComponent medical = SCR_CharacterDamageManagerComponent.Cast(body.FindComponent(SCR_CharacterDamageManagerComponent));
  if (medical) medical.BCMM_SetQualifiedMedic(qualified);
 }
}
