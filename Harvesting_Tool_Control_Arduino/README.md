# Harvesting Robot — Codex handover
Includes original delivered firmware V4.0 and GUI V1.0, unchanged, plus project instructions and history. If your local tested files differ, retain your local versions and ask Codex to compare before replacing anything.

Open this directory in VS Code (File > Open Folder), open Codex and ask it to read AGENTS.md and the project documents. Suggested first prompt: "Read AGENTS.md and all project documentation. Inspect both source files. Summarize the validated baseline and propose the communication watchdog design and offline tests. Do not edit, upload or operate hardware yet."

Optional local Git baseline, after reviewing files:
```sh
git init
git add .
git commit -m "Validated Arduino V4.0 and accepted GUI V1.0 baseline"
```
Git may require local name/email configuration. No GitHub needed.

Ubuntu GUI dependencies: `sudo apt install python3-tk python3-serial`. Launch `python3 python/tool_gui.py` from project root. Close Arduino Serial Monitor before connecting. Default port /dev/ttyUSB0, 9600 baud. Motor power off for connection, trimmer physically disconnected. Arduino sketch in firmware/Tool_Controller_V4_0/Tool_Controller_V4_0.ino; use previously successful board/processor/port. Do not upload without explicit approval.

See docs/VALIDATION.md for accepted limitations, docs/HARDWARE.md for wiring and docs/ROADMAP.md for next steps. Original release notes retained in docs. This is a technical handover, not a verbatim chat export.
