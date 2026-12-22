# Heart Rate Monitor

A heart rate monitor that reads a heartbeat signal, detects each beat, and shows the
beats per minute (BPM) live on an LCD. It runs on an NXP KL25Z board (ARM Cortex-M0+)
and is written in C with no operating system underneath.

I built it for ENGR 355, Embedded System Design, at Walla Walla University in
Winter 2026.

| Reading 120 BPM | The test signal, 2 beats per second |
|:---:|:---:|
| <img src="photos/bpm_on_lcd.jpg" width="260" alt="Board with an LCD showing 120 BPM and an ADC value of 1257"> | <img src="photos/test_signal.jpg" width="260" alt="Signal generator set to a 2 Hz heartbeat waveform"> |

2 beats per second is 120 beats per minute, so the reading matches the signal.

## What worked and what didn't

- **The firmware worked.** I tested it on the KL25Z development board, with a signal
  generator playing a heartbeat waveform. It has not been tested on a real person.
- **My own circuit board didn't.** It was the first PCB I ever designed. The soldering
  didn't go well, and I ran out of time to fix it, so I couldn't use it for the
  project.

## How it works

```
heartbeat signal -> ADC -> beat detection -> BPM -> LCD
```

1. **Read the signal.** The ADC turns the voltage into a number from 0 to 4095.
2. **Detect the beat.** When the number goes above an upper threshold, that counts as
   a beat. The code won't count another one until the signal drops below a lower
   threshold. This keeps it from counting the same heartbeat twice.
3. **Calculate the BPM.** A timer counts every millisecond, so I know how long it has
   been since the last beat: `BPM = 60000 / time between beats`.
4. **Show it.** The LCD shows the BPM, with the raw ADC value under it. A push button
   switches between the menu, the BPM screen and the credits.

The PCB I designed also had an op-amp circuit (OPA377) to amplify a real heartbeat
signal, which is only a few millivolts.

## What I learned

- **Show the raw numbers.** For a long time I couldn't get an accurate BPM because I
  was guessing the thresholds. Once I put the ADC value on the LCD, I could see the
  signal and pick thresholds that worked.
- **Give yourself a sign of life.** I made the red LED blink whenever the clock was
  running. If it was blinking, I knew the timer was fine and the problem was
  somewhere else.
- **Hardware needs as much care as code.** Good layout and soldering matter just as
  much as the firmware.

## What I'd improve

- Use interrupts for the ADC and the button instead of checking them in a loop
- Filter the signal to reduce noise
- Fix the PCB and test it with a real heart rate sensor

## Files

| File | What it is |
|------|------------|
| `heart_rate_monitor.c` | All of the firmware |
| `ENGR355_design_report.pdf` | The full report, with the schematic |
| `photos/` | The board running and the test signal |

To build it, open the code in Keil µVision with the `MKL25Z4.h` headers and target the
FRDM-KL25Z board.
