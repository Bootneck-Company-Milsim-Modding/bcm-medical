# CCP and attached-fluid training update — revised 30 November 2026

This update supersedes the stretcher and fluid instructions in the 30 October Word guide. The in-game casualty trainer gives instructions for the selected patient's current injuries. Treatment is still required; a CCP does not automatically cure a casualty or reverse death.

## Establishing a casualty collection point

Drop and deploy the portable stretcher on suitable ground. A deployed stationary stretcher establishes a CCP; a folded or carried stretcher does not. Keep the casualty and caregiver within the same CCP for the treatment speed benefit. Casualties inside the area receive the bleeding and survival-clock benefits even when they are beside the stretcher.

| GM setting under Casualty collection point | Default | Effect |
| --- | --- | --- |
| CCP radius (metres) | 5 | Medical facility and bonus area |
| CCP treatment speed multiplier | 1.5 | A 60-second treatment takes 40 seconds |
| CCP bleeding reduction (%) | 40 | 500 mL/min becomes 300 mL/min |
| CCP survival timer multiplier | 1.5 | A 600-second clock takes 900 seconds while continuously inside |

These controls are saved in settings schema 37. Existing settings migrate without losing their values. The speed bonus applies to nonmedics too, but does not grant procedures restricted to medics by the GM. The deployed CCP also registers with native healing support. Existing protection for a casualty placed on the stretcher is preserved. Overlapping CCPs do not multiply bonuses, and leaving the area removes its effects.

The stretcher starts with a small blue light beneath it. A nearby medic can use **CCP: red light** or **CCP: blue light** on the stretcher. The selected colour is replicated to players. The light switches off while the stretcher is carried and disappears when it is deleted. Its modest five-metre visual reach is a marker, not an exact indicator of a changed GM radius.

## Attaching blood, plasma or saline

1. Establish vascular access on the selected limb.
2. Choose the appropriate blood, plasma or saline connection from **Fluids**. The default connection takes eight seconds before caregiver/CCP speed bonuses.
3. The same finite bag attaches to the patient's native arm slot. Once the line is running, the caregiver can move away or perform another treatment while infusion continues.
4. Reassess bleeding, breathing, pulse and pressure. Fluid does not replace bleeding control, ventilation, CPR or other indicated treatment.
5. Disconnect the line before fitting another bag. A partial bag keeps its remaining contents. If the bag cannot be stowed because both inventories are full, retrieve the attached bag through inventory.

With the default 60-second infusion setting, whole blood takes approximately 100 seconds for 500 mL or 200 seconds for 1 L through limb IV access; FAST IO uses approximately 60 or 120 seconds. Plasma uses approximately 60 or 120 seconds. Saline follows its configured infusion time and finite capacity. These are uninterrupted full-bag times; pauses and safety limits change the observed delivery. One litre of the same labelled fluid takes twice the 500 mL time at the same access and rate. Saline's transient water redistributes over time, so the circulating-volume increase can be smaller than the amount delivered. Saline and plasma do not replace oxygen-carrying red cells.

The optional attended mode reserves the caregiver and original bag for the infusion despite the short native application animation. Independent attached drips are the default.

## Guide corrections

- During pulseless arrest, an attached peripheral IV pauses delivery without active CPR, resumes during compressions and pauses again when compression support ends. FAST IO is checked separately and can deliver without that peripheral-IV gate. A paused bag stays attached and retains its contents.
- The oximeter labels a compression-generated reading as CPR pulse. It is not confirmation of spontaneous circulation. Without a detected pulse, its SpO2 reading is unavailable.

- The circulation tab is named **Circulation**. Respiratory, Advanced, Medication and Fluids remain separate tabs.
- Surgical and suture kits are reusable; splints, dressings and other disposable supplies follow their item-specific rules.
- The default blood-depletion grace setting is 300 seconds, before applicable protection. The old Word guide's 60-second statement is outdated.
- The current AED is reusable without a finite discharge count. Analyse the actual rhythm and follow its advice; PEA and asystole are not shockable.
- Native arm fractures, as well as leg fractures, have definitive facility repair.
- During arrest, keep CPR and repeated assisted ventilation supported while other caregivers address the causes. A completed BVM cycle provides only the configured support interval; attached oxygen does not replace ventilation.
