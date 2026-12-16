# Flow Sensor Testing and Calibration

## Objective

The Sensirion SLF3S-0600F is a thermal flow sensor that measures
liquid flow by locally heating the liquid and detecting heat
transport induced by the flow. Liquids with different
thermophysical properties can result in sensor readings
different from its actual flow rate.

The goal of this calibration is to establish a mapping between
the sensor readings for the target solution and its actual flow
rate, using water as a reference.

## Hardware Setup

- **Flow sensor:** Sensirion SLF3S-0600F, connected to an
  Arduino Due via I<sup>2</sup>C.
- **Syringe pump:** [Jubilee 10cc Syringe Tool](https://jubilee3d.com/index.php?title=10cc_Syringe_Tool),
  controlled by an Arduino Uno with an A4988 stepper motor driver.

## Installation

Create a venv and install packages:

```bash
python3 -m venv venv
source venv/bin/activate
pip install -r requirements.txt
```

## Experiment Procedure

### 1. Hardware Preparation

- Upload `./syringe_control/syringe_control.ino` to the Arduino
  Uno (syringe pump).
- Upload `./log_sensor/log_sensor.ino` to the Arduino Due
  (flow sensor).
- Connect both Arduinos to the computer. Connect the syringe motor
  to external 12V power supply.
- Verify that the serial port names in `log_data.py` match
  the ports assigned to the two Arduinos.

### 2. Data Collection

- Run the data logging script, which initiates
  syringe extrusion, logs flow sensor readings, and synchronizes
  the data using a common time base.

```bash
python log_data.py
```

- Modify `STEPS_PER_SEC` in `log_data.py` to test a range of
  extrusion speeds in motor steps per second.

```
100, 150, 200, 250, 300, 350, 400, 450, 500, 550, ...
```

- Repeat the measurements for both water and the target solution
  at each speed.

### 3. Data Processing and Calibration

Each session currently moves liquid for 80 seconds.

- Exclude approximately the first and last 10 seconds of
  each trial to minimize transient effects.
- Calculate the mean sensor reading over the remaining
  60-second interval.
- Establish a mapping between motor speed and the reference
  water flow rate.
- Establish a calibration curve that maps the sensor
  readings of the target solution to actual flow rates.

### 4. Independent Syringe Testing

Use `./syringe_test/syringe_test.ino` to move the syringe
independently without the flow sensor.

## Data

Logges data are stored in `./calibration_*` directories.
