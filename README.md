# Soft Gripper – Experimental Testing

## Overview

This project provides an experimental testing framework for a tendon-driven soft gripper. It supports manual servo control, repeatability testing, holding force measurements, automatic data logging and statistical analysis.

## Project structure

| File / folder | Description |
|---|---|
| `Cadfile/` | CAD files for the gripper hardware |
| `Cadfile/Gear-Holder.stl` | STL model for the gear holder |
| `Control_code/` | Arduino firmware and Python experiment tools |
| `Control_code/gripper_testing.ino` | Arduino sketch entry point |
| `Control_code/gripper_control.cpp` and `.h` | Servo control implementation and interface |
| `Control_code/experimental_testing.cpp` and `.h` | Experimental procedure implementation and interface |
| `Control_code/serial_logger.py` | Serial communication and automatic CSV logging |
| `Control_code/analyse_results.py` | Statistical analysis and figure generation |
| `Control_code/results/` | Experimental measurements and analysis outputs |
| `Control_code/motor_spec.txt` | Servo motor specifications |
| `Control_code/tests.txt` | Experimental requirements |

## Setup

Install the required Python libraries:

```cmd
python -m pip install pyserial pandas matplotlib
```

Install the Arduino AVR core and Servo library:

```cmd
arduino-cli core install arduino:avr
arduino-cli lib install Servo
```

Compile the Arduino implementation:

```cmd
arduino-cli compile --fqbn arduino:avr:uno Control_code/gripper_testing.ino
```

## Running the experiments

1. Connect the Arduino and identify its serial port:

   ```cmd
   arduino-cli board list
   ```

2. Upload the Arduino program (replace `COM3` with the correct port):

   ```cmd
   arduino-cli compile --upload --fqbn arduino:avr:uno --port COM3 Control_code/gripper_testing.ino
   ```

3. Start the experimental logger:

   ```cmd
   python Control_code/serial_logger.py
   ```

4. Select the appropriate option from the main menu:

   | Option | Function |
   |---|---|
   | 1 | Manual control and calibration |
   | 2 | Grasp and repeatability test |
   | 3 | Holding force test |
   | 4 | System status |
   | 5 | Stop servo movement commands |

5. Follow the terminal instructions. Completed trials are automatically saved in `Control_code/results/`.

## Experimental measurements

The framework records:

- Grasp success and repeatability.
- Object mass, planned lifting height and transport distance.
- Holding force and lifting ratio inputs.
- Response time and cycle duration.
- Slipping, deformation, damage and failure modes.
- Servo angles. Vacuum-related CSV fields are retained for compatibility and recorded as zero.

Perform at least five trials per object and experimental condition. Physical measurements must be obtained using a scale, dynamometer, measuring tape and video recordings.

For holding force tests, prefix failure descriptions with `failure:` or `limit:` to distinguish grasp failure from reaching the safe test limit.

## Results analysis

After completing the experiments, run:

```cmd
python Control_code/analyse_results.py
```

Summary tables, performance metrics and figures with standard deviation error bars are saved in `Control_code/results/analysis/`.

## Software verification

```cmd
arduino-cli compile --fqbn arduino:avr:uno --warnings all Control_code/gripper_testing.ino
python -m py_compile Control_code/serial_logger.py Control_code/analyse_results.py
```

## Safety and limitations

- Calibrate safe servo angles before operating the assembled gripper.
- Ensure an accessible physical power cutoff.
- Servo position is commanded but not measured directly.
- Disconnecting the serial logger does not stop the actuators.
- The Arduino and Python compilation checks have passed. Full runtime integration and physical hardware testing remain pending.