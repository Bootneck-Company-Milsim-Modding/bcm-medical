# Third-party notices for BCM Medical

These notices preserve recorded sources and terms. They do not place third-party material under the [BCM licence](LICENSE.txt), grant missing permissions or certify that every asset is cleared. The [asset review](Docs/ASSET-LICENCE-REVIEW-20261130.md) records unresolved provenance and the difference between the selected runtime models and unused alternatives.

## Community contributors

Special recognition to **Tarpley** for providing the chest seal and BVM assets, and **Vamp** for providing the FAST IO assets. These contributor names and asset associations were confirmed by the project owner on 30 November 2026. This credit identifies the providers; it does not replace any underlying author/licence terms or establish a new redistribution grant.

## Known imported runtime sources

- **IPAD SP1 Automated External Defibrillator – AED**, R3D Reality ([author](https://sketchfab.com/redonemart), [source](https://sketchfab.com/3d-models/ipad-sp1-automated-external-defibrillator-aed-faff5cbba8734373bed35e00291bf9a1)). [CC BY 4.0](https://creativecommons.org/licenses/by/4.0/). Used for Assets/Medical/AED. The separate applied pads have another donor below.
- **Autoinjector**, Milch Frische ([author](https://sketchfab.com/MilchFrische), [source](https://sketchfab.com/3d-models/autoinjector-e426b178833847919a1ba24381d0066b)). [CC BY 4.0](https://creativecommons.org/licenses/by/4.0/). Used for GenericInjector and the Naloxone, NCD and TXA variants. The recoloured cap/grip variants retain the source body.
- **Oxygen Mask**, elouisetrewartha ([author](https://sketchfab.com/etrewartha), [source](https://sketchfab.com/3d-models/oxygen-mask-1614f4e9974c4789a0b09865d3b4a7f3)). [CC BY-NC 4.0](https://creativecommons.org/licenses/by-nc/4.0/). Used for Assets/Medical/OxygenMask and applied mask presentation. The 2 December revision retains the donor reservoir and replaces the cup with an original contoured BCM mesh and neutral clear material; the combined asset retains these donor terms. Noncommercial restriction remains applicable; this is not a commercial-use grant.

BCM modifications include unit/pivot and material adjustments, collision, LOD selection, texture-channel conversion, compiled Enfusion formats, placement/attachment and the injector cap recolours. No source author endorses BCM Medical. The CC licences' warranty disclaimers remain applicable. Preserve attribution, source/licence links and modification notices when sharing these portions.

## Bohemia Interactive samples and native game resources

Official [Arma Reforger Samples](https://github.com/BohemiaInteractive/Arma-Reforger-Samples), Bohemia Interactive a.s., provide the reference/sample character rig used by BCM's original casualty and CPR motion work. The relevant sample-derived portions remain under the [Arma Public Licence](https://www.bohemia.net/en/licenses/arma-public-license), including attribution, noncommercial and Arma-only conditions. Original BCM motion/source changes do not claim ownership of the sample rig. Existing notice: Source/Animations/BOHEMIA-SAMPLES-LICENSE.txt. Character comparison scenes in the separate supplied art handoff also contain sample geometry; they are authoring references, not a right to relicense Bohemia content.

Native game resources/fonts/animations referenced through the base-game dependency remain Bohemia's content. No ownership transfer or endorsement is implied. The custom BCM permission requirement does not override APL rights in APL-covered material or any rights granted independently by another applicable licence.

## Purchased donor credits and review status

The private receipt recovered on 30 November confirms nine CGTrader purchases on 27 October 2026. The following are source credits, not a blanket release grant. Product licences, actual imported-file mapping and incorporated-product requirements remain as recorded in the review.

| Purchased source | Author | Related selection / caution |
| --- | --- | --- |
| [AED Defibrillator](https://www.cgtrader.com/3d-models/science/medical/aed-defibrillator) | epicvrassets | Separate AED pads and upper/lower applied pads; main AED uses the CC source above |
| [Medical Splint I PBR Model I Game Ready](https://www.cgtrader.com/3d-models/science/medical/medical-splint-i-pbr-model-i-game-ready) | MKM-3D | Inventory splint donor |
| [Cannula](https://www.cgtrader.com/3d-models/science/medical/cannula-511dc2a4-8fff-4ff7-97d9-5ff560ac3939) | cedgeproductions | Purchase found; confirm exact mapping to supplied TS_MDL_Cannula source |
| [Ambu bag](https://www.cgtrader.com/3d-models/industrial/other/ambu-bag-cc906f25-edfe-47b7-8c12-4a499b8b3d0e) | Asset-World | Older BVM donor, distinct from independently created PocketBVM handoff |
| [Medical Survival Kit I PBR Model I Game Ready](https://www.cgtrader.com/3d-models/science/medical/medical-survival-kit-i-pbr-model-i-game-ready) | MKM-3D | SurgeryKit donor |
| [Medical Military Health Pouch I PBR Model I Game Ready](https://www.cgtrader.com/3d-models/science/medical/medical-military-health-pouch-i-pbr-model-i-game-ready) | MKM-3D | SutureKit donor |
| [blood bag medical](https://www.cgtrader.com/3d-models/science/medical/blood-bag-medical-e1dfaa40-24d4-4c94-b826-1c103766cf43) | iQeno | Receipt for the later high-detail donor; does not establish rights for the separate earlier blood+_bag source |
| [VAC MEDICAL DEVICE](https://www.cgtrader.com/3d-models/electronics/other/vac-medical-device) | adjeialbert26 | Suction donor |
| [Parts of medical injection instruments](https://www.cgtrader.com/3d-models/science/medical/parts-of-medical-injection-instruments) | karimghahramanpour | Assorted donor set; current listing is Editorial (no AI). No runtime mapping was established in this review; do not treat purchase as game-redistribution permission |

## Original reconstruction handoff and unresolved donors

The 17 November handoff describes FAST1 applicator/retained assembly, Pocket BVM and HyFin-style props as independently created game art with original/approximate label artwork. It identifies Bohemia reference geometry separately. Preserve that provenance; do not claim manufacturer endorsement. This record is stronger than the earlier export-only inventory, but does not resolve the unrelated Guedel, paid-model or body-bag donor gaps.

Other unresolved origins include the selected Better Epinephrine/Better Injector, Better Morphine, Better Pulse Oximiter, earlier fluid bag, field stretcher, monitor, laryngoscope, old chest seal, legacy body-bag/corpse source and Guedel export. Do not substitute credits/licences from similarly named alternate models. See the review for exact paths and required evidence.

The staged Thingiverse oral airway by maxmesulius is a different source from the current Guedel export. Its embedded Attribution-ShareAlike notice lacks a version in the supplied text. It is not licensed as original BCM work by this file. Source: https://www.thingiverse.com/thing:6515529.

## Distribution placement

The audited runtime PAK excludes Markdown/TXT source notices. These notices and the BCM licence must therefore be made available through the Workshop licence/description and accompanying distribution documentation before public release. A source-tree file alone is not proof that users receive attribution. The current publisher manifest has not been generated or checked because the native publisher denied author/contributor access.
