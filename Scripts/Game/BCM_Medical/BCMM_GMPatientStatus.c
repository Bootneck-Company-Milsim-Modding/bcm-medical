[BaseContainerProps(), SCR_BaseEditorAttributeCustomTitle()]
class BCMM_GMPatientStatusAttribute : SCR_BaseEditorAttribute
{
 [Attribute("0")] protected int m_Metric;
 int Metric() { return m_Metric; }
 override bool BoolAllowDuplicate() { return true; }
 override bool IsSerializable() { return false; }
 override SCR_BaseEditorAttributeVar ReadVariable(Managed item,SCR_AttributesManagerEditorComponent manager)
 {
  SCR_EditableEntityComponent editable=SCR_EditableEntityComponent.Cast(item);
  if(!editable || !editable.GetOwner()) return null;
  SCR_CharacterDamageManagerComponent medical=SCR_CharacterDamageManagerComponent.Cast(editable.GetOwner().FindComponent(SCR_CharacterDamageManagerComponent));
  if(!medical || medical.IsDestroyed()) return null;
  BCMM_Patient p=medical.BCMM_GetPatient();
  if(m_Metric==0) return SCR_BaseEditorAttributeVar.CreateVector(Vector(p.HeartRate,p.SystolicPressure,p.OxygenSaturation*100));
  if(m_Metric==1) return SCR_BaseEditorAttributeVar.CreateVector(Vector(p.RespiratoryRate,medical.BCMM_DeathSecondsRemaining(),p.HypoxicDebtSeconds));
  int bleeding;
  for(int i=0;i<p.WoundCount();i++)
  {
   BCMM_Wound wound=p.WoundAt(i);
   if(wound.FlowMlPerSecond()>0 && wound.BodyZone>=0 && wound.BodyZone<7) bleeding=bleeding | (1<<wound.BodyZone);
  }
  int internalSources;
  for(int source=0;source<p.InternalBleedCount();source++) if(!p.InternalBleedAt(source).Repaired) internalSources++;
  if(m_Metric==2) return SCR_BaseEditorAttributeVar.CreateVector(Vector(bleeding,p.TotalExternalFlowMlPerSecond(),internalSources));
  return SCR_BaseEditorAttributeVar.CreateVector(Vector(p.Rhythm,p.Airway,p.Medication.IsSedated()));
 }
 override void WriteVariable(Managed item,SCR_BaseEditorAttributeVar var,SCR_AttributesManagerEditorComponent manager,int playerID) {}
}
class BCMM_GMPatientStatusUI : SCR_BaseEditorAttributeUIComponent
{
 protected TextWidget m_Text;
 protected int m_Metric;
 override void Init(Widget w,SCR_BaseEditorAttribute attribute)
 {
  m_Text=TextWidget.Cast(w.FindAnyWidget("PatientStatus"));
  if(m_Text) { m_Text.SetTextWrapping(true); m_Text.SetMinFontSize(12); m_Text.SetDesiredFontSize(16); }
  BCMM_GMPatientStatusAttribute row=BCMM_GMPatientStatusAttribute.Cast(attribute);
  if(row) m_Metric=row.Metric();
 }
 override void SetFromVar(SCR_BaseEditorAttributeVar var)
 {
  if(!m_Text || !var) return;
  vector v=var.GetVector();
  string text;
  if(m_Metric==0) text=string.Format("Heart rate: %1 bpm | BP (systolic): %2 mmHg | Oxygen: %3%%",Math.Round(v[0]),Math.Round(v[1]),Math.Round(v[2]));
  else if(m_Metric==1)
  {
   string death="not active";
   if(v[1]>=0) death=Math.Ceil(v[1]).ToString()+" s";
   text=string.Format("Breathing: %1 /min | Blood-zero death timer: %2 | Hypoxic debt: %3 s",Math.Round(v[0]),death,Math.Round(v[2]));
  }
  else if(m_Metric==2)
  {
   int mask=v[0];string locations;
   for(int i=0;i<7;i++) if(mask & (1<<i)) { if(!locations.IsEmpty()) locations+=", ";locations+=BCMM_ClinicalChecks.RegionName(i); }
   if(locations.IsEmpty()) locations="none";
   text=string.Format("External bleeding: %1 | Flow: %2 mL/s | Internal sources: %3",locations,v[1],v[2]);
  }
  else
  {
   array<string> rhythms={"Sinus","Ventricular fibrillation","Pulseless VT","PEA","Asystole"};
   array<string> airways={"Clear","Soft-tissue obstruction","Foreign material"};
   int rhythm=v[0];int airway=v[1];string sedation="No";
   if(v[2]>0.5) sedation="Yes";
   if(rhythm>=0 && rhythm<rhythms.Count() && airway>=0 && airway<airways.Count())
    text="Rhythm: "+rhythms[rhythm]+" | Airway: "+airways[airway]+" | Sedated: "+sedation;
  }
  m_Text.SetText(text+" (at inspection)");
 }
}
modded class SCR_CharacterDamageManagerComponent
{
 float BCMM_DeathSecondsRemaining()
 {
  if(!m_BCMMDepletion.IsActive()) return -1;
  float rate=m_BCMMPatient.Medication.StabilisationScale(m_BCMMClinicalSettings);
  if(BCMM_StretcherComponent.OnAnotherStretcher(GetOwner())) rate*=0.5;
  return Math.Max(0,m_BCMMDepletion.DeadlineSeconds()-BCMM_Now())/Math.Max(0.05,rate);
 }
}
