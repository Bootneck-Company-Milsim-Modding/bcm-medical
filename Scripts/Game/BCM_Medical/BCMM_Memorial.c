// Read-only inspection uses the replicated memorial; the corpse no longer exists.
modded class SCR_PlayerController
{
 protected int m_BCMMLastInspectedGraveToken;
 protected Widget m_BCMMGraveNotice;
 protected void BCMM_CloseGraveNotice()
 {
  if (m_BCMMGraveNotice) m_BCMMGraveNotice.RemoveFromHierarchy();
  m_BCMMGraveNotice=null;
 }
 int BCMM_LastInspectedGraveToken() { return m_BCMMLastInspectedGraveToken; }
 bool BCMM_InspectGraveLocal(IEntity grave)
 {
  if(GetGame().GetPlayerController()!=this || !grave)return false;
  ChimeraCharacter actor=ChimeraCharacter.Cast(GetControlledEntity());
  if(!actor || vector.Distance(actor.GetOrigin(),grave.GetOrigin())>3)return false;
  CharacterControllerComponent character=actor.GetCharacterController();
  if(!character || character.GetLifeState()!=ECharacterLifeState.ALIVE || character.IsUnconscious())return false;
  BCMM_GraveMarkerComponent marker=BCMM_GraveMarkerComponent.Cast(grave.FindComponent(BCMM_GraveMarkerComponent));
  if(!marker || marker.RemainsToken()<=0 || marker.DeceasedName().IsEmpty())return false;
  string message=WidgetManager.Translate("#BCMM-GraveMemorial");
  if(message.IsEmpty() || message=="#BCMM-GraveMemorial")message="%1 died in service of his country.";
  message=string.Format(message,marker.DeceasedName());
  if (!GetGame().GetWorkspace()) return false;
  if (!m_BCMMGraveNotice) m_BCMMGraveNotice=GetGame().GetWorkspace().CreateWidgets("{BA941AAABCDD0002}UI/layouts/BCMM/GraveNotice.layout");
  if (!m_BCMMGraveNotice) return false;
  TextWidget label=TextWidget.Cast(m_BCMMGraveNotice.FindAnyWidget("MemorialText"));
  if (!label) { BCMM_CloseGraveNotice(); return false; }
  label.SetTextWrapping(true); label.SetText(message);
  GetGame().GetCallqueue().Remove(BCMM_CloseGraveNotice);
  GetGame().GetCallqueue().CallLater(BCMM_CloseGraveNotice,5000);
  bool shown = true;
  if(shown)m_BCMMLastInspectedGraveToken=marker.RemainsToken();
  PrintFormat("BCMM_GRAVE_INSPECT token=%1 hintShown=%2 text=%3",marker.RemainsToken(),shown,message);
  return shown;
 }
}
