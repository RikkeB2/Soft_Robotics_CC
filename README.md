# Soft Gripper – Experimental Testing

## Overview

This project provides an experimental testing framework for a tendon-driven soft gripper. It supports manual servo control, repeatability testing, holding force measurements, automatic data logging and statistical analysis.

## Project structure

| File / folder | Description |
|---|---|
| `gripper_testing/` | Arduino control and experimental procedures |
| `serial_logger.py` | Serial communication and automatic CSV logging |
| `analyse_results.py` | Statistical analysis and figure generation |
| `results/` | Experimental measurements and analysis outputs |
| `motor_spec.txt` | Servo motor specifications |
| `tests.txt` | Experimental requirements |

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
arduino-cli compile --fqbn arduino:avr:uno gripper_testing
```

## Running the experiments

1. Connect the Arduino and identify its serial port:

   ```cmd
   arduino-cli board list
   ```

2. Upload the Arduino program (replace `COM3` with the correct port):

   ```cmd
   arduino-cli compile --upload --fqbn arduino:avr:uno --port COM3 gripper_testing
   ```

3. Start the experimental logger:

   ```cmd
   python serial_logger.py
   ```

4. Select the appropriate option from the main menu:

   | Option | Function |
   |---|---|
   | 1 | Manual control and calibration |
   | 2 | Grasp and repeatability test |
   | 3 | Holding force test |
   | 4 | System status |
   | 5 | Stop servo movement commands |

5. Follow the terminal instructions. Completed trials are automatically saved in `results/`.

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
python analyse_results.py
```

Summary tables, performance metrics and figures with standard deviation error bars are saved in `results/analysis/`.

## Software verification

```cmd
arduino-cli compile --fqbn arduino:avr:uno --warnings all gripper_testing
python -m py_compile serial_logger.py analyse_results.py
```

## Safety and limitations

- Calibrate safe servo angles before operating the assembled gripper.
- Ensure an accessible physical power cutoff.
- Servo position is commanded but not measured directly.
- Disconnecting the serial logger does not stop the actuators.
- The Arduino and Python compilation checks have passed. Full runtime integration and physical hardware testing remain pending.