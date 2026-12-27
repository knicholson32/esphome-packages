# esphome-packages

Shared ESPHome packages and external components.

## Components

### emc2303

Microchip EMC2303 3-channel I2C fan controller: PWM or closed-loop RPM outputs, plus tachometer sensors.

```yaml
external_components:
  - source: github://knicholson32/esphome-packages@main
    components: [emc2303]

emc2303:
  id: emc_hub
  address: 0x2C
  update_interval: 2s

output:
  - platform: emc2303
    emc2303_id: emc_hub
    id: fan1_output
    channel: 1 # 1-3
    min_drive: 15

sensor:
  - platform: emc2303
    emc2303_id: emc_hub
    channel: 1
    name: "Fan 1 RPM"

fan:
  - platform: speed
    output: fan1_output
    name: "Fan 1"
```

## Sounds

Short 16 kHz mono 16-bit FLAC chimes for on-device playback with the `speaker` media player.
These are third-party sounds and are not covered by this repository's MIT license.

| File | Title | Artist |
| --- | --- | --- |
| `sounds/double-chime.flac` | Airplane chime - warning beeps | Jochi SFX |
| `sounds/single-chime.flac` | Airplane chime - warning beeps | Jochi SFX |
| `sounds/startup.flac` | UI alert - friendly marimba | Roy's Noise! |
