# NeuroMed

Educational C++17 emergency triage, ambulance dispatch and hospital queue simulation.

Innovation University - Faculty of Computers and Information Technology
Data Structures, CS-CF216, academic year 2026/2027.

Instructor: Dr. Shimaa Ayman  
Teaching assistants: Mohamed Saeed, Mohamed Khaled, Sherine.

## Public GitHub repository

https://github.com/rawanalaaeldin/NeuroMed

## Team

| Student | University ID | Group |
|---|---|---|
| Kareem Ibrahim Mahmoud Asker | 25030245 | G1 |
| Noureldin Mostafa Fouad | 25030144 | G1 |
| Shahenda Sobhi Alsayed | 25040462 | G3 |
| Rawan Alaa Eldin | 25030246 | G3 |
| Areej Ramadan Metwally | 25030238 | G3 |

Kareem Ibrahim Mahmoud Asker is the team leader. Names and groups come from the
original proposal. Noureldin's ID was corrected by the team to 25030144.

## Open the finished application (Windows x64)

Open `Run_App/NeuroMed_GUI.exe`. Keep all DLL files beside the executable.
No Python installation is required. The application starts with an empty session.
All patients are simulated; records are not saved when the application closes.
The included Windows binaries require a compatible Windows x64 computer.

## Folder contents

- `Source_Code/`: complete C++ source, CMake and local SFML 2.6.1 Windows SDK.
- `Project_Report.pdf`: problem, objectives, architecture, algorithms, complexity,
  concrete test inputs/outputs, exceptional cases and actual GUI screenshots.
- `Presentation/NeuroMed_Presentation.pptx`: original 16-slide presentation.
- `Run_App/`: ready Windows application, console demo, automated tests and DLLs.
- `Screenshots/`: actual captures of the running desktop application.
- `Tests/`: build and verification logs.
- `Reference_Documents/`: original proposal, team task plan and supplied AI guide.

- `GitHub_Link.txt`: public repository URL for project submission.

## Build from source on Windows

Install Visual Studio 2022 with Desktop development with C++ and CMake support.
The matching SFML 2.6.1 MSVC x64 SDK is included in `Source_Code/SFML-2.6`.
Open `Source_Code` as a folder in Visual Studio, or run from a developer terminal:

```text
cmake -S Source_Code -B build -G "Visual Studio 17 2022" -A x64
cmake --build build --config Release
ctest --test-dir build -C Release --output-on-failure
build\Release\NeuroMed_GUI.exe
```

For console-only builds, append `-DNEUROMED_BUILD_GUI=OFF` to configuration.
Use `-DNEUROMED_BUILD_TESTS=OFF` to omit automated test executables.
For Linux, install a C++17 compiler, CMake >=3.21 and system SFML 2.6, then use
the same commands without the Visual Studio generator and configuration flags.
Linux builds were not verified for this submission.

## Run from VS Code on this laptop

The Microsoft C/C++ and CMake Tools extensions are installed. Open `Source_Code`
as the VS Code folder, select `NeuroMed GUI`, then press Ctrl+F5 (run) or F5
(debug). The supplied launch configuration configures and builds the whole
project before launching. Ctrl+Shift+B builds without launching.
The preset uses Visual Studio 2022 x64 and the included SFML SDK.

## Quick demonstration

1. Register Ahmed, ID 1, age 45, HR 130, systolic BP 85, SpO2 91, pain 8.
   Leave Conscious and Breathing checked; leave Needs Surgery unchecked.
2. Expected rule score: 66; ESI: 2; ML risk approximately 91.4%.
3. Dispatch Next Call: assigns an ambulance and routes Ahmed to ER.
4. Search ID 1: displays the central record and assigned ambulance.
5. Treat ER Patient: changes status to Discharged.
6. A routine patient (75,120,98,0; conscious and breathing) enters the clinic.
   Escalate their ID to simulate deterioration and transfer them to ER.

## Design decisions

Core data structures are implemented manually using raw arrays and linked nodes.
The SFML interface uses standard containers for display and hit targets only.
`SharedEntities.h` defines the common patient record used by every module.
Calls and ER use priority heaps; OR orders by shortest deadline then severity;
clinic uses FIFO circular queue; lookup uses chained hash indexes; road distance
uses adjacency lists and array-based Dijkstra.
The deterministic rules select ESI and queue priority. Logistic regression only
displays a second opinion. The supplied guide describes synthetic training;
the training script was not provided and training metrics were not reproduced.

## Verification

`NeuroMedCore`: 1306 assertion checks, including repeated stress checks.
`NeuroMedConsoleDemo`: integrated console workflow.
`NeuroMedGUIActions`: registration, dispatch/search synchronization, clinic,
escalation, invalid ID handling, surgery routing and discharge.
GUI action tests call the actual action handlers; they do not simulate mouse clicks.
The package test logs record actual execution. Passing checks cover exercised paths.
The original presentation's slide 13 records the earlier 15 November verification;
the final package includes the additional GUI action suite.

## Limitations

Educational simulation only; not for clinical decisions. No database, live map,
real travel time, dynamic surgery countdown or validated medical model is included.
Ambulance arrival is immediate in the simulation; vehicle release is manual.

## Third-party components

SFML 2.6.1 uses the zlib/png license; see `Source_Code/SFML-2.6/license.md`.
Microsoft C++ runtime DLLs are included app-locally for Windows deployment.
