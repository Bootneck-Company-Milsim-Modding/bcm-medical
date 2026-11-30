# BCM Medical player acceptance checklist — revised 30 November 2026

Use one matching release candidate on the server and every client; record its package hash or Workshop version. This checklist does not imply that the candidate has been published. Record each check as PASS, FAIL or BLOCKED and leave untested boxes empty. Stop and record evidence immediately if equipment disappears outside completed body bagging, duplicates, a player becomes stuck, or a treatment gives an unexplained cancellation. Completed body bagging deliberately and permanently deletes the casualty's remaining equipment.

## Session record

- Date/time and tester names:
- Workshop version shown on server and clients:
- Server mission, medical settings preset and active addon list:
- Vehicle configuration:
- Client resolution, UI scale, input device and approximate ping:
- Results and issue log location:

## 1. Update and session setup

- [ ] Install the same local candidate or Workshop version on the server and every client. Confirm matching versions before connecting; a local candidate does not update Workshop.
- [ ] Start with BCM Medical and required dependencies. Save the complete addon list.
- [ ] Use a dedicated server with at least three people, rotating medic, patient and observer roles.
- [ ] Prepare conscious injured, unconscious and dead casualties, including AI.
- [ ] Give the equipment-test casualty clothing, a backpack with nested contents, weapon/attachments, magazines, grenade, two smoke grenades, binoculars, watch and two demolition blocks. Capture the full inventory.
- [ ] Take baseline screenshots of medical settings and the casualty inventory.

## 2. Interface and assessment

- [ ] Press H to open, close and reopen the medical menu. Repeat while viewing yourself and another casualty.
- [ ] Confirm the mouse cursor is visible. Click a treatment tab and a different body region; confirm the selected tab and region actually change. Close with Escape and the Close button, then walk and look around normally. Reopen with H.
- [ ] Test the rebound medical key and the configured tap/hold preference. Reset it afterward.
- [ ] Check every tab, body region, patient entry and scrolling area for clipped text or overlapping controls.
- [ ] Check procedure progress and remaining time with the menu open and closed.
- [ ] Examine patient A, switch to B and return to A. Unchanged findings should remain available.
- [ ] Change A's assessed condition. Confirm the relevant finding updates or needs reassessment.
- [ ] Have another medic view A. Confirm they receive only findings available to that viewer.
- [ ] Check readability at the resolutions and UI scales used by the group, including ultrawide/4K if available.
- [ ] If a controller is available, test menu navigation, treatment selection, hold actions and leaving the menu. Record the controller model.

## 3. Equipment appearance and inventory

- [ ] Inspect every catalogue item in arsenal/inventory. Look for oversized, clipped, blank or backwards icons.
- [ ] Equip and stow the handheld items repeatedly. Confirm the central character preview remains visible.
- [ ] Inspect epinephrine, fentanyl, morphine, naloxone, NCD and TXA in first and third person. The injection end should face upward.
- [ ] Check compact rope, splint, surgery kit, suture kit and sling sizes. Pack them together in a normal backpack.
- [ ] Check the chest-seal face, AED controls, red blood bag, yellow plasma bag and native saline model.
- [ ] Check the BVM from several angles for an extra floating mask.
- [ ] Drop representative small and large items. Inspect them nearby and at distance for disappearing geometry or material errors.

Catalogue coverage: include both whole-blood sizes, both plasma sizes, saline, FAST IO, Guedel airway, folded stretcher, sling and every other entry in the current arsenal. Check worn sling/stretcher slot silhouettes as well as the handheld view.

## 4. Medical workflows

Use the training guide and configured role/facility rules to prepare each indication. Record the actual cancellation reason for deliberate interruptions.

- [ ] Bandage/bleeding control and tourniquet application/removal.
- [ ] Left and right leg splints, including an already-treated limb.
- [ ] Airway assessment, adjunct, suction and BVM.
- [ ] Oxygen connection, continued use and disconnection.
- [ ] Pulse oximeter and monitor connection/readings/removal.
- [ ] Chest-seal, NCD and chest-drain workflows with appropriately prepared injuries.
- [ ] Vascular access, blood, plasma and saline connection. Confirm finite contents decrease.
- [ ] Walk the medic out of range after establishing an independent fluid line. Check that the intended line continues.
- [ ] Remove a fluid line with no spare fluid bag in the medic's inventory. Confirm the original partial bag is preserved.
- [ ] Test each medication with an appropriate casualty. Check completion, supply use and resulting patient state.
- [ ] CPR and AED with appropriately prepared casualties. Check role restrictions and displayed results.
- [ ] Start CPR, press W, and verify cancellation, the end of compression support and restored walking on the owner and an observer. Repeat CPR after release to catch stale animation callbacks.
- [ ] During arrest, confirm peripheral IV remains attached but pauses without CPR, resumes with CPR and pauses again when CPR stops. Check FAST IO separately. Compare remaining bag contents on the owner and observer.
- [ ] Confirm the oximeter labels compression-generated readings as CPR pulse, does not report that as a natural heartbeat, and shows no detected pulse after CPR stops on a still-pulseless patient.
- [ ] Check 500 mL and 1 L blood/plasma bags: the larger bag takes twice as long at the same rate, and disconnection retains the original partial contents.
- [ ] Surgery and suturing in the configured facility conditions.
- [ ] Test representative procedures with missing supplies, early cancellation and patient movement.
- [ ] Have two medics attempt overlapping work. Check that reservations, consumption and feedback stay consistent.
- [ ] Treat yourself, another player and an AI casualty where supported.
- [ ] Confirm inventory reservations prevent refunding a supply currently in use.

## 5. Living casualty transport and CCP

- [ ] Carry and drag an unconscious player. Have the observer inspect pose, collision and movement.
- [ ] Request carry and drag of a conscious player. Test accept, decline, requester cancellation and unanswered expiry.
- [ ] Check that a cancelled/expired request cannot later move the patient.
- [ ] Release from the carrier's menu and from the patient's menu. Confirm both can move and use controls afterward.
- [ ] Walk, turn, crouch and stop while transporting. Check the casualty follows on each client.
- [ ] Test slopes, doorways, walls and proximity to other players.
- [ ] Wake a transported unconscious patient. Confirm release and restored controls.
- [ ] Disconnect the carrier during transport. Check the patient and remaining clients.
- [ ] Repeat conscious/unconscious carry and drag with US, USSR and FIA AI.
- [ ] Check the casualty's clothing, equipment and sling-retained weapon after release.
- [ ] Test stationary stretcher placement, treatment and removal with a player patient.
- [ ] Confirm a deployed stationary stretcher establishes a CCP. Test treatment speed inside/outside, bleeding reduction, survival-clock benefits and removal of benefits after leaving. Overlapping CCPs must not stack.
- [ ] Switch the under-stretcher light between blue and red. Have an observer and late joiner verify the colour. Fold/remove the stretcher and confirm the marker disappears.

Two-person stretcher carrying and custom stretcher grip animation remain shelved.

## 6. Sealed body bags and deliberate equipment disposal

- [ ] Start bagging, then release F early. Confirm cancellation and retention of the folded bag.
- [ ] Complete the default 12-second hold. Check circular progress and one completed bag.
- [ ] Have two players attempt the same corpse/bag simultaneously. Confirm a single consistent result.
- [ ] Before completing bagging, take any equipment that must be kept from the corpse. After completion, confirm the casualty's remaining clothing, nested contents and loose recorded death drops are deleted, the folded bag is consumed once, and one named bag remains.
- [ ] Confirm the filled bag has no Search/Open Storage action. Equipment already picked up by another player must remain with that player.
- [ ] Cancel bagging before completion and confirm the corpse, original equipment and folded bag remain intact.
- [ ] Manually drag the sealed bag. Check actual movement on the owner and observer.
- [ ] Check jump/vault restrictions during manual drag and normal movement after release.
- [ ] Attach a rope, tow, detach and reattach. Check the visible tether and bag ground contact.
- [ ] Test road, grass, slope, doorstep, doorway and a solid obstruction. Look for floating, rolling or passage through walls.
- [ ] Disconnect the dragging player. Confirm release and later reuse by another player.
- [ ] Check the centre interaction prompts and all available bag actions.

## 7. Vehicles and lifecycle

- [ ] Load and unload a sealed bag in a ground vehicle. Confirm its name/state and the vehicle's pre-existing inventory; bagging must not erase unrelated vehicle equipment.
- [ ] Repeat with MRZR, JLTV and Cougar when available.
- [ ] Repeat with Medical Little Bird, UH-60, HH-60G and ACM MH-47G SOAR Chinook.
- [ ] For aircraft, load, take off, turn, land and unload. Observe from another client.
- [ ] Join the server while the bag is stored. Check the late joiner's bag identity and cargo state.
- [ ] Transfer a bag between vehicles and unload it. Check bag identity, reservations and absence of duplicate bags.
- [ ] Test occupied-vehicle, moving-vehicle and out-of-range rejection.
- [ ] Exercise burial/grave inspection and send-home on separate test casualties.
- [ ] Disconnect during a pending bagging, drag or cargo operation. Confirm reservations clear.
- [ ] If the mission supports persistence, restart the server with stored sealed remains and a living treated patient. Inspect bag identity, patient injuries, finite fluids and unrelated vehicle equipment after restoration.

Use the recorded tested helicopter configuration. HH-60G passed with UH-60 Tweaks and BCM Vehicles. The additional MH60 Variants configuration produced electrical/startup errors and should be logged separately if tested.

## 8. Medic qualification, roles, settings and longer session

- [ ] Confirm ordinary players cannot change restricted medical/GM controls.
- [ ] Grant and revoke medic/admin permissions. Check the affected actions and menus.
- [ ] Run the Examination Board: five fixed cases, four saves required. Test a pass, a fail and candidate cancellation. An assisting player must not receive the candidate's qualification.
- [ ] Confirm the successful candidate gains medic-only access and the server creates BCMMedicalExaminationsPassed.json. Reconnect, change loadout and restart the server; the same identity must retain qualification and an unqualified identity must not acquire it.
- [ ] On a separate test profile, transfer/merge the pass file according to the examination guide and confirm existing qualifications are retained. Never overwrite a live server's pass file for this test.
- [ ] Change representative treatment durations, consent timeout, transport enable controls and facility restrictions. Check their actual gameplay effects.
- [ ] Verify lives/respawn controls and an actual death/respawn cycle.
- [ ] Keep playing for at least 60 minutes, repeating treatment, equipment swaps, bagging and transport.
- [ ] Record errors, falling FPS, increasing memory, stuck controls, stale menus and inconsistent casualty states.
- [ ] Reconnect and perform a final treatment and cargo cycle.

## Issue record — copy for each failure

- Check number/section:
- PASS / FAIL / BLOCKED:
- Time and tester role:
- Exact reproduction steps:
- Expected behavior:
- Actual behavior and exact message:
- Frequency, for example 2 failures in 5 attempts:
- Workshop version, mission, active addons and relevant settings:
- Patient state and inventory before/after:
- Screenshot/video and server/client log references:

## End-of-session decision

- [ ] Reconcile all inventory tests, separating deliberate completed-bagging disposal from unexpected loss or duplication.
- [ ] Collect server and client logs with timestamps matching the issues.
- [ ] List failed, blocked and untested checks.
- [ ] Decide whether another repair build is required before wider testing.
