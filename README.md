# -accelerometer-calibration-EFM8BB52
Real-time accelerometer calibration using SPI and UART protocols on EFM8BB52 microcontroller
# Accelerometer Sensor Calibration — EFM8BB52

Real-time 3-axis accelerometer calibration using the EFM8BB52 
microcontroller and ADXL363 (Accel 16 Click) sensor.

University project — Ravensburg-Weingarten University of Applied 
Sciences (RWU), 2025.

## What it does
- Communicates with ADXL363 accelerometer via SPI (bit-banged)
- Reads X, Y, Z acceleration data as signed 12-bit values
- Sign-extends to 16-bit and transmits live via UART at 115200 baud
- Displays real-time axis data on a PC terminal (h-Term)

## Hardware
| Component | Details |
|---|---|
| Microcontroller | Silicon Labs EFM8BB52 |
| Sensor | Analog Devices ADXL363 (Accel 16 Click) |
| Communication | SPI (bit-banged) + UART |
| Clock | 24.5 MHz HFOSC0 |
| Baud rate | 115200 |

## Pin Connections
| Signal | MCU Pin |
|---|---|
| SCK | P1.0 |
| MISO | P1.1 |
| MOSI | P1.2 |
| CS | P1.3 |
| LED | P1.4 |

## How it works
1. MCU initialises UART and SPI GPIO pins
2. ADXL363 is soft-reset (0x52 → register 0x1F)
3. Sensor switched to measurement mode (0x02 → register 0x2D)
4. X, Y, Z axis registers read continuously in a loop
5. 12-bit values sign-extended to 16-bit and sent via UART

## Sample output
```
X: 0002  Y: 0010  Z: 0070
X: 0002  Y: 0010  Z: 0070
X: -001  Y: 0011  Z: 0071
```

## Tools used
- Silicon Labs Simplicity Studio
- C (EFM8BB52 register-level programming)
- h-Term (serial terminal)

## Files
- `spi_accel_16_main.c` — full firmware source code
- `Final_project.pdf` — full project report with timing diagrams,
   SPI protocol explanation and results
