// Local render lights follow the authority-owned colour, including late joiners.
modded class BCMM_StretcherComponent
{
 [RplProp()] protected int m_BCMMCCPLightColour; // 0 blue, 1 red
 protected LightEntity m_BCMMCCPLight;
 int CCPLightColour(){return m_BCMMCCPLightColour;}
 bool CCPDeployed(){return GetOwner() && !GetOwner().GetParent() && !IsCarried();}
 bool CanChangeCCPLight(IEntity actor)
 {
  return CCPDeployed() && ActorCanUse(actor) && BCMM_MedicRole.IsMedic(actor);
 }
 bool SetCCPLightColour(IEntity actor,int colour)
 {
  if(!Replication.IsServer() || colour<0 || colour>1 || !CanChangeCCPLight(actor))return false;
  m_BCMMCCPLightColour=colour;Replication.BumpMe();RefreshCCPLight();return true;
 }
 override protected void OnPostInit(IEntity owner)
 {
  super.OnPostInit(owner);
  GetGame().GetCallqueue().CallLater(RefreshCCPLight,250,true);
 }
 protected void RefreshCCPLight()
 {
  if(System.IsConsoleApp())return;
  if(!CCPDeployed())
  {
   if(m_BCMMCCPLight)m_BCMMCCPLight.SetEnabled(false);
   return;
  }
  vector pose[4];GetOwner().GetWorldTransform(pose);
  vector position=pose[3]+pose[1]*0.14;
  Color colour=Color.FromInt(0xFF003CFF);
  if(m_BCMMCCPLightColour==1)colour=Color.FromInt(0xFFFF0000);
  if(!m_BCMMCCPLight)m_BCMMCCPLight=LightEntity.CreateLight(LightType.POINT,LightFlags.DIFFUSE_ONLY,5,colour,5,position);
  if(!m_BCMMCCPLight)return;
  m_BCMMCCPLight.SetOrigin(position);
  m_BCMMCCPLight.SetColor(colour,5);
  m_BCMMCCPLight.SetEnabled(true);
 }
 override protected void OnDelete(IEntity owner)
 {
  if(GetGame())GetGame().GetCallqueue().Remove(RefreshCCPLight);
  if(m_BCMMCCPLight)delete m_BCMMCCPLight;
  super.OnDelete(owner);
 }
}
class BCMM_CCPBlueLightAction : ScriptedUserAction
{
 protected int SelectedColour(){return 0;}
 override bool CanBeShownScript(IEntity user)
 {
  BCMM_StretcherComponent station=BCMM_StretcherComponent.Cast(GetOwner().FindComponent(BCMM_StretcherComponent));
  return station && station.CCPDeployed() && station.CCPLightColour()!=SelectedColour();
 }
 override bool CanBePerformedScript(IEntity user)
 {
  BCMM_StretcherComponent station=BCMM_StretcherComponent.Cast(GetOwner().FindComponent(BCMM_StretcherComponent));
  if(!BCMM_MedicRole.IsMedic(user)){SetCannotPerformReason("A medic must change the CCP marker light.");return false;}
  return station && station.CanChangeCCPLight(user);
 }
 override void PerformAction(IEntity pOwnerEntity,IEntity pUserEntity)
 {
  IEntity owner=pOwnerEntity;IEntity user=pUserEntity;
  if(owner!=GetOwner() || !Replication.IsServer())return;
  BCMM_StretcherComponent station=BCMM_StretcherComponent.Cast(owner.FindComponent(BCMM_StretcherComponent));
  if(station)station.SetCCPLightColour(user,SelectedColour());
 }
}
class BCMM_CCPRedLightAction : BCMM_CCPBlueLightAction
{
 protected override int SelectedColour(){return 1;}
}
