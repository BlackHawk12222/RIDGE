# RIDGE collision review · V04 model

**Screening, not a mechanical clearance certification.** A triangle intersection in CAD isn't proof of a physical collision; conversely, a clear sampled pose isn't proof of clearance.

## Assembled mechanism

- The modeled lower roller sleeves overlap the fixed funnel floor/flares through the sampled 0° to −64° intake sweep. The modeled red side plates overlap both funnel flares in stowed and near-stowed poses (0° and −3.8°) and clear at the next sampled pose (−15.4°).
- The selected moving intake meshes did not overlap the clear docking claw in that sweep. Loaded flex, shaft play, attachment hardware, wiring and full lift travel were not validated.
- Before powered tests, check the lower sleeve-to-funnel gap and both side-plate gaps with mechanisms supported and power off. Inspect sensor and wire clearance through lift travel. Don't force a binding joint or retune software to push through it.

## Exploded animation

A sampled structural check covered 636 meshes at 15 time points, excluding fasteners and curves. The fully separated hold poses had no structural overlaps. In contrast, frame 16 adds 131 modeled inter-assembly intersections, including brain/drivetrain crossings and a sprocket/funnel crossing. Around frame 24 rollers cross a modeled drive motor; around frame 144 the optical sensor crosses a mast. Assembled endpoints have the same 76 modeled intersections (including likely attachment or tolerance contacts).

Use the exploded still to identify subassemblies, not as removal instructions. A better animation should freeze the intake pose, extract components out of the envelope first, then move them sideways and recheck the full sweep. Keep any future clearance claims separate from the presentation animation.
