# Alfa-C Datalogger – User Manual

## 1. Introduction

The Alfa-C Datalogger measures the electrical power delivered by an
Alfa-C module to a load, together with two temperatures. It can show
the readings live on its screen, or record them to a microSD card so you
can look at them later on a computer (for example in Excel).

Every 5 seconds it measures:

| Measurement | Definition | Range |
|---|---|---|
| **T1, T2** | Temperature at each of the two PT1000 temperature probes | About −50 °C to +300 °C (check your probes' own temperature rating too) |
| **Bus** | Voltage on the measured line | 0 to 36 V |
| **Current** | Current flowing from the Alfa-C to the load | 0 to 150 mA, resolution about 0.005 mA |
| **Power** | Voltage × current | 0 to about 5 W |

 **WARNING: Do not exceed 36 V or 150 mA on the Alfa-C / Load connectors.**
 Above 150 mA the current reading stops being correct, and higher voltages can damage the device. Never connect it to mains power.

## 2. What's on the Board

- **Screen** – shows the readings.
- **Mode switch** – chooses between *Live* (watch readings on the
  screen) and *Record* (save readings to the SD card).
- **Coloured status light (PRG-LED)** – flashes each time a reading is taken.
- **Power light (PWR)** – on whenever the device has power.
- **Charge light (CHG)** – on while the battery is charging.
- **USB-C socket** – charges the battery and connects to a computer.
- **Battery connector** – for a single-cell 3.7 V LiPo battery (2-pin
  JST-PH plug).
- **microSD card slot** – where recordings are saved.
- **Alfa-C connector** and **Load connector** – screw terminals for the
  circuit being measured.
- **PT1000 1** and **PT1000 2 connectors** – screw terminals for the two
  temperature probes.
- **Reset button** (RST) – restarts the device.
- **Boot button** (BOOT) – only needed for software updates; you don't need to press it in normal use.

![Datalogger Board Layout](Datalogger-v0-diagram.png)

## 3. Setting up

1. **Connect the temperature probes** to the PT1000 1 and PT1000 2
   terminals. PT1000 probes have no polarity, so either wire can go in
   either terminal. If they are the three wire ones, connect one wire of each color and leave the third one free.
2. **Connect the circuit you want to measure:** the Alfa-C module to the
   **Alfa-C** terminals, and the load to the **Load** terminals. **Be sure to match the + and − markings**. Typically the Alfa-C uses a white wire for + and a black wire for -. The current flows from the Alfa-C through the
   device to the load.
3. **Insert a microSD card** if you want to record (FAT32 formatted;
   cards up to 32 GB are safest).
4. **Power it on:** plug in the battery, or a USB-C cable, or both. The USB-C can come from wall power, a computer, a portable charger, or even a cell phone. There is no on/off switch; the device starts as soon as it has power and
   runs until the power is removed.  **Do not attempt to power the device with anything except USB-C or a 3.7V LiPo Battery.** (AA/AAA batteries are not rechargeable and attempting to connect them to the battery port will create a fire hazard)

## 4. Using the device

### Live mode – watching readings

Set the mode switch to Live (left position). The status light flashes **green** and the screen shows:

```
4.05V          [battery] 87%
T1           23.41 C
T2           80.02 C
----------------------------
Bus          3.512 V
Current     12.35 mA
Power       43.4 mW
```

The top line shows the battery voltage and charge level. When the
device is connected to a computer it shows **USB** in the corner instead,
because the battery level can't be measured reliably while charging.

### Record mode – saving readings to the SD card

Flip the mode switch to the right position. If an SD card is found, the status light flashes **blue** and recording starts straight away. If the status light flashes **red**, an SD card has not been found.

- **On battery,** the screen turns off to make the battery last longer.
  This is normal; the blue flashes show it is still recording.
- **Connected to a computer,** the screen stays on and shows **REC** at
  the top.

Each time you switch to Record, a new file is started, so separate
recordings never mix. 

**To stop recording,** flip the switch back to Live. Do this before
removing the SD card. (If the card is pulled out or power is lost by
accident, at most the last reading is lost.)

**Tip:** the device has no clock, so it doesn't know the date or time.
Write down when you started each recording.

### Reading the recordings on a computer

Take out the SD card and open it on a computer. Recordings are named
`log_0001.csv`, `log_0002.csv` and so on, numbered in the order they were
made. They open directly in Excel or any spreadsheet program. The
columns are:

| Column | Meaning |
|---|---|
| `millis` | Time since the device was powered on, in milliseconds (divide by 1000 for seconds) |
| `t1_C`, `t2_C` | Temperatures T1 and T2 in °C |
| `bus_V` | Voltage in V |
| `current_mA` | Current in mA |
| `power_mW` | Power in mW |

A value of `nan` means that sensor wasn't connected at the time.

## 5. Battery and charging

- Charge the battery by plugging in USB-C, from a computer or a USB
  charger. The charge light (CHG) is on while it charges.
- With a 1000 mAh battery, expect roughly **a week or more** of
  recording with the screen off, or **about 3 days** in Live mode.
  These are estimates; actual times depend on the battery and SD card.
- If the battery is completely flat, leave the device on USB for a
  while before using it. It may not start properly until the battery has
  some charge.

## 6. Status light

| Light | Meaning |
|---|---|
| Green flashes | Live mode, everything working |
| Blue flashes | Recording to the SD card |
| Red flashes in Live mode | A sensor wasn't found – check the connections and press Reset (RST) |
| Red flashes in Record mode | No SD card, or the card isn't working. The device keeps retrying every 5 seconds, so inserting a card starts the recording |

## 7. Troubleshooting

| Problem | What to do |
|---|---|
| Screen is blank while recording | Normal on battery. Check that the status light is flashing blue. |
| Screen shows **NO SD** | Insert a microSD card, or try another card formatted as FAT32. |
| A temperature shows `--` on screen (`nan` in the file) | That probe is unplugged or a wire is loose. |
| Current reads negative | The Alfa-C and Load connections are swapped, OR the Alfa-C is not hot enough to start producing current yet. |
| Battery level shows **USB** | Normal while connected to a computer. Unplug it and power it on with just a battery connected to see the battery level. |
| Device doesn't respond | Press the Reset button. If that doesn't help, charge the battery for a while on USB. |
| Readings look wrong | Check the connections, and that you are within the ranges listed at the top of this manual. |
