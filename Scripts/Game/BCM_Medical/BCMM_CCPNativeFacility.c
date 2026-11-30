// Register the deployed CCP with the native HEAL support-station service.
[ComponentEditorProps(category: "GameScripted/BCM Medical")]
class BCMM_CCPNativeHealSupportStationComponentClass : SCR_HealSupportStationComponentClass {}
class BCMM_CCPNativeHealSupportStationComponent : SCR_HealSupportStationComponent
{
 override float GetRange(){return BCMM_TreatmentAccess.Setting("medicalFacilityRangeMetres");}
 override bool IsEnabled()
 {
  BCMM_StretcherComponent stretcher=BCMM_StretcherComponent.Cast(GetOwner().FindComponent(BCMM_StretcherComponent));
  return super.IsEnabled() && stretcher && stretcher.CCPDeployed();
 }
 override void OnExecutedServer(notnull IEntity actionOwner,notnull IEntity actionUser,notnull SCR_BaseUseSupportStationAction action)
 {
  SCR_BaseDamageHealSupportStationAction healing=SCR_BaseDamageHealSupportStationAction.Cast(action);
  SCR_CharacterDamageManagerComponent medical;
  if(healing)medical=SCR_CharacterDamageManagerComponent.Cast(healing.GetActionDamageManager());
  float before;if(medical && medical.GetBloodHitZone())before=medical.GetBloodHitZone().GetHealth();
  super.OnExecutedServer(actionOwner,actionUser,action);
  // Count only native blood actually restored: a facility rescue must clear the
  // same depletion gate as a real fluid delivery, without resetting injuries.
  if(medical && medical.GetBloodHitZone())
   medical.BCMM_RecordTypedFluid(Math.Max(0,medical.GetBloodHitZone().GetHealth()-before),BCMM_FluidKind.WHOLE_BLOOD,before);
 }
 override bool IsValid(IEntity actionOwner,IEntity actionUser,SCR_BaseUseSupportStationAction action,vector actionPosition,out ESupportStationReasonInvalid reasonInvalid,out int supplyAmount)
 {
  if(!actionOwner || !actionUser || vector.Distance(actionUser.GetOrigin(),GetPosition())>GetRange())
  {reasonInvalid=ESupportStationReasonInvalid.NOT_IN_RANGE;supplyAmount=0;return false;}
  return super.IsValid(actionOwner,actionUser,action,actionPosition,reasonInvalid,supplyAmount);
 }
}

modded class SCR_HealSupportStationAction
{
 protected IEntity m_BCMMCCPCaregiver;
 override void OnActionStart(IEntity pUserEntity)
 {
  m_BCMMCCPCaregiver=pUserEntity;super.OnActionStart(pUserEntity);
 }
 protected float BCMM_CCPProgressScale()
 {
  if(BCMM_MedicalFacilityComponent.Supports(m_BCMMCCPCaregiver,GetOwner()))return Math.Max(1,BCMM_TreatmentAccess.Setting("ccpTreatmentSpeedMultiplier"));
  return 1;
 }
 override float GetActionProgressScript(float fProgress,float timeSlice)
 {
  return super.GetActionProgressScript(fProgress,timeSlice*BCMM_CCPProgressScale());
 }
 protected override bool LoopActionUpdate(float timeSlice)
 {
  return super.LoopActionUpdate(timeSlice*BCMM_CCPProgressScale());
 }
}
