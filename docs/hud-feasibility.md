# RFC: windshield HUD navigation feasibility

Related: [#28](https://github.com/klusekP/SensusCarPlay-Source/issues/28),
[#44](https://github.com/klusekP/SensusCarPlay-Source/pull/44) and
[#52](https://github.com/klusekP/SensusCarPlay-Source/pull/52).
This is a research proposal, **not an implementation or a claim of HUD support**.
The owner of a 2021 XC60 with IHU 3.2 has expressed interest in windshield HUD
navigation alongside the existing center-screen/instrument-cluster experience.

## Decision and evidence (2027-01-02)

**Windshield HUD: blocked.** The existing CarPlay cluster map is projected
video; the factory windshield HUD is a different, native guidance surface.
A structured input from the phone does not establish a supported HUD output.

### Gate 2: structured input — partially evidenced

- **Factory receiver:** Prada369's static analysis of factory build
  `4971FD1F` in #28 and #44 found no structured maneuver interface in the
  DiPO receiver. The turn-by-turn resource flag and route-guide status are
  not maneuver data. The factory receiver does not declare the
  `RouteGuidanceDisplayComponent` in iAP2 identification.
- **Independent receiver:** kolsys reported in #52 that an independent
  receiver declaring that component obtained 430 route-guidance messages
  over Wi-Fi (iAP2 stream 130) in one V60 IHU 3.2 session. As clarified in
  [#44](https://github.com/klusekP/SensusCarPlay-Source/pull/44#issuecomment-8282110716),
  the message family is Route Guidance, not Location:
  `0x5200` starts updates, `0x5201` reports route guidance,
  `0x5202` reports maneuver updates, and `0x5203` stops updates.
  The subscription and structured data are evidence for this receiver,
  not for the factory path.
- USB reception on the user's XC60, Apple Maps vs Google Maps coverage,
  precise field semantics, distance units and validity/expiry are not
  established by that wireless report.

### Gate 3: independent native windshield HUD output — blocked

[Prada369's follow-up](https://github.com/klusekP/SensusCarPlay-Source/pull/44#issuecomment-8285108215)
reports the following from one factory build, not from a verified runtime
interface across all Sensus variants:

- The windshield HUD is HMI-internal. No independent HUD IPC publisher or
  writable guidance shared-memory field was identified.
- The built-in Sensus navigation is the sole observed producer for the
  native HUD guidance feed. `IPI_Navi` accepts destinations/route points
  and initiates Volvo's own route calculation; it does not expose a
  verified precomputed maneuver type/distance publishing API.
- `setRouteByCarPlay` selects navigation ownership; it does not import the
  CarPlay route or publish maneuvers.
- #52's experimental helper remained silent (step 0, no heartbeat), with
  nothing shown on the driver display. The maintainer requested that the
  experiment stay separate until it works in a car.

This is not proof that no other firmware variant could expose an interface,
but it is sufficient to defer a windshield HUD implementation for this RFC.
Do not treat the built-in navigation interface or the DIM experiment as a
supported external HUD publication path.

## Separate candidate: app-controlled DIM rendering

The existing app-controlled instrument-cluster rendering surface is a
distinct candidate, not the windshield HUD. Reviewers identified this as
the more plausible architecture in #44. The independent author's
[experimental hud-live branch](https://github.com/kolsys/SensusCarPlay-Source/tree/hud-live)
is separate, and its author initially reported it had not been tested in a car.
This RFC does not propose loading code into DIMManager or changing native
navigation, warnings, or driver-assistance displays.

- [Reported factory glyph vocabulary](https://github.com/klusekP/SensusCarPlay-Source/pull/44#issuecomment-8288199033)
  provides useful names for turns, roundabouts, U-turns and arrivals, but
  neither the numeric symbol values nor the field/slot numbers were verified
  by that static analysis. Exit/roundabout mappings and direction/drive-side
  assumptions are hypotheses, not validated instructions.
- Any separate work should use only a verified app-controlled display
  surface; display only independently validated mappings. Missing or
  ambiguous input, unsupported maneuvers, unknown driving side or unverified
  symbols must suppress guidance rather than synthesize a likely arrow.
- A host review of the experimental `src/guidance.h` (blob
  `2394b2deeb0b77bf436446def10eec2273b5ec10`) identified a freshness question:
  `guiding()` returns true for an active route state without an age check,
  and `handleNav()` returns on state 0 without clearing cached maneuvers.
  The fallback can retain route state while a turn-by-turn ownership flag
  is set. Even if other callers clear state, test these paths directly:
  a last active message followed by silence, explicit route end, reroute
  and reuse of an index, disconnect, ownership loss and reconnect.
  No runtime patch or hardware claim is made here.

## Research gates and verification

1. Confirm the specific vehicle and software variants, including factory
   HUD presence. Use supported, read-only diagnostics and parked observation.
2. **Partially evidenced:** validate the receiver input independently.
   Use sanitized host fixtures for both message families, including missing
   fields, unknown types, malformed lengths, invalid units, missing distance,
   index changes and event expiry. Record USB and Wi-Fi, Apple Maps and
   Google Maps separately; a projected image is not structured guidance.
3. **Blocked for windshield HUD:** require a supported native provider
   interface with capability detection, registration, ownership, expiry and
   relinquishment that cannot interfere with factory navigation or warnings.
   Do not ship or enable the internal helper to satisfy this gate.
4. **Separate DIM candidate only:** before proposing any implementation,
   confirm an app-controlled surface and a verified maneuver mapping.
   Require explicit opt-in, bounded freshness, immediate clearing on route
   end/invalid input/ownership loss/disconnect, and no stale distance or
   maneuver reused after a route or current index changes. Host fixtures
   should cover cancellation, silence, malformed/unsupported input, timer
   wrap, route replacement and reconnect. No test should render guessed
   turn symbols.
5. Only after host validation and maintainer approval, obtain parked or
   suitable bench evidence that the relevant hardware and software behave
   correctly and factory navigation, HUD warnings, road-sign indications and
   driver-assistance displays remain unaffected. Do not advertise support
   based on the wireless message count alone.

A useful input-validation report would record only software/IHU variant,
transport, navigation app, successful identification/subscription, count by
message type, and whether route end/reconnect clears state. Do not publish
raw packets, road names, destinations, device identifiers or other
personal information.

## Explicit non-goals

No OCR of map pixels, guessed directions, fabricated maneuver messages, CAN
injection, binary patching, alteration of instrument or warning behavior,
or unverified native API writes. No runtime code, configuration, HUD overlay
or change to the shipped application is introduced by this RFC.

Keep this proposal in draft while the windshield output gate is blocked.
Do not duplicate the experimental guidance branch or represent the DIM
candidate as a solved windshield HUD feature.
