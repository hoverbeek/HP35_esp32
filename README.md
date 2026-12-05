# HP-35 ESP32 — The HP-35, rebuilt with AI

A clean-room reimplementation of the original 1972 Hewlett-Packard HP-35 scientific calculator, with the calculator code developed using AI under human technical guidance and verification.

<img src="https://upload.wikimedia.org/wikipedia/commons/3/34/HP-35_Red_Dot.jpg" alt="Original HP-35 Red Dot calculator" width="220">

*Historical reference: original HP-35 Red Dot. [Photograph and licensing information](https://commons.wikimedia.org/wiki/File:HP-35_Red_Dot.jpg).*

## Table of contents

- [About the project](#about-the-project)
- [Architecture and features](#architecture-and-features)
- [Hardware and build](#hardware-and-build)
- [Display and prism](#display-and-prism)
- [AI-assisted development](#ai-assisted-development)
- [Related project](#related-project)
- [Planned iterations](#planned-iterations)
- [Version history](#version-history)
  - [Phase 7.22 — full-black prism and photo mode](#phase-722--full-black-prism-and-photo-mode)
  - [Phase 7.21 — rotating prism history](#phase-721--rotating-prism-history)
  - [Phase 7.20 — experimental UART0 + accelerometer light-sleep wake](#phase-720--experimental-uart0--accelerometer-light-sleep-wake)
  - [HP-35 Phase 7.19 — automatic interrupt-driven motion sleep](#hp-35-phase-719--automatic-interrupt-driven-motion-sleep)
  - [HP-35 Phase 7.18 — power diagnostics and backlight control](#hp-35-phase-718--power-diagnostics-and-backlight-control)
  - [HP-35 Phase 7.17 — hardware motion interrupt (experimental)](#hp-35-phase-717--hardware-motion-interrupt-experimental)
  - [Phase 7.16 — QMI8658 motion-aware light sleep](#phase-716--qmi8658-motion-aware-light-sleep)
  - [Phase 7.15 — ESP32-S3 sleep and RTC register retention](#phase-715--esp32-s3-sleep-and-rtc-register-retention)
  - [HP-35 Phase 7.14 — Isolated LVGL prism screen](#hp-35-phase-714--isolated-lvgl-prism-screen)
  - [HP-35 ESP32-S3 Phase 7.13 — prism horizontal mirror](#hp-35-esp32-s3-phase-713--prism-horizontal-mirror)
  - [HP-35 ESP32-S3 Phase 7.12 — Pepper’s Ghost prism view](#hp-35-esp32-s3-phase-712--peppers-ghost-prism-view)

## About the project

Can AI develop a scientific calculator from first principles, using the architectural constraints of a calculator from 1972?

Unlike a ROM emulator, this project implements the calculator's arithmetic and scientific functions independently, without executing original HP firmware. The project began as a browser-based prototype and evolved into C++ firmware for a physical ESP32-S3 development board.

## Architecture and features

- Four-level RPN stack (X, Y, Z, T).
- Digit-oriented 4-bit BCD arithmetic core.
- Decimal CORDIC/Meggitt algorithms for scientific functions.
- No original HP firmware in the calculation engine.
- Four LCD debugging views: STACK, BCD, HIDDEN and TRACE.
- Serial command interface, host tests and iterative hardware verification.
- Experimental motion-aware display blanking, light sleep, RTC state retention and power diagnostics.

## Hardware and build

The target is the Waveshare ESP32-S3-LCD-1.3 board with a 1.3-inch display and QMI8658 motion sensor. The firmware uses C++, PlatformIO, Arduino and LVGL/Arduino_GFX for display output.

Open the relevant firmware directory in PlatformIO, build and upload to the board, then connect to the serial monitor at 115200 baud. Consult the phase-specific instructions below before enabling experimental sleep modes.

## Display and prism

The Waveshare ESP32-S3-LCD-1.3 development board features a compact 1.3-inch, 240 × 240 color LCD and an integrated six-axis motion sensor.

An optional optical prism cube creates a Pepper's Ghost-style effect, making bright graphics on a dark background appear to float inside the transparent cube.

<img src="esp32_Bird.avif" alt="ESP32 display and optical prism showing a floating pink butterfly" width="420">

*Hardware illustration: SPOTPEAR — example of the optical prism display, not the HP-35 firmware itself.*

In this project, the prism shows the three most recent calculator inputs and the X-register value, all in the same font size, on a completely black screen. The normal debugger header and tabs are never part of the prism view. Display orientation and horizontal mirroring are adjusted for the physical prism, while the underlying RPN registers remain intact.

Use `display prism` to activate the optical display mode and `display normal` to return to the four LCD debugging views. For photographs, the prism image starts stationary and facing forward. Use `rotate start` to animate it or `rotate stop` to freeze it face-on again.

## AI-assisted development

AI is used throughout the development lifecycle: requirements, architecture, implementation, testing, debugging, refactoring and documentation. Human guidance defines constraints, reviews results and validates behavior on physical hardware. Hardware validation remains essential, especially for experimental power-management features.

## Related project

[HP35_USING_ORIGINAL_ROM](https://github.com/hoverbeek/HP35_USING_ORIGINAL_ROM) is a separate browser-based CPU emulator that executes the original HP-35 ROM microcode. This ESP32 project instead recreates calculator functionality independently.

## Planned iterations

The following roadmap is a **proposal**, not a list of implemented features. Development stays focused on the existing Waveshare ESP32-S3-LCD-1.3, the clean-room digit-based BCD calculator, and the optical prism. Each iteration should be developed in its own `feature/phase-7.xx-...` branch, tested on the board, and merged only after review. The working Phase 7.22 `display normal` layout and the 80-pixel ST7789 rotation-2 offset are regression constraints.

### Phase 7.23 — Versioning and scientific-notation input

**Started:** bump the UART startup banner to `=== HP-35 ESP32-S3 phase 7.23 ===` and the normal LCD version label to `P7.23`; remove the old `DGFX-TEST-D1` label from the banner.

**Proposed next:** extend the BCD literal parser to accept scientific notation such as `1e2`, `-3.5e-4`, and `2.02E+0`, using decimal digits rather than native floating point. Reject malformed exponents such as `e2` and out-of-range values without changing X/Y/Z/T, the stack-lift state, or the step counter. Keep the serial command spelling and numeric display behavior consistent.

**Acceptance:** `clr`, `1e2`, `2`, `/` gives X = 50; `2.02 ln exp` still returns approximately 2.02; invalid input leaves the stack intact, and the next calculator key only acknowledges the error as in 7.22.

### Phase 7.24 — HP-35-style RPN entry semantics

Refine the distinction between entering a number and executing an operation. Test explicit `enter`, automatic stack lift, `clx`, `chs`, `swap`, `rdn`, binary-operation stack drop, and T-register replication. Keep error handling atomic and retain the clean-room implementation (no original ROM execution).

**Acceptance:** predictable X/Y/Z/T after sequences such as `2 enter 3 +`, `2 3 *`, chained operations, and a failed operation followed by recovery. Add repeatable host tests for the cases before modifying any display code.

### Phase 7.25 — Prism readability and rendering efficiency

Polish the already working four-line, equal-font prism without changing `display normal`: fit long and exponent-form results safely, verify the X label and values through the real prism, and reduce unnecessary full-screen work when the image is stationary. Preserve `rotate stop`, `rotate halv`, `rotate start`, the horizontal mirror, and the proven ST7789 rotation offsets.

**Acceptance:** no clipping for representative long values, no reappearance of the blue debugger header, and smooth animation with normal/prism switching verified on the Waveshare board.

### Phase 7.26 — Power-management and state-retention verification

Consolidate the existing QMI8658 motion, light-sleep, UART wake, and RTC calculator-state features. Prioritize reliable access to the serial console and preserving the RPN state over additional aggressive sleep modes. Measure actual current separately from the current software time estimates, where practical.

**Acceptance:** the serial monitor can reconnect after sleep/wake, intended calculator state survives supported sleep paths, and motion wake does not leave the device unresponsive. Document measured versus estimated power figures explicitly.

### Definition of done for each phase

A phase is ready to merge when its focused regression tests pass, `display normal` and `display prism` still work, the version and README reflect the tested behavior, and hardware-dependent claims have been checked on the ESP32-S3. The proposed scopes above may change following testing.

## Version history

## Phase 7.23.1 — Bluetooth LE keyboard input

The Waveshare ESP32-S3 accepts calculator commands from one Bluetooth LE keyboard
that sends standard eight-byte keyboard reports. The firmware uses a US key
mapping. The LCD shows the draft with a `> ` prompt and an underscore cursor.
The draft uses the title area in the normal view and the top row in prism mode.
Enter submits the line and Backspace edits it. UART0 still accepts commands independently and shows the submitted Bluetooth line prefixed with
`[BT]`. Use `bt reports on` to inspect the raw input reports.

1. Upload the firmware and open the serial monitor at 115200 baud. Check the
   7.23.1 startup banner.
2. Put the Sologic keyboard in Bluetooth pairing mode. Run `bt scan` and note
   the number beside `Sologic - Keyboard`. If it is missing, re-enter pairing
   mode and run the scan again.
3. Run `bt pair NUMBER` using that number. If prompted, type the six-digit
   passkey on the Sologic itself and press Enter.
4. Type `clr` and press Enter on the Sologic. Then type `2 3 *` and press Enter.
   Before pressing Enter, look for `> 2 3 *_` on the LCD. After Enter the draft
   clears, the serial monitor shows `[BT] 2 3 *`, and the LCD shows X = 6.
   Try `2.02 ln exp` on the keyboard as a second check.
5. Use `bt status` to check the connection, or `bt off` to disconnect and turn
   off the radio. Hardware sleep is suspended while the Bluetooth radio is on.


## Phase 7.22 — full-black prism and photo mode

### BCD errors preserve RPN state

BCD errors (for example invalid literals `1e2`, unsupported commands, or arithmetic exceptions) leave the four stack registers **X/Y/Z/T**, the stack-lift/entry state, and the step counter unchanged. The error is latched for display, and the next calculator operation **only dismisses the error** without executing (and without advancing the step counter). Read-only `stack`, `regs`, and `help` do not dismiss an error. Explicit `clr` or `reset` still reset the calculator.

**Serial regression check** (changes the current calculator stack; run on a disposable test state). For an automated hardware check, close the PlatformIO serial monitor and run `& "$env:USERPROFILE\.platformio\penv\Scripts\python.exe" tests/rpn_error_serial_test.py COM5` from the repository root. This script checks stack contents, step counts, error latching and subsequent recovery. Alternatively, enter these commands manually:

```text
clr
2 3 *
stack
1e2
stack
*
stack
e2
*
stack
4 +
stack
```

After `2 3 *`, X is 6 and Y/Z/T are 0. After `1e2` or `e2`, the same values must remain. The following `*` dismisses each error, also preserving the stack and step counter. Finally, `4 +` yields X=10 without losing the original 6.



### ST7789 rotation offset and renderer isolation — hardware verified

The 240×240 ST7789 panel needs **row offset 0 at rotation 0** (normal display) and **row offset 80 at rotation 2** (prism). Without the rotation-2 offset, the blue debugger header remained visible above the prism image. The diagnostic confirmed the 80-pixel mismatch, and correcting the constructor fixed the issue on the actual Waveshare ESP32-S3 hardware. The display-switching and fully black prism view were subsequently tested successfully.

The optical prism now draws directly to the full 240×240 ST7789 screen, without running LVGL while prism mode is active. Each prism frame starts with a physical full-screen black clear before drawing only the recent inputs and X value. The normal debugger remains LVGL-based; switching back to `display normal` resumes LVGL and forces a full-screen redraw. This isolates the two renderers; the separate normal/prism modes have been verified on hardware. The four lines occupy equal-height rows. All three history lines, the answer, and its `X` label now use the same 28-pixel-high 5×7 bitmap glyphs. Longer values scale down as necessary to fit. The normal debugger header, tabs and colored panel remain exclusive to `display normal`.

For sharp photos, rotation **starts stopped** (front-facing). Use the serial commands:

```text
display prism
rotate stop
2.02 ln exp
rotate halv
rotate start
rotate stop
```

`rotate stop` holds the fully readable, face-on 0° view. `rotate halv` (also accepted as `rotate half`) freezes the same contents at a 45° angle, using the cosine projection from the animation; these two views are useful for side-by-side photos. `rotate start` begins a four-second revolution from the front-facing position. All three commands work regardless of the current display mode and do not change calculator values. `display normal` retains the existing light-blue STACK tab and X–Y–Z–T order.

**Status:** Hardware-verified: the full-black prism display, uniform font, rotation controls, normal-display restoration, and BCD error recovery were tested on the Waveshare ESP32-S3.

## Phase 7.21 — rotating prism history

The full 240×240 prism display now uses three large rows for the most recent calculator inputs, with a larger X-register underneath. The four rows rotate together every four seconds, retaining the proven horizontal reflection. Executed inputs are shown oldest to newest; calculator reset clears the input history. The normal LVGL tabs remain unchanged.

**Status:** Draft, awaiting PlatformIO build and physical display verification.



The original phase notes and hardware test instructions are retained below, including historical validation caveats. These notes describe the state at the time each change was written; consult the relevant branch and hardware test results for current status.

## Phase 7.20 follow-up: UART input recovery after wake

Hardware testing showed that ESP32-S3 reported UART wake (`cause=8`) and
printed the 30-second grace message, but subsequent PlatformIO Monitor input
could become unresponsive. After **UART wake only**, firmware now flushes
TX, closes and reopens Arduino `Serial0` at 115200 baud, before displaying
the acknowledgment. The GPIO motion-wake path is deliberately unchanged.
This is an **experimental driver recovery**, not yet verified on hardware.

### Test the fix

1. Reset ESP32 and flash the latest branch.
2. Run `sleep auto motion uart on`; allow it to enter light sleep.
3. Send `~~~~~~` + Enter as a standalone wake preamble.
4. Wait for `UART wake acknowledged. UART0 driver restarted; send a NEW command.`
5. **Then**, separately enter `sleep status` and
   `sleep auto motion uart off`, within the 30-second awake window.
6. If serial remains stuck, press RESET; normal safe mode is off by default.
   Report whether the monitor displays any echo or responds to another
   `~~~~~~` + Enter.

**Do not merge this branch yet.** Verify serial input after UART wake on
the Waveshare hardware first.

---

## Phase 7.20 follow-up: motion wake serial-access fix

Hardware testing revealed that QMI8658 GPIO wake (`cause=7`) worked, but
the calculator re-entered light sleep too quickly to type a command.
Now **both UART wake (`cause=8`) and motion wake (`cause=7`) keep the MCU
awake for 30 seconds**, and both provide a fresh serial prompt.

After flashing, test `sleep auto motion uart on`, let it sleep and pick
up the board. Wait for `Motion wake acknowledged. Serial console ready for
30 seconds.`, then immediately enter `sleep status` and
`sleep auto motion uart off`. The same 30-second window applies to UART
wake (send `~~~~~~` to wake first). The clock is refreshed on subsequent
serial input; while a command is being typed the normal input buffer
prevents automatic sleep.

This patch is committed but needs compilation and physical validation.
`main` remains at Phase 7.19.

---

# Phase 7.20 — experimental UART0 + accelerometer light-sleep wake

Built on the merged and tested Phase 7.19. No changes to the BCD engine,
RTC stack restoration, or existing default (serial-safe LCD blanking) mode.

## Commands

- `sleep auto motion on`: Phase 7.19 serial-safe LCD blanking; **CPU stays awake**.
- `sleep auto motion uart on`: **experimental** true light sleep after 5s
  idle. QMI8658 INT1 on GPIO46, UART0 and a 2s backup timer are enabled
  as concurrent wake sources.
- `sleep auto motion uart off` or `sleep auto motion off`: disable auto mode
  when the UART is responsive.
- `sleep auto motion irq on`: previous, non-UART light-sleep mode.
- `sleep status` shows the UART wake mode and threshold.

### UART wake caveat

Espressif documents UART0 light-sleep wake based on RX rising edges and warns
that the triggering characters may be **lost** while the MCU starts up.
Threshold is **3 rising edges**. **Do not send a command as the wake sequence.**

Instead, while the LCD is dark, send `~~~~~~` and press Enter. Wait until
the console reports `UART0 woke the calculator!` and
`UART wake acknowledged. Send command within 15 seconds.`. Then send
`sleep status` or `sleep auto motion uart off`. The MCU remains awake for
15 seconds following a successful UART wake so a complete command can arrive.

Serial wiring must actually use the UART0 RX peripheral (we use
`Serial0` and `ARDUINO_USB_CDC_ON_BOOT=0`). USB-native CDC by itself
is not a UART wake source. Behavior is board- and core-version-dependent
and **must be tested on the Waveshare ESP32-S3 board**.

The screen remains off across timer check-ins. A real motion event restores
the display and retains RPN registers. The new mode does not enter deep
sleep, because IMU INT1 GPIO46 cannot wake from deep sleep on the S3.
On setup/configuration failure, auto mode disables itself. Reset the board
to restore the safe default if wake-up becomes unreliable.

## Suggested test

1. Build/upload and confirm `P7.20` in LCD and 7.20 banner on serial.
2. Type `1 2 3 4`, then `sleep auto motion uart on`.
3. Leave the board still until the backlight goes dark.
4. **Without moving the board**, send `~~~~~~` + Enter.
5. Check for wake cause `UART` (ESP_SLEEP_WAKEUP_UART), acknowledgment and prompt.
6. Within 15s type `sleep status` and `stack`.
7. Let it sleep again; pick the board up to verify GPIO motion wake.
8. Run `power stats` to inspect wake counters. In the 7.18 counter
   implementation, UART is counted in the `other` wake-source bucket.
9. Disable: `sleep auto motion uart off`. Verify old `sleep auto motion on`
   serial-safe behavior is unaffected.

**Status:** source code committed but NOT compiled/tested on real hardware.
`main` remains on the validated 7.19 release.

---

## 7.19 follow-up: serial-safe automatic motion mode (updated)

**Important design correction:** UART0 is not a reliable wake source in our
interrupt-driven light-sleep implementation. Sending commands while the MCU
sleeps can lose bytes and leave PlatformIO Monitor effectively inaccessible.

- `sleep auto motion on` is now **console-safe**: after five seconds it turns
  off the LCD backlight, but **keeps the ESP32-S3 CPU and UART running**. It
  samples the QMI8658 every 125 ms and lights the LCD when motion is detected.
  Typing in PlatformIO Monitor also restores the LCD and remains responsive.
  **This is NOT MCU light sleep and does not deliver equivalent power savings.**
- `sleep auto motion off` returns to normal operation.
- `sleep auto motion irq on` retains the previous **experimental** interrupt-
  driven light-sleep behavior, with 2-second timer wake-ups. UART characters
  can still be lost; reset the board to recover if you lose command access.
- `sleep auto motion irq off` can disable IRQ mode only when UART commands
  successfully reach the awake MCU.
- `sleep motion irq 15` still performs a one-shot genuine light-sleep test.

To test: reset/power-cycle to ensure the old auto mode is off, flash the new
firmware, run `sleep auto motion on`, leave board still until LCD goes dark,
then type `sleep status` **without picking it up**. The command should
work; the LCD should wake on the first received serial key. Next, test motion
wake by picking up the board. `sleep auto motion off` ends the test.

The remainder of the prior Phase 7.19 instructions describes the experimental
IRQ mode. Do not mistake the console-safe LCD-blank mode for true low-power
light sleep.

---

# HP-35 Phase 7.19 — automatic interrupt-driven motion sleep

Based on hardware-validated Phase 7.18. **Off by default.** Existing one-shot
sleep commands and the older `sleep auto on/off` are retained.

## New commands

- `sleep auto motion on`: enter motion-interrupt-driven light sleep after **5 seconds** of no serial input. The LCD backlight is off during sleep, including timer check-ins. QMI8658 INT1 on ESP32-S3 GPIO46 wakes the board when picked up.
- `sleep auto motion off`: disable the automatic mode and restore the backlight.
- `sleep status`: show whether automatic motion sleep is enabled.

The 2-second **timer check-ins** allow buffered UART data to be inspected, but **serial bytes sent while sleeping can still be lost**: UART0 is not configured as a hardware light-sleep wake source. Motion is the reliable wake mechanism. If needed, pick up the board before typing. This mode deliberately **never enters deep sleep**, because GPIO46 is not an RTC wake pin on the ESP32-S3. The older `sleep auto on` behavior is unchanged, except that activating it turns off the new motion mode.

The serial console now suppresses the extra prompt caused by CR+LF after each command. Backspace echo from Phase 7.18 is preserved. LCD debugger top-right label shows **P7.19**.

## Hardware test

1. Upload/monitor; check LCD says `P7.19`.
2. Type `1 2 3 4` and `sleep status`.
3. Type `sleep auto motion on` and leave the board untouched for 5+ seconds: screen should go dark.
4. Wait several additional seconds; timer check-ins must **not** flash the backlight.
5. Pick up the board: screen should light up and X/Y/Z/T should still read 4/3/2/1.
6. Type `power stats`: GPIO wake count increases; timer wake count may also increase due to check-ins.
7. Type `sleep auto motion off` shortly after wake, or wake with motion before typing if the screen is dark.
8. Confirm serial prompt is `> `, not `> > `; test Backspace.
9. Check `sleep motion irq 15` and `sleep deep 10` still work manually with retained state.

**Unverified:** needs PlatformIO compilation and physical hardware test. Main branch stays on stable Phase 7.18 until testing and merging.

---

# HP-35 Phase 7.18 — power diagnostics and backlight control

**Built on merged and hardware-tested Phase 7.17.** The hardware QMI8658
interrupt wake, 7.16 polling fallback, and 7.15 RTC stack retention remain.

New UART0 commands:

- `power stats` — current-boot uptime, number and measured elapsed time of
  light-sleep timer episodes and interrupt-driven light-sleep episodes,
  GPIO/timer wake breakdown, sleep failures, RTC-retained deep-sleep
  entry/wake counters, backlight state.
- `power reset` — reset cumulative sleep statistics.
- `power backlight off` / `power backlight on` — control GPIO20 LED
  backlight while leaving calculation and LVGL tasks running. The preference
  is respected when returning from light sleep, but is not retained through
  a deep-sleep boot.

The stats structure is stored in RTC_DATA_ATTR, surviving normal timer-based
deep-sleep wake. Full power removal invalidates/clears it. Timing is measured
by the MCU and is **not** a current draw or battery-life measurement. Deep
sleep reports requested timer duration, NOT verified actual sleeping duration.
Do not infer milliamp consumption from software counters.

## Suggested hardware test

```
1 2 3 4
power stats
sleep motion irq 15
power stats
power backlight off
power stats
power backlight on
sleep deep 10
power stats
stack
```

The LCD should remain dark during motion sleep, GPIO wake should restore
the original stack, and deep-sleep wake should restore RTC state as before.
You can now separately measure backlight-on and backlight-off power using
an external USB power meter or series ammeter.

**Validation:** GitHub source changes prepared; PlatformIO compilation and
on-device behavior still need to be verified. `main` is unchanged.

---

# HP-35 Phase 7.17 — hardware motion interrupt (experimental)

7.16 remains on main. This feature branch adds `sleep motion irq 15`
using QMI8658A's hardware Wake-on-Motion mode (150 mg threshold),
interrupt INT1 -> ESP32-S3 GPIO46 and `esp_sleep_enable_gpio_wakeup()`.
The ESP32-S3 stays in **light sleep** until GPIO46 goes HIGH or a
safety timer expires. It does **not** wake from deep sleep.

## Test
1. Compile with PlatformIO; run `motion status`.
2. Run `sleep motion irq 15`. The LCD backlight should remain off.
3. Pick up the board. Expect `Hardware motion interrupt woke the calculator!`.
4. If the interrupt is already HIGH, the operation aborts safely.
5. If no interrupt arrives, the 15-second timer wakes the ESP32.
6. Verify stack and `motion sample` still work.
7. Existing `sleep motion 15` (7.16 polling) remains an unchanged fallback.

Status: **not compiled or tested on the physical board**. QMI8658 WoM
register initialization and GPIO interrupt polarity should be validated
against the hardware; do not merge until tested.

QMI8658 wake-on-motion config based on QST datasheet and SensorLib
documentation:
https://www.qstcorp.com/upload/pdf/202301/13-52-25%20QMI8658A%20Datasheet%20Rev%20A.pdf
https://raw.githubusercontent.com/lewisxhe/SensorLib/master/src/SensorQMI8658.hpp
https://docs.espressif.com/projects/esp-idf/en/stable/esp32s3/api-reference/system/sleep_modes.html

---

# Phase 7.16 — QMI8658 motion-aware light sleep

- Motion sensor: QMI8658 at I2C GPIO47/48. INT1=GPIO46 and INT2=GPIO45.
- ESP32-S3 RTC deep-sleep wake supports GPIO0..21, so onboard IMU interrupts
  cannot directly wake this ESP32-S3 from deep sleep without extra hardware.
- New commands: motion status, motion sample, sleep motion 15.
- sleep motion N uses LIGHT sleep with 125 ms timer sampling, detects a change
  in accelerometer axis reading, and resumes the calculator.
- Existing 7.15 deep sleep with RTC register retention stays unchanged.
- First test: motion status, motion sample, then sleep motion 15 and lift board.
- Source not yet compiled on PlatformIO nor tested on real board.

References:
https://www.waveshare.com/wiki/ESP32-S3-LCD-1.3
https://spotpear.com/index.php/wiki/ESP32-S3-1.3-inch-LCD-ST7789-240x240-Display-Screen.html
https://docs.espressif.com/projects/esp-idf/en/stable/esp32s3/api-reference/system/sleep_modes.html

---

# Phase 7.15 — ESP32-S3 sleep and RTC register retention

Based on Phase 7.14, with `sleep status`, `sleep light [seconds]`,
`sleep deep [seconds]`, and `sleep auto on/off` through Serial0 at 115200.

- Deep sleep stores BCD X/Y/Z/T, RPN entry-replacement status, error message,
  floating stack, active view and prism mode in RTC retention memory, protected
  by a version marker and checksum.
- Light sleep retains live RAM and returns from a timer wake without reboot.
- USB serial is **not** configured as a deep-sleep wake source. Timers are used.
- Auto sleep is experimental and disabled by default. Idle serial bytes can be
  missed while sleeping. Deep sleep automatically wakes after 10 seconds.
- This does **not** persist across battery disconnect or full power-off.
- Full dynamic CORDIC trace buffers are intentionally not persisted.
- Run `test-host/test_sleep_state.cpp` alongside the existing host tests.
- Firmware remains **untested on the physical board**; verify using PlatformIO.

---
# HP-35 Phase 7.14 — Isolated LVGL prism screen

**Fix:** Phase 7.13 mixed LVGL's partial-screen flushes with direct Arduino_GFX drawing. This could leave the debugger title/tabs visible over the rotating prism value, and corrupt text. Phase 7.14 uses a **second, all-black LVGL screen** and an `LV_EVENT_DRAW_MAIN` custom drawing callback for the same rotating bitmap glyphs. The only ST7789 writer is the existing LVGL flush callback.

- `display prism`: hardware rotation 180°, horizontal pre-mirror, black screen, continuously rotating yellow `X` and current result.
- `display normal`: returns to the original four colored LVGL tabs.
- Serial UART0 and BCD/CORDIC source remain unchanged.
- Source folder includes version number for VS Code identification.
- `HP35_USE_LVGL=0` retains the older direct display fallback; the **new fix requires LVGL enabled** (default).

## Test

1. Build/upload this folder with PlatformIO.
2. On the 115200-baud serial monitor run `display prism`.
3. Confirm the entire screen is black except the rotating X/result; the debugger header/tabs should **not** remain.
4. Run `2.02 ln exp` to update the value, then `display normal`, then `view regs`.
5. Repeat switching between `display prism` and `display normal` to check the transition.

**Validation note:** This source revision has not been compiled on the user's PC or run on the ESP32. The Phase 6 C++ engine was not changed.

# HP-35 ESP32-S3 Phase 7.13 — prism horizontal mirror

**Change from 7.12:** the prism animation is now horizontally pre-mirrored, in addition to the existing 180-degree LCD rotation. This corrects the left/right reversal seen through the supplied crystal prism. This mirror is implemented in the pixel projection for the rotating X/result text; it does **not** change the normal LVGL tabs. 

Commands remain `display prism` and `display normal`. Prism mode shows only the animated X/result against a true-black background. Internal Y/Z/T values remain unchanged.

The build has not been tested on physical ESP32 hardware. Keep your working 7.12 version available as fallback.

# HP-35 ESP32-S3 Phase 7.12 — Pepper’s Ghost prism view

This project is based on Phase 7.11. The existing BCD/CORDIC engine and its
four normal LVGL views are unchanged. The top-level directory now includes the
release version, as requested.

## Prism commands

- `display prism`: switch to a **fully black screen** with only the X register
  and result, rotating around a **vertical axis**. The LCD is rotated by 180°
  as in Phase 7.11 so the supplied prism's image appears upright.
- `display normal`: stop the animation, restore the original LCD orientation,
  and return to the normal colored LVGL four-tab debugger.
- Input calculations as usual, e.g. `2.02 ln exp`; the floating X display will
  update after the command completes. Y/Z/T remain intact but are not shown.

The rotating effect is drawn directly with Arduino_GFX (using a small native
5×7 bitmap font) and does not require a framebuffer. During this mode the
LVGL task does not draw, to prevent it overwriting the black animation.
The background is black, not physically transparent; the prism's reflections
produce the Pepper's Ghost illusion. Rotation takes about 4 seconds, refreshed
at up to ~25 frames/s. The back face intentionally appears mirrored as a
simple double-sided rotating plane.

## Other notes

- Keep your working Phase 7.11 folder; build this release separately.
- The exact visual effect depends on the physical prism orientation.
- UART0 remains COM5 / 115200 when Windows assigns the same port.
- The color scheme for STACK / BCD / HIDDEN / TRACE is unchanged.
- The C++ calculation engine uses BCD routines (the prism's animation alone
  uses floating-point trigonometry for graphical rotation).
- This release has not been compiled using the ESP32 PlatformIO toolchain or
  validated on the physical board here.
