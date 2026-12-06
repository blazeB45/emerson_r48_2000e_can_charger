# Emerson R48-2000eR CAN controller (first stage)

> **Full write-up:** [Control an Emerson R48-2000eR rectifier over CAN with an ESP32-C3 and MCP2515 to charge a LiFePO4 battery](https://esp32-lab.techmediaconsulting.com/projects/r48-2000e-can-charger/) on ESP32 Lab: pinout of the rectifier connector, the CAN frames, and the problems I ran into.

An ESP32-C3 SuperMini and an MCP2515 CAN module that set a fixed voltage and current limit on an Emerson R48-2000eR rectifier, used to charge a 16S LiFePO4 battery behind a BMS. Values are set in the code (`TARGET_V`, `TARGET_I`).

A later version with an encoder, a display and Huawei R4850G2 support is in the combined firmware repository.

## What it does

1. At start-up, sends the online voltage and current, so the rectifier goes to the target values at once.
2. Stores the same values in the rectifier's permanent (offline) memory. **This happens on every boot**, which wears the rectifier's non-volatile memory; remove the step once the values are final.
3. Resends the online values every 10 seconds to keep control.
4. Prints the frames received from the rectifier on Serial (115200), at most every 5 seconds.

## Hardware

- ESP32-C3 SuperMini
- MCP2515 CAN module, 8 MHz crystal, 5 V

| Function | GPIO |
|---|---|
| MCP2515 SCK / MISO / MOSI / CS | 4 / 5 / 6 / 7 |

The module runs at 5 V, so MISO goes to the ESP32 through a resistor divider (for example 1.8 kohm in series and 3 kohm to ground, about 3.1 V).

CAN on the rectifier's connector: pins 4 and 5, signal ground on pin 3. On my unit more than 12 V is present between pins 3, 4, 5 and the output minus (pin 6), so measure yours before connecting anything.

## CAN protocol

125 kbit/s, 29-bit ID `0x0607FF83`, 8 data bytes: `03 F0 00 CMD` plus a big-endian 32-bit float.

| CMD | Meaning | Value |
|---|---|---|
| `0x21` | Voltage, online (volatile) | volts |
| `0x24` | Voltage, offline (stored) | volts |
| `0x22` | Current limit, online | fraction of 47 A |
| `0x19` | Current limit, offline | fraction of 47 A |

Examples: 56.8 V online is `03 F0 00 21 42 63 33 33`; 20 A online (20 / 47) is `03 F0 00 22 3E D9 DF 52`.

## Build

Arduino IDE with the ESP32 board package (`ESP32C3 Dev Module`) and the `autowp/arduino-mcp2515` library.

## Safety

This rectifier delivers real power at 48 V. Put an ideal diode or MOSFET on its output so it never sees the battery voltage, use a BMS, set voltage and current to the battery specification (56.8 V is 3.55 V per cell on 16S), and test on a resistive load first.

## License

MIT, see the LICENSE file.

## More from ESP32 Lab

- [One ESP32-C3 controller for Huawei R4850G2 and Emerson R48-2000e rectifiers over CAN](https://esp32-lab.techmediaconsulting.com/projects/psu-can-controller-dual/)
- [Testing an MCP2515 CAN module with an ESP32-C3: SPI check, loopback and listen-only](https://esp32-lab.techmediaconsulting.com/projects/mcp2515-esp32-c3-test/)

All projects: <https://esp32-lab.techmediaconsulting.com/>