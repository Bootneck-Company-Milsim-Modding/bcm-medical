// Owner-only feedback for server-timed care when the medical menu is closed.
// This widget neither captures controls nor authorizes or completes treatment.
class BCMM_ProcedureHUD
{
 protected static Widget s_Root;
 protected static SCR_PlayerController s_Player;
 protected static string s_Message;
 protected static float s_MessageUntil;
 static void Notify(string message)
 {
  s_Player = SCR_PlayerController.Cast(GetGame().GetPlayerController());
  s_Message = message;
  s_MessageUntil = GetGame().GetWorld().GetWorldTime() + 5000;
 }
 static string Message()
 {
  if (GetGame().GetWorld().GetWorldTime() < s_MessageUntil) return s_Message;
  return "";
 }
 static void Reset()
 {
  if (s_Root) s_Root.RemoveFromHierarchy();
  s_Root = null;
  s_Player = null;
  s_Message = ""; s_MessageUntil = 0;
 }
 static void Update()
 {
  SCR_PlayerController player = SCR_PlayerController.Cast(GetGame().GetPlayerController());
  if (player != s_Player) Reset();
  s_Player = player;
  ChimeraCharacter actor;
  if (player) actor = ChimeraCharacter.Cast(player.GetControlledEntity());
  if (!actor || !actor.GetCharacterController() || actor.GetCharacterController().IsUnconscious() || actor.GetCharacterController().GetLifeState() != ECharacterLifeState.ALIVE || (!player.BCMM_HasProcedure() && !player.BCMM_Burying() && Message().IsEmpty()))
  {
   Reset();
   return;
  }
  if (BCMM_MedicalMenu.Current())
  {
   if (s_Root) s_Root.SetVisible(false);
   return;
  }
  if (!GetGame().GetWorkspace()) return;
  if (!s_Root) s_Root = GetGame().GetWorkspace().CreateWidgets("{7ED896AAC4412D30}UI/layouts/BCMM/ProcedureHUD.layout");
  if (!s_Root) return;
  s_Root.SetVisible(true);
  TextWidget label = TextWidget.Cast(s_Root.FindAnyWidget("ProcedureLabel"));
  string caption = Message();
  if (player.BCMM_Burying()) caption = "Burying casualty";
  else if (caption.IsEmpty()) caption = player.BCMM_ProcedureStatus();
  if (label) { label.SetTextWrapping(true); label.SetText(caption); }
  Widget hint = s_Root.FindAnyWidget("ProcedureHint");
  if (hint) hint.SetVisible(player.BCMM_HasProcedure());
  Widget track = s_Root.FindAnyWidget("ProgressTrack");
  Widget fill = s_Root.FindAnyWidget("ProgressFill");
  if (!track || !fill) return;
  bool progress = player.BCMM_Burying() || player.BCMM_HasProcedure();
  track.SetVisible(progress); fill.SetVisible(progress);
  if (!progress) return;
  float fraction = player.BCMM_ProcedureProgress();
  if (player.BCMM_Burying()) fraction = player.BCMM_BurialProgress();
  float width, height;
  track.GetScreenSize(width, height);
  FrameSlot.SetSize(fill, GetGame().GetWorkspace().DPIUnscale(width * fraction), 8);
 }
}
