# Repository Audit (Milestone 0)

## 1. Current State of the Repository
- **Existing files:**
  - `AGENTS.md`: Defines project scope, college OOP guidelines, runtime polymorphism, exception handling, and development rules.
  - `oop style.txt`: Reference college code samples illustrating classes, encapsulation, constructors, inheritance, exception handling, file handling, and templates.
  - `milestones.md`: Full architectural and milestones specification (M0 to M8, API contract, sample CSVs, and viva requirements).
- **Existing code/build assets:**
  - No existing C++ source code, test files, CMakeLists.txt, or README.md.
  - The repository is fresh and clean on Git with an empty remote.
- **Environment & Toolchain Check:**
  - Operating System: Windows
  - Compiler: GCC 15.2.0 (MSYS2 UCRT64 at `C:\msys64\ucrt64\bin\g++.exe`), GNU Make 4.4.1 (`mingw32-make.exe`), CMake 4.4.3
  - Runtime tools: Node.js v24.15.0, Windows native `curl.exe` 8.13.0
  - Networking on Windows: linking `ws2_32` is required for sockets.

## 2. Reusability Analysis
- `Matrix<T>`, `Regressor`, `SimpleLinearRegressor`, `MultipleLinearRegressor`, `Metrics`, `ModelIO`:
  - None exist in the repository prior to M0.
  - Clean implementations will be authored from scratch adhering strictly to the college OOP patterns in `oop style.txt` and specifications in `milestones.md`.

## 3. Order of Work
- **M1: Core Engine** (Matrix<T>, Regressor hierarchy, SimpleLinearRegressor, MultipleLinearRegressor, Metrics with template mean<T>, CMake setup with warnings and ws2_32)
- **M2: Dataset Module** (CSV parsing, delimiter detection, header cleaning, column typing, train/test splitting with mt19937, missing value policies, sample datasets)
- **M3: Session, Persistence & CLI** (Session manager, TrainResult, ModelIO ifstream/ofstream, CliApp terminal interface, predictlib binary with `--cli`)
- **M4: HTTP API** (ApiServer, pure handler functions, cpp-httplib integration, JSON serialization via nlohmann/json, smoke_test script)
- **M5: Frontend Foundation & Dataset Explorer** (index.html, style.css, modular ES JS, theme toggle, file upload, preview, column selection)
- **M6: Training & Analytics Dashboard** (Training controls, model metrics cards, Chart.js visualizations: actual vs predicted, regression line, residuals, histogram, standardized coefficients)
- **M7: Prediction Studio, Model Compare & Persistence UI** (Prediction inputs, side-by-side model comparison, model saving and loading)
- **M8: Integration, Polish & Documentation** (Multi-dataset testing, edge-case hardening, README.md, demo rehearsal)
- **M9: Catch2 Test Suite Execution** (Full test suite covering matrix, dataset, regressors, metrics, session, modelio, api; hand-calculated test assertions)

## 4. Branching
- Switched to working branch `web-dashboard`.
