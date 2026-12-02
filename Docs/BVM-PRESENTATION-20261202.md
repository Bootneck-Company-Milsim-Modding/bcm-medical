# BVM inclusion and presentation — 2 December 2026

## Included item and upload

The Bag valve mask inventory item is Prefabs/Items/BCMM_BVM.et. It uses the packed PocketBVM mesh and is registered in the US, USSR and FIA inventory catalogs. Active assisted ventilation displays Prefabs/MedicalVisuals/BCMM_DeployedPocketBVM.et with PocketBVM_Squeeze.anm; the deployed prop is temporary, and the inventory item remains reusable.

The preserved actual 0.0.12 publisher PAK has SHA-256 d57be2007d771dcd824420f056ecae76616fb01b0815f725c2ac381bd49171f8, matching the archive audited before publication. Its entries include the BVM item, packed and deployed models, materials, squeeze animation and presentation script. This confirms inclusion in that upload; it does not establish which version a particular player's client currently has installed.

## Accepted fit correction

The owner identified that the mask should cover both the nose and mouth, with its narrow end over the nose. In this model the narrow end is nearest the bag. The model was oriented with that end upward but was placed too low. The face anchor now sits 30 mm higher and 20 mm farther outward in the animated head frame. The mask outline in the accepted frontal and side captures encloses the nose and mouth; no model inversion was required.

The production ventilation path was tested with the actual inventory BVM: start, temporary deployed prop, reusable original supply and prop removal after completion all passed. The hand targets follow the deployed prop frame, so the adjustment preserves their common reference. These are local PC checks on the reviewed base-game casualty, not universal face, uniform or multiplayer certification.

External evidence: C:/Users/ruanb/Downloads/Fast IO/BCM-Medical-Release-20261130.

- loose-20261202-155641/BVMReview: initial seven checks passed; original low placement visible.
- loose-20261202-160349/BVMReview: seven checks passed with corrected placement; bvm-active-0.bmp and bvm-active-1.bmp show front and side contact.
- loose-20261202-160529/summary.json: final accepted source; BVMReview seven, AppliedVisuals 700 and ReleaseAssets five assertions passed, with source unchanged throughout.
- cosmetic-20261202/published-bvm-inclusion.json: published archive hash and BVM entries.

The intermediate deeper oxygen-mask experiment introduced surface defects and was rejected. All original oxygen-mask files were restored and hash-verified; the rejected model and source backup remain external in cosmetic-20261202. No experimental model is part of the accepted change.

No Workshop upload was performed. The BVM inclusion predates this correction; the corrected face placement requires the next owner-controlled update.
