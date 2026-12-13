HARVESTING TOOL GUI V1.0 - Ubuntu
Compatible with the validated Arduino Tool Controller V4.0 protocol.
No firmware or wiring changes. Manual supervised unloaded bench use only.

Install: sudo apt install python3-tk python3-serial
Close Arduino Serial Monitor. Extract ZIP, open terminal in extracted folder:
  python3 tool_gui.py
Select /dev/ttyUSB0 (or actual port), connect with motor power OFF.
Opening serial may reset Arduino. Confirm IDLE, HOMED 0, outputs OFF before
restoring motor power. Keep trimmer physically disconnected throughout.
If permission denied: sudo usermod -aG dialout "$USER" then log out/in.

Test: connect, HOME, GOTO 15, set PWM 128, ROLLER ON, RELAY ON,
RELAY OFF, ROLLER OFF, wait for physical standstill and settling, HOME.
Complete active roller commands within 30 seconds. Repeat with STOP while
roller and unloaded relay are on; confirm FAULT and both outputs off. RESET
only after standstill, then HOME. Repeat with timeout. No automatic restart.

Status is commanded output and calculated position, not physical feedback.
GUI polls STATUS and disables motion controls on stale status. Arduino has
no communications watchdog; USB loss or app failure does not guarantee stop.
STOP is serial software only. Independent motor power isolation is required.
Turn motor power off before disconnecting/exiting or resetting Arduino.
After motor power interruption, reset/rehome before any further operation.
No actual trimmer operation, automatic harvesting or extended travel enabled.
Python syntax checked; GUI and real serial/hardware operation not tested here.
