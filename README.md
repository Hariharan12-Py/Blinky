# Blinky 🤖

Original ESP32-S3 SuperMini desk companion inspired by [StefanRiese's Blinky](https://github.com/StefanRiese/blinky-desk-companion). This is a new implementation, not a copy of upstream source.

**Status: prototype uploaded, not yet compiled or hardware-tested.**

## Hardware
- ESP32-S3 SuperMini
- SSD1306 OLED, 128×64, I²C, address 0x3C
- TTP223 capacitive touch
- Optional 3.3V active buzzer (verify current rating; use transistor driver if needed)

| Connection | GPIO |
|---|---|
| OLED SDA | 8 |
| OLED SCL | 9 |
| TTP223 OUT | 4 |
| Buzzer signal | 5 |
| OLED / touch power | 3V3 and GND |

Check your exact SuperMini pinout and OLED power requirements before connecting.

## Flashing
Install Arduino IDE, Espressif ESP32 board support, Adafruit SSD1306 and Adafruit GFX. Open `firmware/Blinky/Blinky.ino`, select your ESP32-S3 board and upload. Serial Monitor baud: 115200.

## Features in initial firmware
- Eight eye moods, blinking and small eye movements
- Four pages: face, clock, focus timer, virtual pet
- TTP223 single, double and long touch
- Buzzer feedback
- NTP clock (currently fixed IST offset)
- Basic Wi-Fi control dashboard
- Serial commands: `next`, `tap`, `mood happy`, `mood sleepy`
- Save Wi-Fi credentials with `wifi SSID PASSWORD` over Serial, then reboot. Avoid typing passwords on shared computers.

**Wi-Fi limitation:** when not connected to saved Wi-Fi, firmware starts an **open, unsecured** Blinky-Setup hotspot at http://192.168.4.1. This is for local testing only. It does not yet provide secure Wi-Fi provisioning. Do not use in untrusted locations.

## Simulator
Open `simulator/index.html` in a browser. It approximates the 128×64 OLED interface; it does not execute the firmware.

## Next steps
- [ ] Verify compilation and physical hardware
- [ ] Validate touch gesture timing and focus pause/resume
- [ ] Expand to 16 moods with polished animation
- [ ] Secure Wi-Fi setup and persistent reminders
- [ ] Automated tests and Windows companion

The original DeskBuddy V3 repository remains untouched.
