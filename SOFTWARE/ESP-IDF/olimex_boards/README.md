# Olimex boards for ESP Board Manager

This ESP-IDF component provides seven selectable boards for
`espressif/esp_board_manager` `~1.0.0-beta1`. The revision links point to the
Olimex hardware sources used to check the pin assignments. GPIO numbers below
are in MCU order. Builds were checked with ESP-IDF 5.5.4 and BMGR 1.0.0-beta1.
These checks did not include hardware tests.
For P4 audio, use 5.5.4 or a compatible newer release. The tested
`esp_codec_dev` 2.0.0-rc2 excludes ESP-IDF 5.5.0 through 5.5.2.

| Board ID | Target | Schematic | Devices and peripherals |
| --- | --- | --- | --- |
| `olimex_esp32_poe` | esp32 | [M2](https://github.com/OLIMEX/ESP32-POE/tree/master/HARDWARE/ESP32-PoE-hardware-revision-M2) | LAN8710A, microSD, button, UEXT I2C/UART, power and battery ADC |
| `olimex_esp32_poe_iso` | esp32 | [O](https://github.com/OLIMEX/ESP32-POE-ISO/tree/master/HARDWARE/ESP32-PoE-ISO-Rev.O) | Isolated PoE, LAN8710A, microSD, button, UEXT I2C/UART, power and battery ADC |
| `olimex_esp32_evb` | esp32 | [L](https://github.com/OLIMEX/ESP32-EVB/tree/master/HARDWARE/REV-L) | LAN8710A, microSD, button, two relays, UEXT I2C/UART, CAN, IR |
| `olimex_esp32_gateway` | esp32 | [I](https://github.com/OLIMEX/ESP32-GATEWAY/tree/master/HARDWARE/Hardware%20revision%20I) | LAN8710A, microSD, button, LED |
| `olimex_esp32_p4_pc` | esp32p4 | [D](https://github.com/OLIMEX/ESP32-P4-PC/tree/main/HARDWARE/ESP32-P4-PC-Rev.D) | IP101GRR, ES8311 input/output, I2S, microSD and detect, BOOT, LED, UEXT I2C/SPI, USB hub reset, power sensing, HDMI config |
| `olimex_esp32_c6_evb` | esp32c6 | [A](https://github.com/OLIMEX/ESP32-C6-EVB/tree/main/HARDWARE/Hardware-revision-A) | Four relays, four opto inputs, button, LED, UEXT I2C/SPI/UART |
| `olimex_esp32_c5_evb` | esp32c5 | [A](https://github.com/OLIMEX/ESP32-C5-EVB/tree/main/HARDWARE/ESP32-C5-EVB-Rev.A) | Two relays, two opto inputs, button, LED, UEXT I2C/SPI/UART |

## Build an application

Activate ESP-IDF and open the application root. For a local checkout, include
this dependency in `main/idf_component.yml` and point `BOARDS` at this directory.

```yaml
dependencies:
  espressif/esp_board_manager: "~1.0.0-beta1"
```

```sh
BOARDS=/path/to/ESP32-POE/SOFTWARE/ESP-IDF/olimex_boards
idf.py set-target esp32
idf.py bmgr -c "$BOARDS" -b olimex_esp32_poe
idf.py build
```

Choose the target and board ID together from the table. Run `set-target` in a
fresh project or when changing targets. It resets the build configuration.
BMGR writes the selected configuration under `components/gen_bmgr_codes/` in
the application. After publication to the Component Registry, applications can
depend on `olimex/olimex_boards: "^0.1.0"`; once dependencies are resolved,
BMGR discovers these boards automatically and you can run
`idf.py bmgr -b <board>` without `-c`.

Include `esp_board_manager.h` and call `esp_board_manager_init()` in
`app_main()`. The application handles network setup and starts Ethernet.
With a card inserted, call
`esp_board_manager_init_device_by_name("fs_sdcard")` to mount it at
`/sdcard`. Mounting is opt-in and a failed mount does not format the card.

## Wiring and shared pins

### ESP32-POE and ESP32-POE-ISO WROVER

For a 4 MB WROVER assembly, replace the board selection above with the
matching command, then run `idf.py build`. Omit `-a wrover` for WROOM.

```sh
idf.py bmgr -c "$BOARDS" -b olimex_esp32_poe -a wrover
idf.py bmgr -c "$BOARDS" -b olimex_esp32_poe_iso -a wrover
```

WROVER uses GPIO16/17 for PSRAM. The amend enables 80 MHz flash and quad
PSRAM, moves UEXT SCL to GPIO33 (SDA stays on 13), and outputs RMII clock
on GPIO0 through U8. IDF 5.5.4 selects this experimental clock with
`CONFIG_ETH_RMII_CLK_OUTPUT_GPIO0=y` and warns of instability with Wi-Fi.

### ESP32 base profiles

All four use LAN8710A at address 0, MDC/MDIO 23/18, active-low button 34
and one-bit SDMMC slot 1 on CLK/CMD/D0 14/15/2. PoE, ISO and EVB share those
pins with UEXT SPI (CLK/MISO/MOSI). Use one interface at a time. The pack
exposes UEXT I2C on SDA/SCL 13/16 and UART on TX/RX 4/36.

- **PoE and ISO** output RMII clock on 17. GPIO12 enables PHY power through
  `phy_power`. ISO adds galvanic isolation. Both profiles target 4 MB WROOM
  modules by default.
- **Power sensing** uses GPIO39 (ADC1 channel 3) and GPIO35 (channel 7).
  Close `BAT_SENS_E1` for battery sensing on M2. ISO O wires the divider
  directly. Each BMGR oneshot peripheral allocates ADC1. Acquire either
  `adc_external_power` or `adc_battery` with `esp_board_periph_ref_handle()`
  from `esp_board_periph.h`, then call `esp_board_periph_unref_handle()`
  before switching. Both skip automatic initialization.
- **EVB** receives the external RMII clock on 0 and has no PHY control GPIO.
  Relays 1 and 2 use 32 and 33. To start CAN at 500 kbit/s on TX/RX 5/35,
  call `esp_board_manager_init_device_by_name("can_bus")`. Retrieve the
  `twai_handle_t` with `esp_board_manager_get_device_handle()` and release
  it with `esp_board_manager_deinit_device_by_name("can_bus")`. Rev L shows
  SIT1050T at U6 and lists SIT1051T/3 (`sit1051t`) as an assembly option.
- **EVB IR** exposes `ir_transceiver` with TX/RX 12/39 and a 38 kHz carrier.
  The application supplies the RMT protocol. Keep GPIO12 (MTDI) low during
  reset because it straps the flash supply voltage.
- **Gateway** outputs RMII clock on 17 and enables PHY power on 5, the
  routing introduced in Rev D. Rev F changed the card socket to one-bit mode.
  CON1 shares the card signals. The card clock follows the Olimex SD example
  at probing speed. The LED on 33 is active high.

BMGR switches each controlled PHY supply on before Ethernet initialization.
The power GPIO has a single owner, with `reset_gpio_num: -1`. BMGR beta1
uses its generic PHY driver for these LAN8710A and IP101 configurations.

### ESP32-P4-PC

The profile follows the [Olimex demo](https://github.com/OLIMEX/ESP32-P4-PC/tree/main/SOFTWARE/ESP-IDF/p4_board_demo)
for pre-v3 silicon, 16 MB flash and 200 MHz HEX PSRAM.

- IP101 address 1 uses MDC/MDIO 31/52, reset 51 and external REF_CLK 50.
  TX_EN/TXD0/TXD1 are 49/34/35 and CRS_DV/RXD0/RXD1 are 28/29/30.
  **BOOT shares GPIO35 with TXD1.** BMGR reports this overlap. Both the GPIO
  and button have `init_skip: true`. Use BOOT only with Ethernet disabled.
- Four-bit SDMMC slot 0 uses CLK/CMD 43/44, D0–D3 39–42, LDO channel 4 and
  an active-low card power switch on 45. Read `gpio_sd_detect` (GPIO3,
  low when inserted) with card power on. R12 pulls it up to SD1_VDD.
- `user_led` (GPIO2) is active low and starts off. Both `usb_hub_reset`
  and its GPIO21 peripheral skip automatic initialization. R54 holds reset
  released. Explicit initialization sets the output high. Drive low to reset.
- UEXT1 exposes `i2c_uext` (I2C0, SDA/SCL 22/23) and `spi_uext` (SPI2_HOST
  via the GPIO matrix, CLK/MISO/MOSI 4/54/53). Assign CS 5 to the SPI device.
  UART0 TX/RX 37/38 share the console, so BMGR leaves them unclaimed.
- For `adc_battery` (GPIO20, ADC1 channel 4), close both `BAT_SENS_E1` and
  `BAT_SENS_E2`. For `gpio_external_power` (GPIO32, digital input, high
  with external power), close `PWR_SENS_E1`. Both inputs are opt-in.
- `hdmi_bridge` shares `i2c_master` with the codec. The demo defines LT8912B
  7-bit main/CEC/AVI addresses `0x48/0x49/0x4a`. R85/C105 control reset
  and HDMI hot-plug feeds the bridge directly through Q5. Neither uses an MCU GPIO.
- The ES8311 uses I2C1 on SDA/SCL 7/8 at 400 kHz (8-bit address `0x30`).
  I2S1 uses MCLK/BCLK/WS 13/12/10, MCU DOUT 9 and DIN 11. These directions
  follow the BSP and codec nets. Use a CTIA headset for microphone input.
  R49 holds codec power enabled with GPIO6 configured as an input.
  The BSP's PA pin 53 is UEXT MOSI on Rev D, so no PA GPIO is assigned.

### Reading custom configuration

`hdmi_bridge` and `ir_transceiver` provide configuration only. Include
`gen_board_device_custom.h` for the generated types. For example, on P4-PC
read the bridge settings without starting HDMI.

```c
void *cfg = NULL;
ESP_ERROR_CHECK(esp_board_manager_get_device_config("hdmi_bridge", &cfg));
const dev_custom_hdmi_bridge_config_t *bridge = cfg;
```

On EVB use `"ir_transceiver"` and `dev_custom_ir_transceiver_config_t`.

### Relay boards

All eight relay outputs across EVB, C6 and C5 are active high. Both the
GPIO default and `gpio_ctrl` initialization level are 0 (off). Firmware
controls these levels only after GPIO initialization. Check reset behavior
on the actual board before connecting loads.

| Board | Relays in order | Active-low opto inputs | Button / LED (both active low) | I2C SDA/SCL | UART TX/RX | SPI CLK/MISO/MOSI/CS |
| --- | --- | --- | --- | --- | --- | --- |
| C6 | 10, 11, 22, 23 | 1, 2, 3, 15 | 9 / 8 | 6/7 | 5/4 | 19/20/18/21 |
| C5 | 24, 23 | 4, 5 | 28 / 27 | 9/8 | 26/25 | 2/6/7/10 |

Read `gpio_opto_1`, `gpio_opto_2`, etc. as GPIO inputs. C5 numbering follows
the IN1/IN2 terminals and OPT1/OPT2, despite reversed GPIO net labels.
C5 LED polarity follows the USER_LED1 cathode connection. The C6 UEXT
connectors share one bus. Set CS when attaching an SPI device.

## Packaging

This Apache-2.0 directory is self-contained. Publish it directly as
`olimex/olimex_boards` from here, or move it into a dedicated
`OLIMEX/olimex-boards` repository and update the manifest URLs and
`repository_info.path` to match the new location.
