modded class SCR_CharacterDamageManagerComponent
{
 [RplProp()] protected int m_BCMMVentilationVisualToken;
 [RplProp()] protected float m_BCMMVentilationVisualSeconds;
 [RplProp()] protected WorldTimestamp m_BCMMVentilationVisualStart;
 [RplProp()] protected RplId m_BCMMVentilationMedic = RplId.Invalid();

 IEntity BCMM_VentilationMedic() { return BCMM_BodyBagComponent.Resolve(m_BCMMVentilationMedic); }

 int BCMM_VentilationVisualToken() { return m_BCMMVentilationVisualToken; }
 float BCMM_VentilationVisualSeconds() { return m_BCMMVentilationVisualSeconds; }

 float BCMM_VentilationVisualElapsed()
 {
  ChimeraWorld world = ChimeraWorld.CastFrom(GetGame().GetWorld());
  return Math.Max(0,world.GetServerTimestamp().DiffSeconds(m_BCMMVentilationVisualStart));
 }

 void BCMM_BeginVentilationVisual(int token, float seconds, IEntity medic)
 {
  m_BCMMVentilationMedic = BCMM_BodyBagComponent.Id(medic);
  m_BCMMVentilationVisualSeconds = seconds;
  m_BCMMVentilationVisualStart = ChimeraWorld.CastFrom(GetGame().GetWorld()).GetServerTimestamp();
  m_BCMMVentilationVisualToken = token;
  Replication.BumpMe();
 }

 void BCMM_EndVentilationVisual(int token)
 {
  if (m_BCMMVentilationVisualToken != token) return;
  m_BCMMVentilationMedic = RplId.Invalid();
  m_BCMMVentilationVisualToken = 0;
  m_BCMMVentilationVisualSeconds = 0;
  Replication.BumpMe();
 }
}
