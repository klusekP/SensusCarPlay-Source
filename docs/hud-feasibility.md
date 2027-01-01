# RFC: windshield HUD navigation feasibility

Related: [#28](https://github.com/klusekP/SensusCarPlay-Source/issues/28) and
[#52](https://github.com/klusekP/SensusCarPlay-Source/pull/52).
This is a research proposal, **not an implementation or a claim of HUD support**.
The owner of a 2021 XC60 with an IHU 3.2 has expressed interest in windshield HUD
navigation alongside the existing center-screen/instrument-cluster experience.

## Current evidence and remaining gap

The existing CarPlay map in the instrument cluster is a projected video stream.
The windshield HUD instead uses structured guidance. The two receiver paths must
not be conflated:

- **Factory receiver:** Prada369's analysis of the 4971FD1F factory build in #28
  and #44 reports no structured maneuver interface in the factory DiPO receiver
  path. The turn-by-turn resource flag and route-guide status are not maneuver
  data. No independently supported HUD publishing interface was found.
  The built-in Sensus navigation drives the HUD with its own routing; the
  CarPlay navigation-source selector does not import a CarPlay route.
- **Independent receiver:** kolsys reports in #52 that iAP2 stream 130 over Wi-Fi
  produced 430 route-guidance messages (0x5201 and 0x5202) in one session on a V60
  with IHU 3.2. This is evidence of a structured input on that receiver, not
  evidence of the same input in the factory receiver. USB and separate Apple
  Maps/Google Maps coverage, fields and validity semantics remain unverified.
- **Output:** #52's experimental DIMManager helper remained silent (step 0,
  no heartbeat), with nothing shown on the driver display. #52 was closed
  and the author retained that work on the separate hud-guidance branch.
  The maintainer explicitly requested that it remain separate until it
  works in a car. This is not a working or supported native HUD interface.
  No runtime changes to DIMManager or the driver display are proposed here.

The missing output interface is the main blocker. Structured input alone does
not establish HUD feasibility, and the absence of that input in one factory
build does not disprove the independent receiver's reported observations.

## Research gates

1. Confirm the particular vehicle has the factory HUD and record only the
   relevant IHU and HUD software variants. Reproduce factory navigation behavior
   while parked; use supported/read-only diagnostics.
2. **Partially evidenced:** independently verify structured navigation events
   from the receiver, including maneuver type, distance, units and validity/
   expiry. Verify USB and Wi-Fi, Apple Maps and Google Maps separately.
   A video stream or ownership flag alone is insufficient. Avoid retaining
   raw packets, destinations, device identities or other personal data.
3. **Blocked:** identify a supported native navigation provider API, including
   registration, ownership, expiry and relinquishment. It must be possible to
   publish independently without interfering with factory navigation or safety
   alerts. The reported internal DIMManager experiment does not satisfy this
   gate; do not ship or enable it as part of this RFC.
4. Only if both paths are independently verified, propose a separate
   implementation with capability detection, explicit opt-in and fail-closed
   behavior. Display only validated, current events; clear immediately on loss
   of ownership, disconnect, stale data, unsupported maneuver or invalid input.
5. Validate parser limits and state transitions with host fixtures; verify
   native navigation, HUD warnings, road-sign and driver-assistance displays
   remain unaffected using parked testing and appropriate supervised validation.
   Do not advertise compatibility until the maintainer has credible in-car
   evidence on the stated hardware and software.

## Explicit non-goals

No OCR of map pixels, guessed directions, fabricated maneuver messages, CAN
injection, binary patching, alteration of instrument or warning behavior, or
unverified native API writes. No runtime code, configuration, HUD overlay or
change to the shipped application is introduced by this RFC.

Keep this proposal in draft pending maintainer feedback and a verified safe
output path. Do not duplicate the experimental guidance branch.
