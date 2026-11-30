// Keep the native hand animation and original inventory item, but omit bulky
// BCM presentation props. Native use events also run on remote proxies.
modded class SCR_ConsumableItemComponent
{
 protected bool m_BCMMPropHidden;
 protected bool m_BCMMPropWasVisible;

 bool BCMM_HidesProcedureProp()
 {
  return BCMM_ProcedurePresentationEffect.Cast(m_ConsumableEffect) && !BCMM_InjectionPresentationEffect.Cast(m_ConsumableEffect);
 }

 protected void BCMM_HideProcedureProp()
 {
  IEntity owner = GetOwner();
  if (!owner || !BCMM_HidesProcedureProp()) return;
  if (!m_BCMMPropHidden) m_BCMMPropWasVisible = (owner.GetFlags() & EntityFlags.VISIBLE) != 0;
  m_BCMMPropHidden = true;
  owner.ClearFlags(EntityFlags.VISIBLE, false);
 }

 protected void BCMM_RestoreProcedureProp()
 {
  if (!m_BCMMPropHidden) return;
  IEntity owner = GetOwner();
  if (owner && m_BCMMPropWasVisible) owner.SetFlags(EntityFlags.VISIBLE, false);
  m_BCMMPropHidden = false;
 }

 override void ModeSwitch(EGadgetMode mode, IEntity charOwner)
 {
  BCMM_RestoreProcedureProp();
  super.ModeSwitch(mode, charOwner);
 }

 override protected void OnUseBegan(IEntity item, ItemUseParameters animParams)
 {
  super.OnUseBegan(item, animParams);
  BCMM_HideProcedureProp();
 }

 override protected void OnApplyToCharacter(IEntity item, bool successful, ItemUseParameters animParams)
 {
  BCMM_RestoreProcedureProp();
  super.OnApplyToCharacter(item, successful, animParams);
 }

 override void ModeClear(EGadgetMode mode)
 {
  // Restore before native inventory visibility takes over (storage/drop/stow).
  BCMM_RestoreProcedureProp();
  super.ModeClear(mode);
 }
}
