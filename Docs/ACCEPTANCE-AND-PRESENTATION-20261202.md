# BCM Medical acceptance and presentation — 2 December 2026

## Player acceptance

The owner reports successful testing of H and Escape, CPR, dropping/releasing the bag and related interactions. These are human-reported acceptance results, separate from the earlier automated keyboard attempts which remained unconfirmed. No controller or console acceptance is implied.

The owner accepts the current asset-permission evidence and credits for this project. Third-party terms and outstanding provenance facts in THIRD-PARTY-NOTICES.md remain unchanged; this decision is not a new grant from a contributor.

## Native presentation review

The isolated PC renderer reviewed applied chest devices, oxygen mask, pulse clip, IV and leg splints on the base US unarmed and rifleman loadouts. The original mask placement visibly let the nose intersect its front. The default maskOffsetForward is now 0.15 m (previously 0.13 m). Before/after captures show the nose intersection removed on both reviewed faces. Existing saved custom offsets are preserved; a saved 0.13 value needs an explicit GM adjustment to 0.15 to use the new fit.

External evidence: C:/Users/ruanb/Downloads/Fast IO/BCM-Medical-Release-20261130.

- loose-20261202-153336: eight original rendered views and 700 applied-device assertions passed before the cosmetic adjustment.
- loose-20261202-153621: fourteen additional captures, including side views and a supine unarmed casualty; all fourteen cosmetic-isolation assertions passed. The rifleman settled face down, so its lying face view is inconclusive.
- loose-20261202-153457: eight corrected rendered views; 700 applied-device assertions and 12 equipped-body-bag visibility assertions passed with production source unchanged during validation.
- loose-20261202-152235: hidden-bag checks and 948 bagging regression assertions passed before this presentation-only default change.

All screenshot evidence and diagnostic fixtures remain outside the addon. Assertions establish device state/geometry and isolation; visual inspection establishes the stated mask-fit finding. The shallow mask mesh still has visible side clearance rather than a fully conforming face seal; the offset repair does not remodel it. Carried binoculars, chest rigs and weapons can obscure/intersect chest props in some combinations. These captures do not certify all faces, third-party uniforms, gear or animations.

## Release and remaining operation testing

Published 0.0.12 remains the verified 30 November release. The owner plans to publish the equipped-body-bag visibility fix; no new upload is claimed here. The mask-fit adjustment is a subsequent local change for the next owner-controlled upload. The historical published PAK is not the current source snapshot.

Real authenticated account qualification/lives, reconnects, intended mission and full addon combination, longer sessions and operation-scale behaviour are deferred by the owner to actual milsim operations in the coming weeks. Old-save bag-storage migration and controller/console acceptance remain unverified. Local validation is substantially complete within its recorded scope; these deployment checks remain open.

Follow-up: [BVM inclusion and face-fit correction](BVM-PRESENTATION-20261202.md) records the subsequent BVM review. The deeper oxygen-mask prototype was rejected and the original source/compiled files restored with hash verification; the shallow-mask limitation above remains open.

Latest accepted revision: [oxygen-mask refinement and update handoff](OXYGEN-MASK-UPDATE-20261202.md) supersedes the earlier shallow-cup limitation for the reviewed base-game faces. It records the corrected facing, fit, packed checks and candidate hash.
