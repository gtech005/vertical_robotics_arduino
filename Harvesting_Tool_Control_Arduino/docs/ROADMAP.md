# Roadmap
1. Establish Git baseline of unchanged V4.0 and GUI V1.0. Confirm local files match delivered copies; preserve any user edits.
2. Design communication watchdog before automatic powered bench cycles. Agree on explicit session/arming, heartbeat cadence and timeout, standalone serial compatibility, fault behavior and reconnect rules. Test with simulated serial/time first; no automatic restart, no blind queued commands. Watchdog must cover motion as well as roller/relay; assess safe stepper holding on fault. Hardware safety remains independent.
3. GUI automatic mode, single supervised unloaded cycle; preserve manual mode. Wait for fresh acknowledgements/status, handle faults, stale status and disconnect; cancel pending actions on STOP. Confirm physical standstill before homing. Proposed parameters in PROJECT_CONTEXT.md are not approved yet.
4. Independent hardware safety architecture and validation before hazardous motion; resolve trimmer OEM interface, no bypass. Actual trimmer integration only after safe design.
5. NC home switch, second limit, precise screw calibration, extended stroke, power loss detection and feedback; user currently wants no wiring changes.
6. Base/lift integration, shared battery sizing and protection, enclosure/outdoor robustness, Raspberry Pi migration.
