# Hardware and wiring
Current tool wiring (reported working):
| Function | Arduino pin | Details |
|---|---|---|
| STEP | D2 | active LOW pulse |
| DIR | D3 | LOW home, HIGH away |
| Stepper enable | D6 | HIGH enabled, LOW disabled, tested behavior |
| Home switch | D8 | COM GND, NO, INPUT_PULLUP, pressed LOW |
| Roller ENA | D5 | PWM, ENA jumper removed |
| Roller IN1 | D4 | forward HIGH |
| Roller IN2 | A5 | forward LOW |
| Relay IN | D7 | HIGH trigger, LOW off |
| USB serial | D0/D1 | 9600 baud |

TB6600-style driver labeled 9–42 VDC, internal chip unverified. Common anode PUL+/DIR+/ENA+ to Arduino 5 V; negatives to D2/D3/D6. NEMA17 motor rating not confirmed; winding pairs identified, never disconnect powered. 1/8 microstep 1600 pulses/rev (assumed 1.8 degree motor); DIP S1–3 OFF ON OFF, current S4–6 ON OFF ON = 1 A per label. Screw lead provisional 8 mm, 200 pulses/mm; physical stroke nominal 400 mm but software range strictly 0–20 mm. Home search max 30 mm, backoff 3 mm, clear 2 mm, debounce 20 ms, home timeout 90 s, move timeout 60 s; step intervals 2000/4000/8000 us move/fast home/slow home. NO switch cannot detect broken wire; NC conversion and second limit deferred by user.

Roller: reused small vacuum robot brushed geared motor, voltage/current not verified. XL4015 CC/CV buck from 12 V bench, initial 5 V output/0.5 A limit. OUT+ to L298N VS terminal marked 12V; OUT- to common GND. Arduino USB 5 V to L298N logic 5 V with onboard 5V-EN regulator jumper removed. Do not join buck positive to logic positive. ENB jumper removed, ENB grounded; OUT3/4 unused. OUT1/2 to roller. L298N voltage drop and heating, stall current and regen unresolved. No additional LM2596 requested. Hardware ENA pulldown deferred. Arduino USB on before motor power, motor power off before upload/disconnect. No motor current through Arduino.

Relay: 5 V nominal 10 A module, high trigger, Arduino D7, USB 5 V/GND. Unloaded contacts only; DC inductive rating unverified. Trimmer POSENPRO 7.2 V 1500 mAh integrated battery, OEM safety lock and trigger. User previously demonstrated relay switching trimmer but wiring method unknown; keep physically disconnected until supported safe interface confirmed. PC817 HY-M154 four-channel optocoupler owned, not used; not safety-rated or dry contact. Preserve OEM protections and blade braking.

Tool distribution proposed: source + -> inline main fuse -> Jtron rotary disconnect -> four-way fuse box -> 5 A stepper branch and 3 A buck branch; common negative to both and Arduino logic reference. 10 A main provisional tool-only, 12 AWG main, 18 AWG branches, short runs; fuse/holder DC interrupt ratings and actual loads must be verified before LiPo. Rotary switch is isolation after stopping, not emergency stop. Lab supply current limit does not replace fuse. 3S LiPo 11.1 V nominal/12.6 V full, 5–8 Ah proposed, XT60/JST-XH, balance charger, individual cell alarm initially 3.5 V/cell (alarm only, not cutoff). Battery fault current, base loads and pack cutoff unresolved. Never connect lab supply and battery together.

Owned emergency button Taiss LA38A-02ZS 2NC, safety rating unverified. Independent monitored safety controller/relay, suitable DC contactors, manual reset and safe stopping of all energy sources required before hazardous operation; lift must hold load. Do not route motor current through unverified button. Base/lift separate Arduino, BTS7960 IBT-2 owned, lift not selected; provisional 12 V 300–500 mm, 300–500 N, feedback and end stops, self-locking/brake and guide rails. Base supply compatibility and safety interface unknown.

Mounting: 400 x 150 mm wooden bench plate planned, no cable duct initially, one buck; use standoffs, no thermocol/EPS, later flame-rated enclosure and strain relief. Exact footprints/drilling not verified. Outdoor protection deferred.
