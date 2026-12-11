# Find-My-Pi
A hide-and-seek game on two Raspberry Pis that uses UWB to measure the distance between players.

The distance is calculated from how long radio signals take to travel between the two devices, timestamped by a DW1000 UWB chip with a resolution of about 15 picoseconds. 
A double-sided two-way ranging protocol cancels out the clock differences between the devices, and the result is filtered and streamed live to the seeker's browser.

## My contribution
Together with a teammate, I was responsible for the UWB part of the system: we wrote the SPI and DW1000 drivers
that configure the UWB modules and send and receive radio frames, and tested the ranging between the two devices.

## Tacknologies 
C++20 · Raspberry Pi · UWB (DW1000) · SPI · GPIO · threads · HTTP/WebSocket · JavaScript · CMake

## Project structure

```
find-my-pi/
├── UWB/                  # Shared UWB code (used by both Pis)
│   ├── SPIDriver         # SPI communication with the UWB chip
│   ├── UWBDriver         # DW1000 driver: setup, send and receive frames
│   ├── UWBRanging        # Ranging protocol (POLL → RESPONSE → FINAL → REPORT)
│   └── UWBModule         # Runs the ranging in its own thread
├── Hider/
│   ├── src/              # Game logic, distance calculation, found button
│   ├── server/           # HTTP and WebSocket server
│   └── modultest/        # Module tests
└── Seeker/
    ├── src/              # Game session and controller
    ├── client/           # Client and browser UI (HTML/JS)
    └── modultest/        # Module tests
```

## Third-party libraries

The server uses asio, RESTinio, fmt, json_dto, llhttp, expected-lite and RapidJSON,
which are included in `Hider/server/external/`
