# Publisher reinspection — correct account, 30 November 2026

**Access is now confirmed. Nothing was published, and no publisher metadata was edited.** The actual main project MCBMedical / 6AB4B3F3FD215919 was opened. The previous author/contributor denial is resolved. The publisher dialog was closed after inspection; the main Workbench project remains open.

## Saved listing observed

- Title BCM Medical; category SYSTEMS; tag BCM.
- Current licence APL-ND. A Custom licence option exists but was not selected. The original-BCM-only licence is present at root LICENSE.txt, satisfying the documented source-file location for a future custom-licence bundle. Prior valid grants and third-party rights remain excepted; changing the dropdown cannot revoke those grants.
- Proposed update 0.0.12 over previous 0.0.11; visibility Test.
- Contributors, screenshots and update change notes are empty. No contributor was added and no visibility/version was changed.
- Preview PNG exists and decodes: 1672x941, 2,063,626 bytes. The official documentation states a 2 MB maximum. It is above 2,000,000 bytes but below 2 MiB; the actual publisher threshold was not exercised. Use a smaller preview for margin or verify the native preflight before upload.

## Listing corrections prepared locally

The 3,818-character saved description ends mid-sentence at “dedicated combat medics”. Its medication list duplicates naloxone, its “over270” setting summary is dated, and it has no third-party author/licence/modification credits. Body-recovery wording needs to make clear that wanted gear must be retrieved before bagging: completed bagging deletes remaining gear and filled bags have no Search action. The current listing also omits the examination/training checkpoint.

A corrected description and update notes are saved externally in publication-review/WORKSHOP-DESCRIPTION-DRAFT.txt and LISTING-FIXES-DRAFT.txt. They were not pasted into the publisher, saved to Workshop or uploaded. These are review drafts; unresolved donor permissions in the [asset review](ASSET-LICENCE-REVIEW-20261130.md) still apply.

## Manifest and size boundary

No existing publisher bundle was found at the saved MCBMedical publisher working directory. This native dialog exposes Publish as the next workflow action, with no separate Bundle control. The user explicitly prohibited publishing, so that button was not pressed. No publisher manifest, final upload archive or upload-size confirmation was generated. **Actual upload contents and size therefore remain unverified.** The previously audited local payload is unchanged: data.pak 105,666,803 bytes (100.77 MiB), three runtime files 105,752,475 bytes.

[Bohemia publishing documentation](https://community.bistudio.com/wiki/Arma_Reforger%3AMod_Publishing_Process) describes local bundling after the Publish action and an upload-size confirmation afterward. It also requires license.txt in the addon root when Custom licence is selected. Those are distinct from the local packAddon archive and this metadata inspection. No CLI publish flag or upload approval was used.

External evidence: C:/Users/ruanb/Downloads/Fast IO/BCM-Medical-Release-20261130/publication-review/publisher-inspection-correct-account.json, correct-account-listing-observed.json, preview-image-check.json and post-inspection-package-hashes.json.
