# Architecture and Assurance Alignment

## Component Model

The prototype applies Modular Open Systems Approach (MOSA) and FACE-inspired principles without claiming FACE conformance.

| Component | Responsibility | Boundary |
| --- | --- | --- |
| `MissionController` | Mission state, phase transitions, safety gates, telemetry, and event records | Qt properties, signals, and invokable commands |
| QML operations console | Presentation, operator input, animation, and status visualization | Reads controller properties and invokes defined commands |
| UTM simulation seam | Connectivity and operational-intent authorization behavior | `setUtmConnected()` and `requestClearance()` commands |
| Qt runtime | OS, rendering, event loop, timing, and transport-ready framework services | Qt 6 public APIs |

This separation keeps safety and sequencing decisions out of the presentation layer. A production system can replace QML displays or connect a real UTM adapter without changing mission-state semantics. New transport adapters should map external messages into typed domain inputs rather than exposing protocol payloads directly to QML.

## MOSA and FACE Principles

- **Explicit interfaces:** Controller properties and commands form the component contract; UI code has no direct access to controller internals.
- **Replaceable presentation:** QML is packaged separately from the C++ mission logic and communicates only across the declared Qt interface.
- **Portable services:** Timing, lifecycle, and presentation use public Qt APIs. Platform-specific code is absent from the mission component.
- **Cohesive ownership:** The controller owns mission state and interlocks; visual components own rendering only.
- **Extension points:** UTM transport, vehicle telemetry, persistence, and alerting can become adapters behind stable domain interfaces.
- **FACE alignment:** The shape follows the intent of separation between portable components, transport services, and platform services. Formal FACE conformance would additionally require selection of a FACE edition/profile, use of approved data models and interfaces, conformance verification, and required artifacts.

## ASTM F3548 UTM Interoperability

The console models the operator-visible behavior needed around UTM interoperability:

- UTM service availability is shown continuously.
- Mission start is inhibited when the service link is unavailable.
- An operational-intent clearance identifier is generated and retained for the active operation.
- Loss of link during an active mission commands a safety hold and creates a timestamped event.
- The authorized operating volume is visually distinguished from an unauthorized volume.

For operational ASTM F3548 integration, replace the simulation seam with a versioned UAS Service Supplier adapter. That adapter must implement the applicable network remote identification, operational intent, strategic conflict coordination, constraint, discovery, authentication, authorization, data-quality, and audit requirements for the selected ASTM revision and local deployment. Contract and interoperability testing against participating services is required.

## ICAO Doc 9859 Safety Management

The prototype supports safety-management concepts through visible risk state, dispatch gates, safety hold, timestamped event history, and deterministic abnormal-link behavior. These features can provide inputs to operational monitoring and safety-performance review.

An operational Safety Management System still requires organizational processes outside this application: safety policy and accountability, hazard identification, risk assessment and mitigation, safety assurance, change management, occurrence reporting, training, communication, and safety-performance indicators. Hazards and controls should be traced from the system safety assessment to software requirements and operational procedures.

## DO-178C Assurance Considerations

The implementation demonstrates architectural separation and deterministic control flow but is not DO-178C compliant or certified. A certification program should establish at least:

- System safety assessment and software level allocation.
- Plans for software aspects of certification, development, verification, configuration management, and quality assurance.
- High-level and low-level requirements with bidirectional traceability to code and verification evidence.
- Standards for C++ and QML usage, including language subsets and tool qualification decisions.
- Requirements-based normal-range and robustness verification, structural coverage appropriate to the assigned software level, and independence where required.
- Configuration baselines, problem reporting, change control, reproducible builds, and archive of lifecycle data.
- Analysis of Qt, the compiler, generated meta-object/resource code, the operating system, and any UTM or telemetry libraries as commercial off-the-shelf software and tools.
- Partitioning and interference analysis if the display shares compute resources with safety-critical functions.

For an airborne deployment, QML should normally be treated as a non-commanding display layer unless the safety assessment and development assurance process justify a different allocation. Safety-critical commands should pass through independently verified guards in the mission component and, where needed, through aircraft-level protections.

## Recommended Production Interfaces

1. Define typed `IUTMService`, `IVehicleTelemetry`, `IMissionRepository`, and `IAlertSink` interfaces in a platform-neutral domain library.
2. Add authenticated ASTM F3548 service adapters with explicit timeouts, freshness checks, retry policy, and degraded-mode behavior.
3. Replace generated telemetry with validated aircraft data carrying timestamps, validity, source, and integrity metadata.
4. Persist immutable operational events and clearance revisions with synchronized UTC time.
5. Place approved safety limits in controlled configuration with version and checksum reporting.
6. Develop requirements-based verification and lifecycle evidence according to the allocated assurance level.
