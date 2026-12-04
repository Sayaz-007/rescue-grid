# RescueGrid

RescueGrid is a disaster response and evacuation simulator designed to model urban emergency scenarios. The simulation models a city environment containing dynamic emergencies (e.g., fires, floods, structural collapses), specialized rescue personnel, emergency response vehicles, resource allocation, and evacuation operations.

---

## Prerequisites

To build and run RescueGrid, ensure the following tools are installed:

- **C++ Compiler**: A compiler supporting C++17 or newer:
  - MSVC (Visual Studio 2017 15.7+ or Visual Studio Build Tools)
  - GCC 7.0+
  - Clang 5.0+
- **Build System**:
  - CMake 3.15 or newer
  - Underlying build tool: MSBuild, Ninja, or Make

---

## Domain Architecture & Core Classes

RescueGrid adheres to object-oriented programming principles, strict encapsulation, and clean domain modeling. All class data members are private, with access controlled through const getters, explicit mutators, and input validation:

### 1. `Position`
- **Purpose**: Represents a 2D discrete coordinate `(x, y)` on the simulation grid.
- **Encapsulation**: Coordinates are stored privately (`m_x`, `m_y`) with const accessors (`getX()`, `getY()`) and formatted string rendering (`toString()`).
- **Constructor Overloading**:
  - `Position()`: Explicit default constructor initializing coordinates to `(0, 0)`.
  - `Position(int x, int y)`: Parameterized constructor initializing coordinates to specified values.
- **Operator Overloading**:
  - `bool operator==(const Position& other) const`: Equality comparison returning `true` only if both `m_x == other.m_x` and `m_y == other.m_y`.
  - `bool operator!=(const Position& other) const`: Inequality comparison delegating cleanly to `!(*this == other)`.
- **Friend Function**:
  - `friend std::ostream& operator<<(std::ostream& os, const Position& pos)`: Stream insertion operator declared as a friend in `Position.h` and defined in `Position.cpp`, directly accessing private coordinates to output `(x, y)` and supporting stream chaining.

### 2. `Incident`
- **Purpose**: Models an active urban emergency event.
- **Attributes**:
  - `m_id`: Unique identifier (string, non-empty validation).
  - `m_type`: Categorization via `IncidentType` (`Fire`, `Flood`, `StructuralCollapse`).
  - `m_severity`: Severity rating on a validated scale of 1 (minor) to 5 (catastrophic).
  - `m_position`: Location on the grid represented by a `Position` object (demonstrating composition).
  - `m_status`: Lifecycle status via `IncidentStatus` (`Reported`, `InProgress`, `Resolved`).
  - `m_assignedResponderId`, `m_assignedVehicleId`: Identifiers of emergency units actively deployed to this incident.
- **Encapsulation**: Strict constructor validation enforces class invariants (throwing `std::invalid_argument` on invalid severity or blank ID). Status and assigned resources are modified via controlled methods (`setStatus()`, `assignResources()`, `releaseResources()`).

### 3. `Responder`
- **Purpose**: Models an individual emergency service personnel member.
- **Attributes**:
  - `m_id`: Unique personnel code (non-empty validation).
  - `m_name`: Full name of the responder (non-empty validation).
  - `m_specialization`: Expertise category via `ResponderSpecialization` (`Firefighter`, `Paramedic`, `RescueSpecialist`).
  - `m_position`: Current grid coordinates (`Position`).
  - `m_isAvailable`: Operational deployment availability flag (`bool`).
- **Encapsulation & Method Overloading**:
  - Movement and dispatch are controlled via `setPosition()` and `setAvailability()`.
  - Overloaded `void setPosition(const Position& position)` and `void setPosition(int x, int y)`, where the latter constructs a `Position(x, y)` and delegates to the primary setter.
  - Designed with a virtual destructor for seamless future extension into an abstract hierarchy.

### 4. `RescueVehicle`
- **Purpose**: Models an emergency response vehicle in the fleet.
- **Attributes**:
  - `m_id`: Unique vehicle identifier (non-empty validation).
  - `m_type`: Vehicle classification via `VehicleType` (`FireEngine`, `Ambulance`, `RescueVan`).
  - `m_position`: Current deployment location (`Position`).
  - `m_isAvailable`: Fleet availability status (`bool`).
- **Encapsulation & Method Overloading**:
  - State transitions are controlled through dedicated `setPosition()` and `setAvailability()` member functions.
  - Overloaded `void setPosition(const Position& position)` and `void setPosition(int x, int y)`, where the latter constructs a `Position(x, y)` and delegates to the primary setter.

---

## Incident & Resource Management (`RescueManager`)

The `RescueManager` class orchestrates domain collections and coordinates emergency dispatch operations:

- **Collection Design**: Maintains `std::vector<Incident>`, `std::vector<Responder>`, and `std::vector<RescueVehicle>`. Vector storage preserves cache locality and simplifies iteration. Responders and vehicles are referenced by ID within incidents, preventing pointer invalidation issues when vectors grow.
- **Registration & Validation**: Enforces uniqueness across incident, responder, and vehicle identifiers. Duplicate registrations throw `std::invalid_argument`.
- **Search & Retrieval**: Fast pointer-based lookup methods (`findIncident`, `findResponder`, `findVehicle`) provide both const and non-const access without copying entity data.
- **Deterministic Dispatch**:
  1. Verifies that the requested incident exists, is not resolved, and is not already assigned active units.
  2. Selects the first available responder and first available rescue vehicle.
  3. Transitions their availability to unavailable (`false`), moves their positions to the incident location, binds their IDs to the incident, and updates incident status to `InProgress`.
  4. Prevents double-assignment of unavailable resources.
- **Incident Lifecycle Rules**:
  - `Reported -> InProgress`: Permitted *only* through successful resource dispatch via `dispatchResources()`. Direct mutation without dispatch is rejected.
  - `InProgress -> Resolved`: Permitted; automatically returns assigned responder and vehicle to available status and clears the assignment bindings.
  - `Reported -> Resolved`: Permitted for closing incidents directly without dispatch (e.g., false alarms).
  - `InProgress -> Reported`: Prohibited to prevent stranding assigned resources in an unavailable state.
  - `Resolved -> Any`: Prohibited; `Resolved` is a terminal state.
- **Resource Release**: Updating an incident's status to `Resolved` releases only the resources bound to that specific incident, leaving other active deployments unaffected.

---

## Interactive Menu Operations

The application provides a command-line interface featuring 10 operations:

1. **Register an incident**: Captures ID, type (Fire, Flood, StructuralCollapse), severity (1–5), and grid coordinates with full range and type validation.
2. **List all incidents**: Displays all registered incidents with their type, severity, location, status, and assigned units.
3. **Search for an incident by ID**: Queries the manager and formats complete incident details.
4. **Register a responder**: Captures ID, full name, specialization (Firefighter, Paramedic, RescueSpecialist), and station coordinates.
5. **List all responders**: Displays all personnel, specializations, current locations, and operational availability.
6. **Register a rescue vehicle**: Captures ID, vehicular classification (FireEngine, Ambulance, RescueVan), and station coordinates.
7. **List all rescue vehicles**: Displays fleet inventory, vehicle categories, locations, and availability.
8. **Dispatch resources to an incident**: Coordinates available responder and vehicle deployment to a specified incident.
9. **Update an incident's status**: Advances an incident's lifecycle (`Reported`, `InProgress`, `Resolved`) and automatically releases units when resolved.
10. **Exit**: Gracefully shuts down the simulator.

*Robustness*: Non-numeric inputs, empty identifiers, out-of-range choices, and duplicate keys are intercepted and handled with user-friendly messages without terminating the application.

---

## Build Instructions

RescueGrid uses CMake for cross-platform build configuration.

### 1. Configure the Build

Generate build files in a designated `build` directory:

```bash
cmake -B build
```

*Note for Windows users*: If using Ninja:
```bash
cmake -B build -G "Ninja"
```
Or when using the Visual Studio generator (default with Visual Studio / VS Build Tools):
```bash
cmake -B build
```

### 2. Compile the Project and Tests

Compile the main application and test suite:

```bash
cmake --build build --config Release
```

For debug builds:
```bash
cmake --build build --config Debug
```

---

## Run Instructions

### Run the Interactive Application

Execute the compiled application binary:

- **Windows (Visual Studio multi-config)**:
  ```powershell
  .\build\Release\RescueGrid.exe
  ```
- **Windows (Single-config / Ninja / MinGW)**:
  ```powershell
  .\build\RescueGrid.exe
  ```
- **Linux / macOS**:
  ```bash
  ./build/RescueGrid
  ```

### Run the Desktop Operations Dashboard (Windows)

RescueGrid also includes a native Windows interface with a live city grid, incident queue, responder and vehicle availability, and controls for running a simulation tick, adding an incident, and resolving the selected incident. Build and launch it with:

```powershell
cmake --build build --config Release --target rescuegrid_desktop
.\build\Release\rescuegrid_desktop.exe
```

The terminal application remains available as `RescueGrid.exe`. The desktop target uses the Windows API and does not add third-party UI dependencies.

### Run the Automated Tests

Run the test suite using CTest:

```bash
ctest --test-dir build -C Release --output-on-failure
```

Or execute the test binary directly:

- **Windows (Visual Studio multi-config)**:
  ```powershell
  .\build\Release\rescuegrid_tests.exe
  ```
- **Windows (Single-config / Ninja / MinGW)**:
  ```powershell
  .\build\rescuegrid_tests.exe
  ```
- **Linux / macOS**:
  ```bash
  ./build/rescuegrid_tests
  ```

### Run the Performance Benchmarks

Build and run the standalone benchmark executable. It reports route-search and evacuation-allocation timings for fixed workloads; timings are informational and are not used as pass/fail thresholds.

```powershell
cmake --build build --config Release --target rescuegrid_benchmarks
.\build\Release\rescuegrid_benchmarks.exe
```

---

## Current Project Scope

This project has completed **Phase 4: Mid-Semester OOP Concept Demonstration** and **Stages 4–8**.

The scope demonstrates key second-year Computer Science OOP principles across the mid-semester foundation and the post-midterm polymorphism work:
- **Classes & Objects**: Strong domain entity models (`Position`, `Incident`, `Responder`, `RescueVehicle`, `RescueManager`).
- **Encapsulation & Data Hiding**: Private member variables with validated getters/setters and lifecycle invariant enforcement.
- **Constructors & Destructors**: Default, parameterized, and virtual destructors ensuring clean object lifecycle handling.
- **Composition**: Storing `Position` value objects directly within `Incident`, `Responder`, and `RescueVehicle`.
- **Constructor Overloading**: `Position()` default constructor and `Position(int, int)` parameterized constructor.
- **Function/Method Overloading**: `setPosition(const Position&)` and `setPosition(int, int)` in `Responder` and `RescueVehicle`.
- **Operator Overloading**: `operator==` and `operator!=` in `Position` for natural coordinate comparisons.
- **Friend Functions**: `operator<<` declared as a friend in `Position` for seamless stream insertion and formatted rendering.
- **Resource & Lifecycle Management**: Centralized deterministic dispatch, transition validation, and automatic release via `RescueManager`.
- **Inheritance & Runtime Polymorphism**: Abstract responder and vehicle role interfaces with specialization-specific implementations.
- **Spatial Model**: A bounded city grid validates coordinates, tracks cell traversability, and records fire hazards.
- **Simulation Engine**: Discrete ticks retry deferred incidents and dispatch available resources; active fires spread across traversable cells.
- **Routing & Evacuation**: BFS finds safe shortest routes; capacity-constrained min-cost flow allocates evacuees to shelters and route-aware dispatch selects nearby units.
- **Automated Verification**: Comprehensive unit test suite (21 test suites) integrated with CMake and CTest.
- **Performance Tooling**: Standalone route-planning and evacuation-allocation benchmark executable.
- **Desktop Interface**: Native Windows operations dashboard with a live response grid and interactive incident and simulation controls.

The post-midterm work introduces abstract `ResponderRole` and `VehicleRole` interfaces with concrete implementations for each specialization. `Responder` and `RescueVehicle` delegate role-specific incident responses through virtual dispatch while preserving the existing manager and CLI interfaces. `CityGrid` supplies bounded traversable cells and fire hazard state; `SimulationEngine` advances ticks, retries deferred incidents, expands active fire hazards without crossing blocked cells, and selects a responder/vehicle pair using their combined shortest safe route. `RoutePlanner` and `EvacuationPlanner` handle safe paths and capacity-aware shelter assignments.

*Still out of scope*: advanced AI techniques such as constraint satisfaction, databases, and network communication.

---

## Planned Development Stages

1. **Stage 1: Foundation & Build System** *(Completed)*
   - Setup project structure, compiler flags, and CMake configuration.
2. **Stage 2: Core Domain Model & Management** *(Completed)*
   - Core domain classes and encapsulation (`Position`, `Incident`, `Responder`, `RescueVehicle`).
   - Incident & resource management (`RescueManager`), deterministic dispatch, and interactive CLI.
3. **Stage 3: Mid-Semester OOP Concepts Demonstration** *(Completed - Phase 4)*
   - Constructor and method overloading, operator overloading (`==`, `!=`), and friend functions (`<<`).
4. **Stage 4: Abstract Hierarchy & Polymorphism** *(Completed)*
   - Responder and vehicle role interfaces with specialization-specific polymorphic response behavior *(completed)*.
   - Bounded `CityGrid` container with traversability state *(completed)*.
5. **Stage 5: Simulation Engine & Event Loop** *(Completed)*
   - Discrete ticks and automated dispatch with grid and resource availability checks.
   - Fire hazard propagation constrained by blocked grid cells.
6. **Stage 6: Evacuation & Routing Algorithms** *(Completed)*
   - BFS shortest safe paths over traversable, non-hazardous grid cells.
   - Capacity-aware min-cost flow allocation that maximizes evacuees placed, then minimizes total route distance; groups can split across shelters, with remaining counts reported.
   - Route-aware responder and vehicle selection using combined safe path distance.
7. **Stage 7: Verification, Benchmarking & Tooling** *(Completed)*
   - Expanded scenario suites *(completed)*.
   - Standalone performance benchmarks and reporting *(completed)*.
8. **Stage 8: Desktop Operations Dashboard** *(Completed)*
   - Native Windows dashboard with live map, incident queue, status cards, and interactive simulation controls.
