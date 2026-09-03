# AirTaxi eVTOL Operations Console

A Qt 6 / C++17 operational prototype that presents systematic eVTOL departure and arrival sequences. The application combines a deterministic C++ mission state machine with an interactive Qt Quick control console.

## Capabilities

- Departure flow: preflight, UTM clearance, vertical lift, wing transition, corridor climb, and handoff.
- Arrival flow: inbound, UTM clearance, approach, hover transition, vertical descent, and landing secure.
- Live altitude, ground speed, vertical speed, heading, battery reserve, phase progress, and event history.
- Dispatch gates for vehicle readiness, energy reserve, UTM connectivity, operational-intent authorization, and safety state.
- Operator controls for operation selection, UTM clearance, start, pause/resume, safety hold, reset, and simulated link availability.
- Safety inhibits prevent dispatch without clearance, UTM connectivity, adequate reserve, or after a commanded safety hold.

## Build

Prerequisites: Qt 6.7 or later with Qt Quick, Qt Quick Controls, qmake, and a C++17 compiler.

From a Qt-enabled terminal:

```powershell
qmake -o Makefile .\AeroTransitionEvtol.pro
mingw32-make -j2
.\release\AeroTransitionEvtol.exe
```

With the default Qt installation used for this project, add these directories to `PATH` when needed:

```powershell
$env:Path = "C:\Qt\Tools\mingw1120_64\bin;C:\Qt\6.7.2\mingw_64\bin;$env:Path"
```

## Operational Use

1. Select **Departure** or **Arrival**.
2. Confirm the dispatch gates and request UTM clearance.
3. Start the mission and monitor the active phase, aircraft motion, telemetry, and event record.
4. Use pause for routine interruption or safety hold for an abnormal condition. A safety hold requires reset and renewed clearance.

## Assurance Scope

This is an engineering prototype and simulation aid. It is not certified airborne software, an approved UAS Service Supplier implementation, or an operational safety-management system. Certification requires approved plans, requirements and verification evidence, configuration control, safety assessments, independent reviews, qualified operational data, and authority acceptance.

See [docs/ARCHITECTURE_AND_ASSURANCE.md](docs/ARCHITECTURE_AND_ASSURANCE.md) for MOSA/FACE design decisions and standards alignment.
