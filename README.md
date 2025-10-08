# About

This project implements a brushless motor PID controller for a Raspberry Pi
Pico with the [RP2040](https://datasheets.raspberrypi.com/pico/pico-datasheet.pdf)
micro-controller.
The motor with a propeller is mounted on a free end of a beam of a pendulum,
together with the 6-axis accelerometer and gyroscope
([MPU-6050](https://invensense.tdk.com/wp-content/uploads/2015/02/MPU-6000-Register-Map1.pdf)).
The Pico controls the motor by sending PWM signal to the motor's ESC,
based on the readings from the accelerometer and the gyroscope.
The controller will try to hold the beam at the desired angle,
which can be adjusted with the joystick (potentiometer).
Live data is displayed on a 640 x 480 @ 60Hz VGA display.

The project consists of two parts:
* t4co: some tools for producing the final binary for the Pico
* pico: program for the Pico


# Build
To build the project you will need the `arm-none-eabi-gcc` cross compiler
and the usual x86-64 `gcc` compiler toolchains.

```
sudo apt install gcc gcc-arm-none-eabi          # Ubuntu
```
```
sudo dnf install gcc arm-none-eabi-gcc          # Fedora
```
```
sudo xbps-install gcc cross-arm-none-eabi-gcc   # Void Linux
```

To download and compile this project run:
```
git clone https://github.com/jbrglez/pico-drone.git
cd pico-drone
./build.sh
```
Finaly flash the Pico with produced binary `pico/build/drone.uf2`


![Schematic](misc/Pico_Drone.svg)
