// Display catalogue for the standalone BCM controls panel.
class BCMM_ControlCatalog
{
 static void Build(int category, array<string> keys, array<string> labels, array<string> descriptions)
 {
  if (category == 0)
  {
   keys.Insert("livesEnabled"); labels.Insert("Limit player lives"); descriptions.Insert("Limit how many deployments each player receives.");
   keys.Insert("totalLives"); labels.Insert("Total lives including initial deployment"); descriptions.Insert("Starting lives, including the first deployment. One means a single life.");
  }
  if (category == 1)
  {
   keys.Insert("suppressionEnabled"); labels.Insert("Suppression enabled"); descriptions.Insert("Enable suppression effects from nearby incoming fire.");
   keys.Insert("suppressionReleaseSeconds"); labels.Insert("Suppression release (seconds)"); descriptions.Insert("How long suppression takes to fade after incoming fire stops.");
   keys.Insert("suppressionBlurPercent"); labels.Insert("Suppression blur (%)"); descriptions.Insert("Base blur strength. The blur multiplier also scales this effect.");
   keys.Insert("suppressionVignettePercent"); labels.Insert("Suppression vignette (%)"); descriptions.Insert("Base strength of darkened screen edges during suppression.");
   keys.Insert("suppressionBlurMultiplier"); labels.Insert("Suppression blur multiplier"); descriptions.Insert("Scale blur intensity. Zero disables blur only.");
   keys.Insert("suppressionVignetteMultiplier"); labels.Insert("Suppression vignette multiplier"); descriptions.Insert("Scale edge darkening. Zero disables edge darkening only.");
  }
  if (category == 2)
  {
   keys.Insert("medicOnlySurgery"); labels.Insert("Only medics may perform surgery"); descriptions.Insert("Restrict suturing, extraction and surgical repairs to assigned medics.");
   keys.Insert("medicOnlyAED"); labels.Insert("Only medics may operate AEDs"); descriptions.Insert("Restrict AED pads, analysis and shocks to assigned medics.");
   keys.Insert("medicOnlyFluids"); labels.Insert("Only medics may insert IVs and administer fluids"); descriptions.Insert("Restrict IV access and fluid administration to assigned medics.");
   keys.Insert("medicOnlyAdvancedAirway"); labels.Insert("Only medics may perform advanced airway procedures"); descriptions.Insert("Restrict advanced airway procedures to assigned medics.");
   keys.Insert("medicOnlyMedication"); labels.Insert("Only medics may administer injectable medication"); descriptions.Insert("Restrict injectable medication to assigned medics.");
   keys.Insert("txaMedicOnly"); labels.Insert("TXA restricted to medics"); descriptions.Insert("Restrict TXA to assigned medics. IV access is still required.");
   keys.Insert("medicOnlyOxygen"); labels.Insert("Oxygen connection requires medic"); descriptions.Insert("Restrict oxygen connection and removal to assigned medics.");
   keys.Insert("fentanylMedicOnly"); labels.Insert("Fentanyl requires medic"); descriptions.Insert("Restrict fentanyl to assigned medics.");
  }
 }
 static bool Contains(string key)
 {
  array<string> keys = {}, labels = {}, descriptions = {};
  for (int i = 0; i < 3; i++) Build(i, keys, labels, descriptions);
  return keys.Contains(key);
 }
}
