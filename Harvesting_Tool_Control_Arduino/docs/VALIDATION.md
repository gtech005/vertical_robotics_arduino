# Validation record (user-reported, not independent certification)
- Individual stepper both directions, home switch, roller F/R/S/PWM, unloaded relay contacts, distribution and Arduino shield reseating: reported working.
- V2 slider homing and 0–20 mm positioning: passed, approximate sub-mm accuracy reported, lead not precisely calibrated.
- V3: basic 7/7, roller/interlocks 10/10, faults 12/12 = 29/29.
- V4: initial 11/11, command interlocks 12/12, automatic shutdown 8/8, fault recovery 13/13, timeout 10/10 = 54/54; automatic homing after RESET then GOTO separately confirmed = 55/55.
- GUI V1.0: communication 8/8, slider 10/10, roller 9/10, harvesting 10/11, shutdown 6/7, STOP/recovery 10/13, timeout 9/9, communication recovery 8/8 = 70/76 ticked. User clarified six remaining observations concern serial log only, main screen updates correctly, physical relay OFF on STOP. Accepted V1.0 unchanged; do not inflate formal count to 76/76.
- USB busy error 16 resolved, cause not established.

Limitations: no actual blade safety validation, no hardware emergency stop circuit, no watchdog, no feedback of actual roller motion or relay contacts, no missed-step detection, no motor supply sensing. NO home switch failure can cause overtravel. Bench-only acceptance, not safety certification. All future tests should record software version, setup, expected/actual result and any failures; physical tests performed by user only.
