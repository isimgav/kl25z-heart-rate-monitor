# Heart Rate Monitor (KL25Z / ARM Cortex-M0+)

An embedded heart rate monitor built for ENGR 355 (Embedded Systems) at Walla
Walla University. It samples a heartbeat waveform with the ADC of an NXP
MKL25Z128 (ARM Cortex-M0+), detects each beat, computes beats per minute, and
shows the result live on an LCD. The firmware is in
[`heart_rate_monitor.c`](heart_rate_monitor.c), and the full design write-up is
in [`ENGR355_design_report.pdf`](ENGR355_design_report.pdf).

## How it works

```
heartbeat signal -> OPA377 op-amp front end -> 12-bit ADC -> beat detection -> BPM -> LCD
```

- **Analog front end** — an OPA377 op-amp conditions the low-amplitude
  (millivolt) heartbeat signal up to a level the microcontroller's ADC can read,
  with an RC network to reduce noise.
- **Sampling** — the ADC runs at 12-bit resolution (0–4095) with a software
  trigger, sampled inside the main loop.
- **Timing** — the SysTick timer fires every 1 ms and increments a millisecond
  counter, which is used to measure the interval between beats.
- **Beat detection** — `detect_heartbeat()` uses a two-threshold arm/disarm
  scheme: it registers a beat when the signal rises above the upper threshold,
  then refuses to count again until the signal drops back below a lower
  threshold. This rejects the double-counting you get from a single threshold.
  BPM is computed from the beat-to-beat interval as `BPM = 60000 / beat_period_ms`.
- **Display & UI** — an LCD shows the BPM (and the raw ADC value, for
  debugging). Push buttons cycle through display modes, with a debounce delay so
  one press registers once.
- **DAC loopback** — the firmware can mirror samples out through the DAC to an
  oscilloscope, which is how I checked the signal chain and tuned the detection
  thresholds during bring-up.

## Hardware status — what actually ran

I designed the analog front end and laid out a custom PCB for this project in
KiCAD (my first board). The board didn't come together: the soldering didn't go
well and I couldn't get a reliable assembled board in time, so I validated the
**full firmware pipeline on the FRDM-KL25Z development board**, with a signal
generator standing in for the heartbeat waveform. The ADC sampling, SysTick
timing, two-threshold beat detection, BPM math, LCD output, and DAC debugging
loop all work on the dev board; the custom PCB itself was not functional.

The honest takeaway from the project was a hardware lesson, not a software one —
careful footprint choice, layout, and soldering technique matter as much as the
firmware. The KiCAD schematic and a fuller discussion are in the design report.

## Files

| File | What it is |
|------|-----------|
| `heart_rate_monitor.c` | The complete firmware (ADC, SysTick, beat detection, LCD, DAC, UI) |
| `ENGR355_design_report.pdf` | Full design write-up: hardware, firmware, schematics, results |
| `demo.jpeg` | The system running on the bench |

## Toolchain

Written in C against the MKL25Z4 CMSIS headers (`MKL25Z4.h`), built in Keil
µVision for the FRDM-KL25Z board.
