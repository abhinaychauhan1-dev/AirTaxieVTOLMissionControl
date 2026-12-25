# AirTaxi eVTOL Operations Console

An in-process Qt 6 / C++17 ground-control-station prototype. The running application uses a C++ mission-state controller with a QML operations display; it does not currently exchange data with a real aircraft or UTM service.

## Current implementation

### Implemented and active

- Departure and arrival phase sequences.
- An 80 ms `MissionController` simulation timer that updates phase progress, altitude, ground speed, vertical speed, heading, battery SOC, and route progress.
- Operator controls for operation selection, operational-intent clearance, start, pause/resume, safety hold, and reset.
- Dispatch gates for UTM link availability, battery reserve (30% start threshold), clearance, and safety-hold state.
- A 30-entry timestamped event log retained in memory.
- A Qt Quick PFD built with Canvas/Item/Rectangle elements and an animated plan-view mission scene.
- 4D corridor and diversion functions in `MissionController`, including lateral/vertical deviation limits and a 15-second resolution timer.

### Implemented but not wired into the running UI

- `TelemetryReceiver` provides a 68-byte packed UDP datagram receiver on port `14550`, CRC16-CCITT validation, a 400 ms watchdog, and dropped/valid frame signals. It is compiled but is not instantiated or exposed to QML by `main.cpp`.
- `FlightDataRecorder` provides a two-thread ring-buffer recorder and replay engine for `.fdr` logs. It is compiled but is not instantiated or exposed by `main.cpp` or QML.
- `GeoMissionMap.qml` provides an OSM/QtLocation map view. It is packaged in `qml.qrc` but is not imported by `Main.qml`, and the `.pro` file does not enable `location` or `positioning`.
- The current UI displays synthetic power values initialized to zero in `MissionController`; no UDP telemetry source updates them yet.

### Not implemented

- External UTM/UAS Service Supplier connectivity. `utmConnected`, `requestClearance()`, and clearance IDs are simulated in `MissionController`.
- Live aircraft telemetry ingestion in the running application.
- Flight recording/replay controls in the UI.
- A georeferenced live map in the active window.
- Persistence of mission state or event history outside the process.
- Automated test targets or test source files.
- Shaders or model/3D assets. PFD and mission visuals are drawn by Qt Quick elements and Canvas 2D.

## Architecture

| Layer | Responsibility |
| --- | --- |
| `src/main.cpp` | Creates `MissionController`, exposes it as the `mission` QML context property, loads `qrc:/qt/qml/AirTaxi/qml/Main.qml`, and runs the GUI event loop. |
| `src/MissionController.{h,cpp}` | Owns mission state, departure/arrival phase lists, safety gates, simulated telemetry, corridor timestamps, diversion checks, and event log. |
| `src/TelemetryReceiver.{h,cpp}` | Standalone worker-thread UDP transport implementation; currently not composed into the application. |
| `src/FlightDataRecorder.{h,cpp}` | Standalone writer/replay implementation with a writer thread and SPSC ring buffer; currently not composed into the application. |
| `qml/Main.qml` | Top-level window, HUD, controls, PFD/MissionScene layout, and mission event/power presentation. |
| `qml/PrimaryFlightDisplay.qml` | Canvas-based PFD with attitude, tapes, VSI, compass, and nacelle gauge. |
| `qml/MissionScene.qml` | Plan-view route and aircraft animation driven by mission properties. |
| `qml/GeoMissionMap.qml` | Optional QtLocation/OSM map component; not enabled or instantiated. |

`MissionController` owns all state mutations used by the active UI and updates through Qt properties/signals/Q_INVOKABLE methods. QML receives read-only snapshots and invokes operator commands; it does not directly mutate controller internals.

Concurrency currently present in source:

- The GUI and mission simulation timers run on the Qt GUI thread.
- `TelemetryReceiver` owns an internal `QThread` and moves itself, socket, and watchdog onto it.
- `FlightDataRecorder` owns a writer `QThread`; it uses a fixed-size 1024-frame SPSC ring and the writer thread for batched, compressed disk I/O.
- Those two transport/recording components are source-level implementations only: no runtime wiring invokes or connects them.

## State and protocol details

The active mission state machine has two operation modes:

- Departure: Preflight, UTM clearance, Vertical lift, Wing transition, Corridor climb, Handoff.
- Arrival: Inbound, UTM clearance, Approach, Hover transition, Vertical descent, Landing secured.

Safety/start behavior in `MissionController`:

- `startMission()` requires clearance, UTM connectivity, battery SOC of at least 30%, and no HOLD state.
- `initiateSafetyHold()` stops the mission timer and sets HOLD.
- Loss of simulated UTM connectivity while running also invokes a safety hold.
- Reset clears clearance and returns the mission to the initial phase.

The UDP packet format in `TelemetryReceiver` is fixed at 68 bytes, uses a CRC16-CCITT seed of `0xFFFF`, and stores the checksum over the preceding fields. No external sender or complete protocol specification is included in the repository.

## Build

This repository currently uses qmake, not CMake. There is no `CMakeLists.txt`. The build target is declared in `AeroTransitionEvtol.pro`:

- Target: `AeroTransitionEvtol`
- Language: C++17
- Qt modules: `quick`, `qml`, `network`
- UI resources: `qml.qrc`

Prerequisites:

- Qt 6.7 or newer
- A C++17 compiler
- Qt Quick and Qt Quick Controls QML modules
- `qmake`
- A platform build tool (`mingw32-make` for the checked-in Windows/MinGW build layout)

From a Qt-enabled Windows terminal:

```powershell
qmake -o Makefile .\AeroTransitionEvtol.pro
mingw32-make -j
.\release\AeroTransitionEvtol.exe
```

For a clean regenerated build, remove generated Makefiles/object/output directories only when you have no local changes needing them, then run:

```powershell
qmake -o Makefile .\AeroTransitionEvtol.pro
mingw32-make clean
mingw32-make -j
.\release\AeroTransitionEvtol.exe
```

The existing source includes a prebuilt Windows executable at `release/AeroTransitionEvtol.exe`. It is generated output and does not replace a source build.

## Run

1. Start `AeroTransitionEvtol.exe`.
2. Select **Departure** or **Arrival**.
3. Confirm the displayed readiness gates.
4. Use **REQUEST UTM CLEARANCE**, then **START MISSION**.
5. Use **SAFETY HOLD** or **ABORT / RETURN TO BASE** to exercise abnormal/reset behavior.

No command-line arguments, environment variables, application settings, or runtime configuration files are read by the current entry point.

## Configuration and presentation

- Mission behavior is hardcoded in `MissionController`: thresholds, corridor waypoints, phase timing, headings, starting battery SOC, and 10-minute corridor schedule.
- The active application uses a fixed dark aerospace palette and `Bahnschrift`/`Cascadia Mono` font family choices.
- There is no localization framework or translation catalog; QML/UI strings are not wrapped in `qsTr`.
- `GeoMissionMap.qml` contains a `darkMode` property and falls back from its dark Carto tile host to standard OSM if tile loading reports an error. This component is not active in the built UI.
- The 4D corridor uses hardcoded Manhattan/Manhattan-area coordinates and only links to the abstract mission scene, not the inactive geographic map.

## Testing and verification

No `tests/` directory, test framework, or test target is present. The repository should not currently be described as having an automated test suite.

For local verification:

1. Configure and build with the qmake commands above.
2. Launch the executable.
3. Verify departure/arrival selection, clearance, start/pause/resume, hold/reset, phase progression, and the PFD/mission scene.
4. Confirm there are no QML load errors on startup.

## Known limitations

- This is an engineering prototype and simulation aid, not certified airborne software or an operational UTM/UAS Service Supplier implementation.
- Mission telemetry is simulated; bus voltage and current draw remain zero until a source is connected.
- The UDP receiver and flight recorder are built as source components but are not attached to the active mission object or QML.
- `GeoMissionMap.qml` requires QtLocation/QtPositioning packages and `.pro` module declarations that are not present.
- The active UI has no live network status control, despite the mission controller containing a simulated UTM link state.
- No automated tests, coverage, or CI build configuration are present.
- No data-export UI, replay UI, localization, or persisted configuration is active.

## Operational use and assurance scope

The active application demonstrates state sequencing, dispatch interlocks, safety-hold behavior, and event presentation. It is not approved for aircraft operation or operational safety management.

See [docs/ARCHITECTURE_AND_ASSURANCE.md](docs/ARCHITECTURE_AND_ASSURANCE.md) for the repository's documented MOSA/FACE and assurance alignment. That document contains production and standards recommendations; its descriptions of production adapters, ASTM F3548 integration, and certification do not mean those capabilities are implemented in this application.
