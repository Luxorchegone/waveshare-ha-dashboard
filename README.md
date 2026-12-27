# Waveshare HA Dashboard

![Version 1.0.0](https://img.shields.io/badge/version-1.0.0-087F8C)
![ESPHome 2026.11.0+](https://img.shields.io/badge/ESPHome-2026.11.0%2B-146A87)
[![MIT](https://img.shields.io/badge/license-MIT-47634B)](LICENSE)

**English** · [Русский](README.ru.md)

A small desktop display for Home Assistant. Check the weather, see how long until sunset, and read indoor temperature, humidity, VOC and CO₂ at a glance. The screen uses Russian labels. ESPHome and LVGL run directly on the ESP32-S3.

![Waveshare panel on a desk with the ambient light sensor above the display](docs/images/panel.jpg)

[Hardware](#hardware) · [Quick start](#quick-start) · [Themes and brightness](#themes-and-brightness) · [Layout](#layout)

## Themes and brightness

The clock sets the theme. The light sensor controls the backlight independently, so the screen can dim on a cloudy afternoon or brighten when you turn on a lamp at night.

### Light theme · 08:00–22:00

![Light theme with weather on the left and indoor readings on the right](docs/images/panel-light.png)

### Dark theme · 22:00–08:00

![Dark theme with the clock and sunrise and sunset countdowns](docs/images/panel-dark.png)

The panel starts in dark mode. Once it gets local time from Home Assistant, it checks the schedule every minute. Colors fade over two seconds. A theme change leaves the brightness alone and keeps a blanked screen off. Sunrise and sunset are displayed as countdowns only.

**Press BOOT** to switch the backlight off. Press again to restore automatic brightness for the current light level. Both transitions take 300 ms. Restarting also restores automatic mode.

The backlight starts at 22%. The VEML7700 measures ambient light every three seconds. The first valid reading sets the target. A rolling median of three readings then filters out brief flashes. Brightness fades over four seconds and holds its last target if readings stop.

| Ambient light (lux) | ≤ 0.32 | 15 | 33 | 90 | ≥ 200 |
| --- | ---: | ---: | ---: | ---: | ---: |
| Backlight PWM | 22% | 28% | 34% | 50% | 100% |

<details>
<summary>Brightness curve and troubleshooting</summary>

[AutoBacklight](esphome/panel_helpers.h) interpolates CIE L* lightness over the logarithm of illuminance between these five points. Changes below 0.5 L* are ignored except at the limits. The model approximates linear luminance above 20% PWM. The backlight can flicker near that threshold, so the minimum is 22%. ESPHome logs the requested brightness, which differs from the backlight PWM duty cycle.

Cover the sensor, then shine a light on it. Wait ten seconds at each step and check `panel_lux` and `Brightness` in the ESPHome logs. The sensor runs locally with 1× gain and 100 ms integration. Very bright light can saturate it. It does not create a Home Assistant entity.

</details>

## Hardware

| Part | Connection |
| --- | --- |
| [Waveshare ESP32-S3-LCD-3.16](https://www.waveshare.com/esp32-s3-lcd-3.16.htm) | USB-C for power and initial flashing. The ST7701 display runs in landscape at 820 × 320. |
| [Vishay VEML7700](https://www.vishay.com/en/product/84286/) · [example module](https://www.nznelectronics.co.nz/products/veml7700-ambient-light-sensor-module) | Dedicated I²C port on the board and the cable supplied by Waveshare. |

### Connect the light sensor

1. Plug the **cable supplied by Waveshare** into the [dedicated I²C port on the display board](https://www.waveshare.com/wiki/ESP32-S3-LCD-3.16).
2. Connect the other end to the VEML7700 module, following the labels on the module.
3. Position the sensor where it picks up room light without facing the screen.

The firmware already includes the sensor settings. Automatic brightness starts as soon as you flash the panel.

## Quick start

1. Install [Yandex Pogoda](https://github.com/yandex/pogoda-home-assistant) in Home Assistant. Find the entity IDs under **Developer Tools → States**. The panel reads them directly, so no extra forecast package is needed.
2. In ESPHome Device Builder **2026.11.0 or later**, put [waveshare-ha-panel.yaml](esphome/waveshare-ha-panel.yaml) and [panel_helpers.h](esphome/panel_helpers.h) in the same configuration directory.
3. Add the three entries from [secrets.example.yaml](esphome/secrets.example.yaml) to your local `secrets.yaml`. Keep existing entries. Set your Wi-Fi credentials and generate a unique API key in Device Builder or with `openssl rand -base64 32`.
4. Replace the sample IDs in `substitutions` using the table below. If the screen is upside down, change `lvgl.rotation` from `270` to `90`.
5. Connect USB-C and choose **Install**. The first build downloads Fira Code from Google Fonts. Add the device to the ESPHome integration in Home Assistant using the same API key. Future updates can go over Wi-Fi.

| Setting | Home Assistant entity |
| --- | --- |
| `weather_entity` | Yandex Pogoda weather entity for temperature, feels-like temperature and wind |
| `condition_entity` | **Condition Yandex** reports current weather conditions. For example, the panel displays `overcast` as “Пасмурно” and `rain` as “Дождь”. |
| `sunrise_entity` | Next sunrise |
| `sunset_entity` | Next sunset |
| `temperature_entity` | Indoor temperature in °C |
| `humidity_entity` | Relative humidity in % |
| `voc_entity` | VOC concentration in ppb. The label is fixed, so check the sensor’s unit. |
| `co2_entity` | CO₂ concentration in ppm |

For CLI installation, prepare `esphome/secrets.yaml` as above and run these commands from the repository root. Select the USB port when prompted.

```sh
esphome config esphome/waveshare-ha-panel.yaml
esphome run esphome/waveshare-ha-panel.yaml
```

## Layout

Import [the sample layout](designer/panel-designer-import.yaml) into LVGL Designer on an 820 × 320 landscape canvas. The previews use sample values. Copy the edited positions and sizes into `lvgl.widgets` in the firmware YAML. Keep the existing widget IDs and theme styles so live updates still work.

[MIT License](LICENSE)
