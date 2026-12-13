# ESP32-Christmas

A snowman waves next to a Christmas tree as the northern lights drift over a snowy cottage. Fairy lights sparkle, smoke curls out of the chimney and snow falls at three different speeds. The eight-second scene starts automatically.

<p align="center"><img src="docs/images/demo.gif" width="432" alt="The snowman and Christmas tree on a simulated M5StickC Plus"></p>

[Watch the animation without the bezel](docs/images/christmas.gif)

## Controls

| Action | ESP32 | Windows |
|---|---|---|
| Make the snowman wave | Tap A | Z |
| Change the sky and lights | Tap B | X |
| Pause or resume | Hold A | Space |
| Steer the snowfall | Tilt the device | Arrow keys |

![Three winter skies](docs/images/themes.png)

## Hardware

Install the M5Stack board package, [M5Unified](https://github.com/m5stack/M5Unified) and [M5GFX](https://github.com/m5stack/M5GFX). The build targets m5stack:esp32 2.0.8 with both libraries at 0.3.1. Open [Christmas.ino](Christmas/Christmas.ino) in Arduino IDE, choose M5StickC Plus or Core2, select the serial port and upload.

The M5StickC Plus uses its native 240 × 135 display. Core2 centres a 320 × 180 image. [Config.h](Christmas/Config.h) sets brightness, tilt sensitivity and the minimum frame interval. Monitor frame timing at 115200 baud.

## Animation

[Scene.cpp](Christmas/Scene.cpp) draws each frame in RGB565. The snowman lifts its elbow and swings a mitten, and the lights follow a wave along each garland. The simulation advances in 25 ms steps. The sketch transfers the image in alternating DMA strips.

![The snowman waving](docs/images/action.png)

## Desktop simulator

Build with CMake 3.16 or later and a C++17 compiler.

~~~powershell
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release
ctest --test-dir build -C Release --output-on-failure
~~~

Open Christmas.exe in build/tools/simulator or its Release subdirectory. Press Escape to close. See [simulator notes](tools/simulator/README.md) to regenerate the previews.

## License

[Apache License 2.0](LICENSE). Original artwork drawn in C++. The sketch and simulator build on ESP32-Halloween and ESP32-DrStrangePortal by Luis Llamas.
